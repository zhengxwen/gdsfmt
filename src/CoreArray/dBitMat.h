// ===========================================================
//     _/_/_/   _/_/_/  _/_/_/_/    _/_/_/_/  _/_/_/   _/_/_/
//      _/    _/       _/             _/    _/    _/   _/   _/
//     _/    _/       _/_/_/_/       _/    _/    _/   _/_/_/
//    _/    _/       _/             _/    _/    _/   _/
// _/_/_/   _/_/_/  _/_/_/_/_/     _/     _/_/_/   _/_/
// ===========================================================
//
// dBitMat.h: Bit matrix with sparse or dense rows in GDS format
//
// Copyright (C) 2026    Xiuwen Zheng
//
// This file is part of CoreArray.
//
// CoreArray is free software: you can redistribute it and/or modify it
// under the terms of the GNU Lesser General Public License Version 3 as
// published by the Free Software Foundation.
//
// CoreArray is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public
// License along with CoreArray.
// If not, see <http://www.gnu.org/licenses/>.

/**
 *	\file     dBitMat.h
 *	\author   Xiuwen Zheng [zhengxwen@gmail.com]
 *	\version  1.0
 *	\date     2026
 *	\brief    Bit matrix with sparse or dense rows in GDS format
 *	\details
 *
 *  An array of bits is stored row by row. A row consists of all elements with
 *  the same index in the first dimension (the last one in R, along which data
 *  are appended), so it has L bits, where L is the product of the lengths of
 *  the other dimensions. L is 1 if there is one dimension only.
 *
 *  The data stream is a sequence of rows, and each of them has a header and n
 *  bytes, n >= 0:
 *
 *    varint(n*2^b + mask*4 + type), n bytes
 *
 *    type 0    sparse, the indices of the ones
 *    type 1    sparse and flipped, the indices of the zeros
 *    type 2    dense, all bits of the row
 *    type 3    reserved
 *    mask      0 for no mask; 1, 2, ..., K if the bits stored are (the bits of
 *              the row) XOR (the mask), K <= 63 is the number of masks
 *    b         2 + (the number of bits of K), i.e., the header is n*4 + type if
 *              there is no mask in the array
 *
 *    sparse    varint(x[0]), varint(x[1]-x[0]-1), varint(x[2]-x[1]-1), ...
 *              where x are the indices in increasing order; no byte if there is
 *              no index
 *    dense     (L+7)/8 bytes, the lowest bit of a byte first
 *
 *  A varint is a variable-length integer: every byte holds 7 bits, the lowest
 *  ones first, and 0x80 says that another byte follows. The writer uses
 *  whichever needs the fewest bytes, so a dense row is never flipped.
 *
 *  The masks are in a separate block stream, which is empty if there is no mask:
 *  the number of masks (1 byte) and the bits of all masks compressed by zlib,
 *  (L+7)/8 bytes for each mask before the compression.
 *
 *  A checkpoint table in another block stream lists, in increasing order, the
 *  index (8 bytes) and the byte offset (6 bytes) of some rows, so that random
 *  access starts at the closest one before the row it wants. The writer keeps
 *  the first row of each compressed block which can be read without the
 *  previous block, and one about every 256K bytes of the data stream (before
 *  compression). It is not part of the format which rows are in the table.
**/

#ifndef _HEADER_COREARRAY_BIT_MATRIX_
#define _HEADER_COREARRAY_BIT_MATRIX_

#include "dStruct.h"
#include "dBitGDS.h"
#include "dSparse.h"
#include <vector>
#include <algorithm>
#include <cstring>


namespace CoreArray
{
	using namespace std;

	/// Element type of a bit matrix with sparse or dense rows
	struct COREARRAY_DLL_DEFAULT TSpBit1 { };

	/// Traits of a bit matrix with sparse or dense rows
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpBit1>
	{
		typedef C_UInt8 TType;
		typedef C_UInt8 ElmType;
		static const int trVal = COREARRAY_TR_SPARSE_INTEGER;
		static const unsigned BitOf = 1u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svUInt8;

		static const char *StreamName() { return "dSpBit1"; }
		static const char *TraitName() { return StreamName()+1; }

		COREARRAY_INLINE static unsigned short Min() { return 0; }
		COREARRAY_INLINE static unsigned short Max() { return 1; }
	};


	namespace _INTERNAL
	{
		/// 64 bits from 8 bytes, the lowest bit of the first byte first
		COREARRAY_INLINE static C_UInt64 BM_Load64(const C_UInt8 *p)
		{
			C_UInt64 v;
			memcpy(&v, p, sizeof(v));
		#ifdef COREARRAY_ENDIAN_BIG
			C_UInt64 r = 0;
			for (int i=0; i < 8; i++, v >>= 8) r = (r << 8) | (v & 0xFF);
			return r;
		#else
			return v;
		#endif
		}

		/// the number of zeros before the lowest one, v should not be 0
		COREARRAY_INLINE static int BM_LowBit(C_UInt64 v)
		{
		#ifdef __GNUC__
			return __builtin_ctzll(v);
		#else
			int n = 0;
			for (; !(v & 0xFF); v >>= 8) n += 8;
			for (; !(v & 1); v >>= 1) n ++;
			return n;
		#endif
		}

		/// the number of ones
		COREARRAY_INLINE static int BM_NumBit(C_UInt64 v)
		{
			v -= (v >> 1) & 0x5555555555555555ULL;
			v = (v & 0x3333333333333333ULL) + ((v >> 2) & 0x3333333333333333ULL);
			v = (v + (v >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
			return int((v * 0x0101010101010101ULL) >> 56);
		}
	}


	/// Bit matrix with sparse or dense rows
	class COREARRAY_DLL_DEFAULT CdSpBit1: public CdSpArrayBase<TSpBit1>
	{
	public:
		template<typename ALLOC_TYPE, typename MEM_TYPE> friend struct ALLOC_FUNC;

		typedef CdSpArrayBase<TSpBit1> TBase;
		/// the packed bits of a mask, the lowest bit of a byte first
		typedef vector<C_UInt8> TMask;

		/// the largest number of masks
		static const int MAX_NUM_MASK = 63;

		/// a row of bits, it is valid until the array is read or changed again
		struct TRow
		{
			const C_UInt8 *Bits;  ///< NULL or the packed bits, the lowest bit
			                      ///  of a byte first, padded with zeros
			const C_Int32 *Idx;   ///< if Bits=NULL, the indices of ones, or
			                      ///  zeros if flipped, in increasing order
			C_Int32 Num;          ///< the number of indices
			bool Flip;            ///< whether Idx has the indices of zeros
		};

		/// constructor
		CdSpBit1();

		/// create a new CdSpBit1 object
		virtual CdGDSObj *NewObject();

		/// reset the dimensions
		/** If there are data, the number of bits in a row can not be changed. **/
		virtual void ResetDim(const C_Int32 DimLen[], int DCnt);

		/// append new data from an iterator
		/** The rows of a container with the same masks are copied as they
		 *  stand, and compressed blocks are not compressed again. **/
		virtual void AppendIter(CdIterator &I, C_Int64 Count);

		/// close the writing mode and sync the file
		virtual void CloseWriter();

		/// get a list of CdBlockStream owned by this object, except fGDSStream
		virtual void GetOwnBlockStream(vector<const CdBlockStream*> &Out) const;
		/// get a list of CdStream owned by this object, except fGDSStream
		virtual void GetOwnBlockStream(vector<CdStream*> &Out);
		/// the streams holding the checkpoint table and the masks
		virtual void GetIndexStream(vector<const CdBlockStream*> &Out) const;


		// ---- access by row ----

		/// the number of bits in a row
		COREARRAY_INLINE C_Int64 RowSize() const { return fRowLen; }
		/// the number of rows
		COREARRAY_INLINE C_Int64 NumRow() const { return fNumRow; }

		/// append a row
		/** \param Idx   the indices of ones, or zeros if Flip is true, in
		 *               increasing order
		 *  \param Num   the number of indices
		**/
		void AppendRow(const C_Int32 Idx[], C_Int32 Num, bool Flip);
		/// read a row
		void ReadRow(C_Int64 Row, TRow &Out);


		// ---- masks ----

		/// the number of masks
		COREARRAY_INLINE int NumMask() const { return fMask.size(); }
		/// the packed bits of the i-th mask, starting from 0
		COREARRAY_INLINE const TMask &Mask(int i) const { return fMask[i]; }
		/// add masks which could be used by the rows appended later
		/** The header of a row depends on the number of masks, so they should
		 *  be added before any data usually; there is an error if the rows in
		 *  the array would have to be changed. **/
		void AddMask(const vector<TMask> &Masks);
		/// find masks: the bits which are the same in most rows of a region
		/** \param MinRow   a mask should save the bytes of at least MinRow
		 *                  dense rows
		 *  \param Out      the masks **/
		void FindMask(double MinRow, vector<TMask> &Out);

	protected:
		/// loading function for serialization
		virtual void Loading(CdReader &Reader, TdVersion Version);
		/// saving function for serialization
		virtual void Saving(CdWriter &Writer);

		/// append n zeros
		virtual void IterInit(CdIterator &I, SIZE64 n);
		/// remove the last n elements
		virtual void IterDone(CdIterator &I, SIZE64 n);
		/// set the size of the data and the checkpoints to the end of the last row
		virtual SIZE64 TrimTail();

		/// there is no zero in memory which should be written
		virtual void SpWriteZero(CdAllocator &Allocator) { }
		/// not used
		virtual void SpSetPos(C_Int64 idx, CdAllocator &Allocator,
			C_Int64 TotalCount) { }
		/// read data in a form of sparse structure, the selection starts at I
		virtual void read_sp(CdIterator &I, const CdSpSelection &sel,
			vector<int> &out_i, vector<double> &out_x);
		/// read data in a form of sparse structure, the selection starts at I
		virtual void read_sp(CdIterator &I, const CdSpSelection &sel,
			vector<int> &out_i, vector<C_Int32> &out_x);

	private:
		C_Int64 fRowLen;   ///< the number of bits in a row, > 0
		size_t fRowByte;   ///< the number of bytes of a dense row
		C_Int64 fNumRow;   ///< the number of rows in the data stream

		// the incomplete row, which is kept in memory only
		vector<C_UInt8> fBuf;   ///< packed bits
		C_Int64 fBufCnt;        ///< the number of bits

		// masks
		vector<TMask> fMask;          ///< masks
		CdBlockStream *fMaskStream;   ///< the block stream of masks
		int fCurMask;                 ///< the mask used by the last row written
		int fShift;                   ///< the number of bits of the mask and the
		                              ///  type in the header of a row

		// writing
		vector<C_UInt8> fEnc;   ///< the bytes of a row, after some space for its header
		vector<C_UInt8> fEncBest;     ///< the best one so far

		// checkpoints
		vector<C_Int64> fCkRow;  ///< the rows of the checkpoints, loaded on demand
		vector<SIZE64> fCkPos;   ///< the byte offsets of the checkpoints
		SIZE64 fLastCk;          ///< the offset of the last one, -1 if unknown
		/// the rows and their byte offsets which could be the first one of a
		/// compressed block, since there is a buffer in front of the encoder
		vector< pair<C_Int64, SIZE64> > fCkRecent;
		CdStream *fEncStream;    ///< the stream in the last call of CkEncoder()
		CdRecodeStream *fEncoder;  ///< the encoder of fEncStream, or NULL
		C_Int32 fBlockIdx;       ///< the number of compressed blocks passed over
		SIZE64 fBlockPos;        ///< the byte offset of the block fBlockIdx

		// reading
		C_Int64 fNextRow;   ///< a row in the data stream
		SIZE64 fNextPos;    ///< the byte offset of fNextRow
		C_Int64 fCurRow;    ///< the row in memory, or -1
		vector<C_UInt8> fData;     ///< the bytes of the row in memory
		const C_UInt8 *fPtr, *fEnd;  ///< the bytes of indices or bits in fData
		int fMaskIdx;       ///< the mask used, or 0
		bool fDense, fFlip; ///< the format of the row
		const C_UInt8 *fBits;      ///< the packed bits if available, or NULL
		vector<C_UInt8> fBitBuf;   ///< the buffer used by fBits
		vector<C_Int32> fIdxBuf;   ///< the indices used by ReadRow()
		bool fIdxLoaded;           ///< whether fIdxBuf has the indices
		C_Int32 fIdxNum;           ///< the number of indices in fIdxBuf

		/// set the number of bits in a row, there should be no data
		void SetRowLen(C_Int64 L);
		/// forget the row in memory and the position
		void ResetCursor();
		/// fail now, if the stream cannot take more data
		void CheckWritable();
		/// add n elements to the total number after appending data
		void AddCount(C_Int64 n);

		/// append a row of packed bits
		void WriteBits(const C_UInt8 *bits);
		/// min(the number of ones, the number of zeros) in (bits XOR mask)
		size_t NumMinor(const C_UInt8 *bits, int k) const;
		/// write fEnc to the stream
		void WriteEnc(int type, int mask);
		/// append the indices of ones (bits XOR mask), or zeros if flip, to fEnc
		/** \return false if no fewer than MaxByte bytes are needed **/
		bool EncodeSparse(const C_UInt8 *bits, const C_UInt8 *mask, bool flip,
			size_t MaxByte);
		/// append (bits XOR mask) to fEnc
		void EncodeDense(const C_UInt8 *bits, const C_UInt8 *mask);
		/// encode (bits XOR mask) to fEnc
		/** \param k   the mask, or 0
		 *  \return the type, or -1 if no fewer than MaxByte bytes are needed **/
		int Encode(const C_UInt8 *bits, int k, size_t MaxByte);
		/// the incomplete row is complete
		void FlushRow();
		/// append zeros
		void AppendZero(C_Int64 n);
		/// keep the first Num elements
		void TruncateTo(C_Int64 Num);

		/// append a checkpoint
		void CkStore(C_Int64 Row, SIZE64 Pos);
		/// load the checkpoints
		void CkLoad();
		/// remove the checkpoints from Row
		void CkTruncate(C_Int64 Row);
		/// the encoder with independent blocks, or NULL
		CdRecodeStream *CkEncoder();
		/// append the checkpoints of the rows written, once it is known where the
		/// compressed blocks start
		/** \param All   true if all data have been sent to the encoder **/
		void CkResolve(CdRecodeStream *Encoder, bool All);

		/// read the header of the row at Pos
		/** \param n    output the number of bytes of the row after the header
		 *  \return mask*4 + type **/
		int ReadHeader(SIZE64 Pos, int &sz, size_t &n);
		/// set fNextRow and fNextPos to the row
		void Seek(C_Int64 Row, bool use_ck);
		/// load a row to the memory
		void LoadRow(C_Int64 Row)
			{ if (Row != fCurRow) DoLoadRow(Row); }
		void DoLoadRow(C_Int64 Row);
		/// the packed bits of the row in memory
		const C_UInt8 *GetBits()
			{ return fBits ? fBits : DoGetBits(); }
		const C_UInt8 *DoGetBits();
		/// whether the row in memory has the indices of the ones or zeros
		bool IsSparse() const { return !fBits && !fDense && (fMaskIdx == 0); }
		/// the number of bits of the mask and the type in the header of a row
		static int HeaderShift(int NumMask)
		{
			int b = 2;
			for (; NumMask > 0; NumMask >>= 1) b ++;
			return b;
		}
		/// the bytes of masks in the block stream
		void SaveMask();
		void LoadMask();

		/// read_sp() for each type in memory
		template<typename MEM_TYPE> void ReadSparse(CdIterator &I,
			const CdSpSelection &sel, vector<int> &out_i, vector<MEM_TYPE> &out_x);

		/// throw an error of the data stream
		static void ThrowCorrupt();

		/// get a variable-length integer
		static COREARRAY_INLINE C_UInt32 GetVarInt(const C_UInt8 *&p,
			const C_UInt8 *end)
		{
			if (p >= end) ThrowCorrupt();
			C_UInt32 v = *p++;
			if (v >= 0x80)
			{
				v &= 0x7F;
				for (int shift=7; ; shift+=7)
				{
					if ((p >= end) || (shift > 28)) ThrowCorrupt();
					const C_UInt32 b = *p++;
					v |= (b & 0x7F) << shift;
					if (b < 0x80) break;
				}
			}
			return v;
		}

		/// call f(i) for each index in the sparse row in memory
		template<typename FUNC> COREARRAY_INLINE void ForEachIndex(FUNC f)
		{
			const C_UInt8 *p = fPtr;
			C_Int64 x = 0;
			for (; p < fEnd; x++)
			{
				x += GetVarInt(p, fEnd);
				if (x >= fRowLen) ThrowCorrupt();
				f(x);
			}
		}

		/// read n bits of a row from the bit st
		template<typename MEM_TYPE>
			MEM_TYPE *ReadBits(C_Int64 Row, C_Int64 st, C_Int64 n, MEM_TYPE *p)
		{
			LoadRow(Row);
			if ((n == fRowLen) && IsSparse())
			{
				// most of them are the same
				fill(p, p + n, VAL_CONV_FROM_U8(MEM_TYPE, fFlip ? 1 : 0));
				const MEM_TYPE v = VAL_CONV_FROM_U8(MEM_TYPE, fFlip ? 0 : 1);
				ForEachIndex([p, &v](C_Int64 i) { p[i] = v; });
				return p + n;
			}
			const C_UInt8 *s = GetBits() + (st >> 3);
			if (st & 7)
			{
				C_UInt8 b = *s++ >> (st & 7);
				for (int k=8-(st & 7); (k > 0) && (n > 0); k--, n--, b>>=1)
					*p++ = VAL_CONV_FROM_U8(MEM_TYPE, b & 0x01);
			}
			p = BIT1_CONV<MEM_TYPE>::Decode(s, n >> 3, p);
			s += n >> 3; n &= 7;
			if (n > 0)
			{
				C_UInt8 b = *s;
				for (; n > 0; n--, b>>=1)
					*p++ = VAL_CONV_FROM_U8(MEM_TYPE, b & 0x01);
			}
			return p;
		}

		/// read the selected bits of a row
		template<typename MEM_TYPE> MEM_TYPE *ReadBitsEx(C_Int64 Row,
			C_Int64 st, C_Int64 n, MEM_TYPE *p, const C_BOOL sel[])
		{
			LoadRow(Row);
			const C_UInt8 *s = GetBits() + (st >> 3);
			if (st & 7)
			{
				C_UInt8 b = *s++ >> (st & 7);
				for (int k=8-(st & 7); (k > 0) && (n > 0); k--, n--, b>>=1)
					if (*sel++) *p++ = VAL_CONV_FROM_U8(MEM_TYPE, b & 0x01);
			}
			p = BIT1_CONV<MEM_TYPE>::Decode2(s, n >> 3, p, sel);
			s += n >> 3; sel += (n >> 3) << 3; n &= 7;
			if (n > 0)
			{
				C_UInt8 b = *s;
				for (; n > 0; n--, b>>=1)
					if (*sel++) *p++ = VAL_CONV_FROM_U8(MEM_TYPE, b & 0x01);
			}
			return p;
		}

		/// append n elements
		template<typename MEM_TYPE>
			const MEM_TYPE *AppendBits(const MEM_TYPE *p, ssize_t n)
		{
			while (n > 0)
			{
				C_Int64 m = min((C_Int64)n, fRowLen - fBufCnt);
				n -= m;
				C_UInt8 *s = &fBuf[fBufCnt >> 3];
				const int k0 = fBufCnt & 7;
				fBufCnt += m;
				if (k0 > 0)
				{
					for (int k=k0; (k < 8) && (m > 0); k++, m--)
						*s |= (VAL_CONV_TO_U8(MEM_TYPE, *p++) & 0x01) << k;
					s ++;
				}
				p = BIT1_CONV<MEM_TYPE>::Encode(p, s, m >> 3);
				s += m >> 3; m &= 7;
				if (m > 0)
				{
					*s = 0;
					for (int k=0; k < m; k++)
						*s |= (VAL_CONV_TO_U8(MEM_TYPE, *p++) & 0x01) << k;
				}
				if (fBufCnt >= fRowLen) FlushRow();
			}
			return p;
		}
	};


	// =====================================================================
	// Template for Allocator for bit matrix
	// =====================================================================

	/// Template functions for allocator of bit matrix
	template<typename MEM_TYPE>
		struct COREARRAY_DLL_DEFAULT ALLOC_FUNC<TSpBit1, MEM_TYPE>
	{
		/// read an array from CdAllocator
		static MEM_TYPE *Read(CdIterator &I, MEM_TYPE *p, ssize_t n)
		{
			if (n <= 0) return p;
			CdSpBit1 *IT = static_cast<CdSpBit1*>(I.Handler);
			C_Int64 row = I.Ptr / IT->fRowLen;
			C_Int64 st = I.Ptr - row * IT->fRowLen;
			I.Ptr += n;
			for (; n > 0; row++, st=0)
			{
				const C_Int64 m = min((C_Int64)n, IT->fRowLen - st);
				p = IT->ReadBits(row, st, m, p);
				n -= m;
			}
			return p;
		}

		/// read an array from CdAllocator with selection
		static MEM_TYPE *ReadEx(CdIterator &I, MEM_TYPE *p, ssize_t n,
			const C_BOOL sel[])
		{
			if (n <= 0) return p;
			CdSpBit1 *IT = static_cast<CdSpBit1*>(I.Handler);
			C_Int64 row = I.Ptr / IT->fRowLen;
			C_Int64 st = I.Ptr - row * IT->fRowLen;
			I.Ptr += n;
			for (; n > 0; row++, st=0)
			{
				const C_Int64 m = min((C_Int64)n, IT->fRowLen - st);
				// the row is not loaded if nothing is selected
				C_Int64 i = 0;
				while ((i < m) && !sel[i]) i ++;
				if (i < m)
					p = IT->ReadBitsEx(row, st + i, m - i, p, sel + i);
				sel += m; n -= m;
			}
			return p;
		}

		/// write an array to CdAllocator, appending only
		static const MEM_TYPE *Write(CdIterator &I, const MEM_TYPE *p,
			ssize_t n)
		{
			if (n <= 0) return p;
			CdSpBit1 *IT = static_cast<CdSpBit1*>(I.Handler);
			if (I.Ptr != IT->fTotalCount)
				throw ErrArray("A sparse bit matrix can only be appended to.");
			IT->CheckWritable();
			p = IT->AppendBits(p, n);
			I.Ptr += n;
			return p;
		}
	};
}

#endif /* _HEADER_COREARRAY_BIT_MATRIX_ */
