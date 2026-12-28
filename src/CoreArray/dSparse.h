// ===========================================================
//     _/_/_/   _/_/_/  _/_/_/_/    _/_/_/_/  _/_/_/   _/_/_/
//      _/    _/       _/             _/    _/    _/   _/   _/
//     _/    _/       _/_/_/_/       _/    _/    _/   _/_/_/
//    _/    _/       _/             _/    _/    _/   _/
// _/_/_/   _/_/_/  _/_/_/_/_/     _/     _/_/_/   _/_/
// ===========================================================
//
// dSparse.h: Sparse array in GDS format
//
// Copyright (C) 2020    Xiuwen Zheng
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
 *	\file     dSparse.h
 *	\author   Xiuwen Zheng [zhengxwen@gmail.com]
 *	\version  1.0
 *	\date     2020
 *	\brief    Sparse array in GDS format
 *	\details
**/

#ifndef _HEADER_COREARRAY_SPARSE_GDS_
#define _HEADER_COREARRAY_SPARSE_GDS_

#include "dStruct.h"
#include <vector>
#include <math.h>
#include <typeinfo>


namespace CoreArray
{
	using namespace std;

	/// Sparse value type
	/** \tparam TYPE  data type, e.g C_Int8, ...
	**/
	template<typename TYPE> struct COREARRAY_DLL_DEFAULT TSpVal
	{
		typedef TYPE TType;
		C_Int64 Index;
		TType Val;
	};

	typedef TSpVal<C_Int8>    TSpInt8;    ///< 8-bit sparse integer (signed int)
	typedef TSpVal<C_UInt8>   TSpUInt8;   ///< 8-bit sparse integer (unsigned int)
	typedef TSpVal<C_Int16>   TSpInt16;   ///< 16-bit sparse integer (signed int)
	typedef TSpVal<C_UInt16>  TSpUInt16;  ///< 16-bit sparse integer (unsigned int)
	typedef TSpVal<C_Int32>   TSpInt32;   ///< 32-bit sparse integer (signed int)
	typedef TSpVal<C_UInt32>  TSpUInt32;  ///< 32-bit sparse integer (unsigned int)
	typedef TSpVal<C_Int64>   TSpInt64;   ///< 64-bit sparse integer (signed int)
	typedef TSpVal<C_UInt64>  TSpUInt64;  ///< 64-bit sparse integer (unsigned int)
	typedef TSpVal<C_Float32> TSpReal32;  ///< 32-bit sparse real number
	typedef TSpVal<C_Float64> TSpReal64;  ///< 64-bit sparse real number


	/// Trait of sparse Int8
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpInt8>
	{
		typedef C_Int8 TType;
		typedef C_Int8 ElmType;
		static const int trVal = COREARRAY_TR_SPARSE_INTEGER;
		static const unsigned BitOf = 8u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svInt8;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dSparseInt8"; }

		COREARRAY_INLINE static short Min() { return INT8_MIN; }
		COREARRAY_INLINE static short Max() { return INT8_MAX; }
	};


	/// Trait of sparse UInt8
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpUInt8>
	{
		typedef C_UInt8 TType;
		typedef C_UInt8 ElmType;
		static const int trVal = COREARRAY_TR_SPARSE_INTEGER;
		static const unsigned BitOf = 8u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svUInt8;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dSparseUInt8"; }

		COREARRAY_INLINE static unsigned short Min() { return 0; }
		COREARRAY_INLINE static unsigned short Max() { return UINT8_MAX; }
	};


	/// Trait of sparse Int16
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpInt16>
	{
		typedef C_Int16 TType;
		typedef C_Int16 ElmType;
		static const int trVal = COREARRAY_TR_SPARSE_INTEGER;
		static const unsigned BitOf = 16u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svInt16;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dSparseInt16"; }

		COREARRAY_INLINE static C_Int16 Min() { return INT16_MIN; }
		COREARRAY_INLINE static C_Int16 Max() { return INT16_MAX; }
	};


	/// Trait of sparse UInt16
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpUInt16>
	{
		typedef C_UInt16 TType;
		typedef C_UInt16 ElmType;
		static const int trVal = COREARRAY_TR_SPARSE_INTEGER;
		static const unsigned BitOf = 16u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svUInt16;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dSparseUInt16"; }

		COREARRAY_INLINE static C_UInt16 Min() { return 0; }
		COREARRAY_INLINE static C_UInt16 Max() { return UINT16_MAX; }
	};


	/// Trait of sparse Int32
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpInt32>
	{
		typedef C_Int32 TType;
		typedef C_Int32 ElmType;
		static const int trVal = COREARRAY_TR_SPARSE_INTEGER;
		static const unsigned BitOf = 32u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svInt32;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dSparseInt32"; }

		COREARRAY_INLINE static C_Int32 Min() { return INT32_MIN; }
		COREARRAY_INLINE static C_Int32 Max() { return INT32_MAX; }
	};


	/// Trait of sparse UInt32
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpUInt32>
	{
		typedef C_UInt32 TType;
		typedef C_UInt32 ElmType;
		static const int trVal = COREARRAY_TR_SPARSE_INTEGER;
		static const unsigned BitOf = 32u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svUInt32;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dSparseUInt32"; }

		COREARRAY_INLINE static C_UInt32 Min() { return 0; }
		COREARRAY_INLINE static C_UInt32 Max() { return UINT32_MAX; }
	};


	/// Trait of sparse Int64
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpInt64>
	{
		typedef C_Int64 TType;
		typedef C_Int64 ElmType;
		static const int trVal = COREARRAY_TR_SPARSE_INTEGER;
		static const unsigned BitOf = 64u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svInt64;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dSparseInt64"; }

		COREARRAY_INLINE static C_Int64 Min() { return numeric_limits<C_Int64>::min(); }
		COREARRAY_INLINE static C_Int64 Max() { return numeric_limits<C_Int64>::max(); }
	};


	/// Trait of sparse UInt64
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpUInt64>
	{
		typedef C_UInt64 TType;
		typedef C_UInt64 ElmType;
		static const int trVal = COREARRAY_TR_SPARSE_INTEGER;
		static const unsigned BitOf = 64u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svUInt64;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dSparseUInt64"; }

		COREARRAY_INLINE static C_UInt64 Min() { return 0; }
		COREARRAY_INLINE static C_UInt64 Max() { return numeric_limits<C_UInt64>::max(); }
	};


	/// Traits of 32-bit sparse real number
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpReal32>
	{
		typedef C_Float32 TType;
		typedef C_Float32 ElmType;

		static const int trVal = COREARRAY_TR_SPARSE_REAL;
		static const unsigned BitOf = 32u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svFloat32;

		static const char *StreamName() { return "dSparseReal32"; }
		static const char *TraitName() { return StreamName()+1; }

		COREARRAY_INLINE static C_Float32 Min() { return FLT_MIN; }
		COREARRAY_INLINE static C_Float32 Max() { return FLT_MAX; }
		COREARRAY_INLINE static C_Float32 Epsilon() { return FLT_EPSILON; }
		COREARRAY_INLINE static int Digits() { return FLT_MANT_DIG; }
	};


	/// Traits of 64-bit sparse real number
	template<> struct COREARRAY_DLL_DEFAULT TdTraits<TSpReal64>
	{
		typedef C_Float64 TType;
		typedef C_Float64 ElmType;

		static const int trVal = COREARRAY_TR_SPARSE_REAL;
		static const unsigned BitOf = 64u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svFloat64;

		static const char *StreamName() { return "dSparseReal64"; }
		static const char *TraitName() { return StreamName()+1; }

		COREARRAY_INLINE static C_Float64 Min() { return DBL_MIN; }
		COREARRAY_INLINE static C_Float64 Max() { return DBL_MAX; }
		COREARRAY_INLINE static C_Float64 Epsilon() { return DBL_EPSILON; }
		COREARRAY_INLINE static int Digits() { return DBL_MANT_DIG; }
	};


	namespace _INTERNAL
	{
		// test whether it is zero not

		inline static bool IS_ZERO(C_Int8 v)   { return v==0; }
		inline static bool IS_ZERO(C_UInt8 v)  { return v==0; }
		inline static bool IS_ZERO(C_Int16 v)  { return v==0; }
		inline static bool IS_ZERO(C_UInt16 v) { return v==0; }
		inline static bool IS_ZERO(C_Int32 v)  { return v==0; }
		inline static bool IS_ZERO(C_UInt32 v) { return v==0; }
		inline static bool IS_ZERO(C_Int64 v)  { return v==0; }
		inline static bool IS_ZERO(C_UInt64 v) { return v==0; }
		inline static bool IS_ZERO(C_Float32 v)
		{
			union union_type {
				C_Float32 val1;
				C_Int32 val2;
			} a;
			a.val1 = v;
			return a.val2==0;
		}
		inline static bool IS_ZERO(C_Float64 v)
		{
			union union_type {
				C_Float64 val1;
				C_Int64 val2;
			} a;
			a.val1 = v;
			return a.val2==0;
		}
		inline static bool IS_ZERO(const UTF8String &v) { return v.empty(); }
		inline static bool IS_ZERO(const UTF16String &v) { return v.empty(); }

		// fill a vector with zero

		inline static void SET_ZERO(C_Int8   *p, size_t n)
			{ memset(p, 0, n); }
		inline static void SET_ZERO(C_UInt8  *p, size_t n)
			{ memset(p, 0, n); }
		inline static void SET_ZERO(C_Int16  *p, size_t n)
			{ memset(p, 0, n << 1); }
		inline static void SET_ZERO(C_UInt16 *p, size_t n)
			{ memset(p, 0, n << 1); }
		inline static void SET_ZERO(C_Int32  *p, size_t n)
			{ memset(p, 0, n << 2); }
		inline static void SET_ZERO(C_UInt32 *p, size_t n)
			{ memset(p, 0, n << 2); }
		inline static void SET_ZERO(C_Int64  *p, size_t n)
			{ memset(p, 0, n << 3); }
		inline static void SET_ZERO(C_UInt64 *p, size_t n)
			{ memset(p, 0, n << 3); }
		inline static void SET_ZERO(C_Float32 *p, size_t n)
			{ memset(p, 0, n << 2); }
		inline static void SET_ZERO(C_Float64 *p, size_t n)
			{ memset(p, 0, n << 3); }
		inline static void SET_ZERO(UTF8String *p, size_t n)
			{ for (; n > 0; n--, p++) p->clear(); }
		inline static void SET_ZERO(UTF16String *p, size_t n)
			{ for (; n > 0; n--, p++) p->clear(); }

		/// read the number of zeros in the next block
		inline static C_Int64 read_nzero(BYTE_LE<CdAllocator> &SS, int &sz)
		{
			C_UInt16 v; SS >> v;
			if (v < 0xFFFF)
			{
				sz = sizeof(C_UInt16);
				return v;
			} else  {
				TdGDSPos w; SS >> w;
				sz = sizeof(C_UInt16) + GDS_POS_SIZE;
				return w;
			}
		}
	}


	// =====================================================================
	// Sparse integer/real number classes of GDS format
	// =====================================================================

	/// Extended sparse structure
	class COREARRAY_DLL_DEFAULT CdSpExStruct
	{
	public:
		/// constructor
		CdSpExStruct(int sz);

		/// read a matrix in a form of compressed sparse structure (nrow=cnt1, ncol=cnt2)
		virtual void SpRead(int st1, int st2, int cnt1, int cnt2,
			const C_BOOL *sel1, const C_BOOL *sel2,
			vector<int> &out_i, vector<int> &out_p, vector<double> &out_x,
			int &out_ncol, int &out_nrow) = 0;

	protected:
		const int SpElmSize;  ///< the size of element (e.g., 4 for C_Int32)
		TdGDSBlockID fIndexingID;       ///< indexing block ID
		CdBlockStream *fIndexingStream; ///< the GDS stream for indexing
		SIZE64 fTotalStreamSize;    ///< the total stream size
		SIZE64 fCurStreamPosition;  ///< the current stream position
		C_Int64 fCurIndex;   ///< the current array index
		C_Int64 fNumRecord;  ///< the number of records since the last checkpoint,
			///< or -1 if it is unknown; it is not stored in the file
		C_Int64 fNumIndex;   ///< the number of checkpoints in fIndexingStream
		vector<C_Int64> fArrayIndex;  ///< array indices in fIndexingStream
		C_Int64 fNumZero;    ///< the number of remaining zeros

		/// the cursor goes back to the beginning unless the reading finishes
		/** If the reading fails, the cursor stops in the damaged data, and the
		 *  records before it may be damaged as well. **/
		struct TReadGuard
		{
			CdSpExStruct &Obj;
			bool Finished;
			TReadGuard(CdSpExStruct &obj): Obj(obj), Finished(false) { }
			~TReadGuard()
				{ if (!Finished) Obj.fCurIndex = Obj.fCurStreamPosition = 0; }
		};

		/// loading function for serialization
		void SpLoad(CdReader &Reader, CdBlockStream *GDSStream,
			CdPipeMgrItem *PipeInfo, CdAllocator &Allocator);
		/// saving function for serialization
		void SpSave(CdWriter &Writer, CdBlockStream *GDSStream);
		/// write if the number of zero > 0
		void SpWriteZero(CdAllocator &Allocator);
		/// set stream position according to the index
		void SpSetPos(C_Int64 idx, CdAllocator &Allocator, C_Int64 TotalCount);
		/// append a checkpoint naming element Index at byte offset Pos
		void SpStoreIndex(C_Int64 Index, SIZE64 Pos);
		/// count a record written, keeping a checkpoint every 65536 records
		/** \param Index    the first element after the record
		 *  \param Pos      the byte offset after the record
		 *  \param MinSize  the smallest size of a record in bytes
		**/
		COREARRAY_INLINE void SpCountRecord(C_Int64 Index, SIZE64 Pos,
			int MinSize)
		{
			if (fNumRecord >= 0)
				fNumRecord ++;
			else
				fNumRecord = SpMaxNumRecord(Pos, MinSize);
			if (fNumRecord >= 65536)
			{
				SpStoreIndex(Index, Pos);
				fNumRecord = 0;
			}
		}
		/// keep the first Num of TotalCount elements, Num < TotalCount
		void SpTruncate(C_Int64 Num, CdAllocator &Allocator,
			C_Int64 TotalCount);
		/// remove what the stream holds after TotalCount elements
		void SpTrimTail(CdAllocator &Allocator, C_Int64 TotalCount);
		/// keep the first Num checkpoints
		void SpResizeIndex(C_Int64 Num);

	private:
		/// load array indices for random access
		inline void LoadArrayIndex();
		/// the largest possible number of records from the last checkpoint to Pos
		C_Int64 SpMaxNumRecord(SIZE64 Pos, int MinSize);
	};


	/// Container of sparse real number
	/** \tparam SP_TYPE    should be TSpReal32, TSpReal64
	**/
	template<typename SP_TYPE>
		class COREARRAY_DLL_DEFAULT CdSpArray: public CdArray<SP_TYPE>, public CdSpExStruct
	{
	public:
		template<typename ALLOC_TYPE, typename MEM_TYPE> friend struct ALLOC_FUNC;

		typedef SP_TYPE ElmType;
		typedef typename TdTraits<ElmType>::TType ElmTypeEx;

		/// constructor
		CdSpArray(): CdArray<SP_TYPE>(1), CdSpExStruct(sizeof(ElmTypeEx)) { }
		/// destructor
		virtual ~CdSpArray()
		{
			// the base destructor can no longer reach the zeros held in memory;
			// Synchronize() or CloseWriter() gives an error if it fails
			try { SpWriteZero(this->fAllocator); } catch (...) { }
		}

    	/// create a new CdSpArray<SP_TYPE> object
		virtual CdGDSObj *NewObject()
		{
			return (new CdSpArray<SP_TYPE>())->AssignPipe(*this);
		}

		/// synchronize data
		virtual void Synchronize()
		{
			SpWriteZero(this->fAllocator);
			CdArray<SP_TYPE>::Synchronize();
		}

		/// close the writing mode and sync the file
		virtual void CloseWriter()
		{
			SpWriteZero(this->fAllocator);
			CdArray<SP_TYPE>::CloseWriter();
		}

		/// get a list of CdBlockStream owned by this object, except fGDSStream
		/** The indexing stream has to be reported here as well, or deleting the
		 *  node frees only the data and leaves its index block behind. **/
		virtual void GetOwnBlockStream(vector<const CdBlockStream*> &Out) const
		{
			CdArray<SP_TYPE>::GetOwnBlockStream(Out);
			if (fIndexingStream) Out.push_back(fIndexingStream);
		}

		/// get a list of CdStream owned by this object, except fGDSStream
		virtual void GetOwnBlockStream(vector<CdStream*> &Out)
		{
			CdArray<SP_TYPE>::GetOwnBlockStream(Out);
			if (fIndexingStream) Out.push_back(fIndexingStream);
		}

		virtual void GetIndexStream(vector<const CdBlockStream*> &Out) const
		{
			Out.clear();
			if (fIndexingStream) Out.push_back(fIndexingStream);
		}

		/// read a matrix in a form of compressed sparse structure (nrow=cnt2, ncol=cnt1)
		virtual void SpRead(int st1, int st2, int cnt1, int cnt2,
			const C_BOOL *sel1, const C_BOOL *sel2,
			vector<int> &out_i, vector<int> &out_p, vector<double> &out_x,
			int &out_ncol, int &out_nrow)
		{
			if (st1<0 || st2<0 || cnt1<0 || cnt2<0)
				throw ErrContainer("Invalid input in SpRead()");
			switch (this->DimCnt())
			{
			case 1:
				{
					SpWriteZero(this->fAllocator);
					out_i.clear(); out_p.clear(); out_x.clear();
					out_p.push_back(0);
					CdIterator I = this->IterBegin();
					I.Ptr = st1;
					read_sp(I, cnt1, sel1, out_i, out_x);
					// single column: its CSC pointer ends at the total number of
					// non-zeros (was hard-coded to 1, dropping all but the first).
					out_p.push_back((int)out_x.size());
					out_ncol = 1;
					out_nrow = cnt1;
					if (sel1)
					{
						out_nrow = 0;
						for (int i=0; i < cnt1; i++) if (sel1[i]) out_nrow++;
					}
					break;
				}
			case 2:
				{
					SpWriteZero(this->fAllocator);
					out_i.clear(); out_p.clear(); out_x.clear();
					out_p.push_back(0);
					CdIterator I = this->IterBegin();
					for (int i1=0; i1 < cnt1; i1++)
					{
						if (!sel1 || sel1[i1])
						{
							I.Ptr = C_Int64(this->fDimension[1].DimLen) *
								(st1 + i1) + st2;
							read_sp(I, cnt2, sel2, out_i, out_x);
							out_p.push_back(out_x.size());
						}
					}
					out_ncol = out_p.size() - 1;
					out_nrow = cnt2;
					if (sel2)
					{
						out_nrow = 0;
						for (int i=0; i < cnt2; i++) if (sel2[i]) out_nrow++;
					}
					break;
				}
			default:
				throw ErrContainer(
					"CdSpArray<SP_TYPE> should be a vector or matrix.");
			}
		}

		/// set the length of the specified dimension
		virtual void SetDLen(int I, C_Int32 Value)
		{
			this->_SetDLenVarLen(I, Value);
		}

		/// append new data from an iterator
		/** Records are variable-length, so the byte range holding a span of
		 *  elements is found by walking the record stream. Two containers of
		 *  the same type encode a value the same way, so that range can then
		 *  be moved across as it stands, leaving only the checkpoints to place.
		**/
		virtual void AppendIter(CdIterator &I, C_Int64 Count)
		{
			this->_CheckAppend(Count);
			if ((Count >= 65536) && (typeid(*this) == typeid(*I.Handler)) &&
				this->fAllocator.BufStream())
			{
				CdSpArray<SP_TYPE> *Src =
					static_cast<CdSpArray<SP_TYPE>*>(I.Handler);
				if (Src->fAllocator.BufStream() &&
					AppendRecords(*Src, I.Ptr, Count))
					return;
			}
			// decode to values and encode them again one by one
			CdAbstractArray::AppendIter(I, Count);
		}

	protected:
		/// get the size in byte corresponding to the count 'Num'
		/** Only the size of all records is meaningful: new zeros are kept in
		 *  memory first, and shrinking the array goes through IterDone(),
		 *  which has already left out the records removed. **/
		virtual SIZE64 AllocSize(C_Int64)
		{
			return fTotalStreamSize;
		}

		/// append n zeros
		virtual void IterInit(CdIterator &I, SIZE64 n)
		{
			if ((I.Ptr == this->fTotalCount) && (n > 0))
			{
				fNumZero += n;
				this->fNeedUpdate = true;
			}
		}

		/// remove the last n elements
		virtual void IterDone(CdIterator &I, SIZE64 n)
		{
			if ((I.Ptr + n == this->fTotalCount) && (n > 0))
			{
				SpTruncate(I.Ptr, this->fAllocator, this->fTotalCount);
				this->fNeedUpdate = true;
			}
		}

		/// loading function for serialization
		virtual void Loading(CdReader &Reader, TdVersion Version)
		{
			CdArray<SP_TYPE>::Loading(Reader, Version);
			SpLoad(Reader, this->fGDSStream, this->fPipeInfo, this->fAllocator);
			this->_InitTail();
		}

		/// saving function for serialization
		virtual void Saving(CdWriter &Writer)
		{
			CdArray<SP_TYPE>::Saving(Writer);
			SpSave(Writer, this->fGDSStream);
		}

		/// set stream position to the corresponding array index
		inline void SetStreamPos(C_Int64 idx)
		{
			// the end of the last element is not the end of the stream if there
			// is a tail
			SpSetPos(idx, this->fAllocator,
				this->fTotalCount + (this->fHasTail ? 1 : 0));
		}

		/// set the size of the data and the checkpoints to the end of the last element
		virtual SIZE64 TrimTail()
		{
			SpTrimTail(this->fAllocator, this->fTotalCount);
			// the zeros of a record which is cut go back to the file now
			SpWriteZero(this->fAllocator);
			return fTotalStreamSize;
		}

		/// move the encoded records of Src[Start, Start+Count) to the tail
		/** \return false, having appended nothing, if the range does not both
		 *          start and end on a record boundary
		**/
		bool AppendRecords(CdSpArray<SP_TYPE> &Src, C_Int64 Start,
			C_Int64 Count)
		{
			// reading and writing share one stream position, so a container
			// cannot be both ends of the copy
			if (&Src == this) return false;

			// zeros wait in memory until they are flushed, and a byte offset
			// only describes what has reached the stream
			Src.SpWriteZero(Src.fAllocator);
			Src.fAllocator.BufStream()->FlushWrite();
			SpWriteZero(this->fAllocator);

			// an index inside a zero run leaves no record boundary to cut at
			Src.SetStreamPos(Start);
			if (Src.fCurIndex != Start) return false;
			const SIZE64 P1 = Src.fCurStreamPosition;
			Src.SetStreamPos(Start + Count);
			if (Src.fCurIndex != Start + Count) return false;
			const SIZE64 P2 = Src.fCurStreamPosition;
			if (P2 < P1) return false;

			// the records arrive in the same order and the same encoding, so
			// a source offset maps to the destination by a constant
			const SIZE64 Delta = fTotalStreamSize - P1;

			// going through the allocators keeps the copy in the coordinates
			// that P1 and P2 are expressed in
			Src.fAllocator.SetPosition(P1);
			this->fAllocator.SetPosition(fTotalStreamSize);
			C_UInt8 Buf[COREARRAY_STREAM_BUFFER];
			for (SIZE64 n = P2 - P1; n > 0; )
			{
				ssize_t m = (n <= (SIZE64)sizeof(Buf)) ? n : sizeof(Buf);
				Src.fAllocator.ReadData(Buf, m);
				this->fAllocator.WriteData(Buf, m);
				n -= m;
			}

			// checkpoints go in only once the bytes they point at are there:
			// a copy that fails part-way then leaves the table describing
			// nothing beyond the data, rather than the other way round
			if (this->fIndexingStream)
			{
				const C_Int64 OldNum = this->fNumIndex, OldRec = this->fNumRecord;
				try {
					IndexRecords(Src, Start, P1, P2, Delta);
				} catch (...) {
					// nothing is appended
					this->SpResizeIndex(OldNum);
					this->fNumRecord = OldRec;
					throw;
				}
			}
			fTotalStreamSize += P2 - P1;

			// check
			CdAllocArray::TDimItem &R = this->fDimension.front();
			this->fTotalCount += Count;
			if (this->fTotalCount >= R.DimElmCnt*(R.DimLen+1))
			{
				R.DimLen = this->fTotalCount / R.DimElmCnt;
				this->fNeedUpdate = true;
			}
			return true;
		}

		/// place the checkpoints for the records of Src in [P1, P2)
		void IndexRecords(CdSpArray<SP_TYPE> &Src, C_Int64 Start, SIZE64 P1,
			SIZE64 P2, SIZE64 Delta)
		{
			BYTE_LE<CdAllocator> SS(Src.fAllocator);
			SS.SetPosition(P1);
			SIZE64 pos = P1;
			C_Int64 idx = Start;
			while (pos < P2)
			{
				int sz;
				C_Int64 nzero = _INTERNAL::read_nzero(SS, sz);
				if (nzero == 0)
				{
					pos += sz + SpElmSize; idx ++;
					SS.SetPosition(pos);
				} else {
					pos += sz; idx += nzero;
				}
				// a checkpoint names the first element of the record that
				// follows it, and where that record starts
				this->SpCountRecord(this->fTotalCount + (idx - Start),
					pos + Delta, sizeof(C_UInt16));
			}
		}

		/// read data in a form of sparse structure
		void read_sp(CdIterator &I, int n, const C_BOOL *sel,
			vector<int> &out_i, vector<double> &out_x)
		{
			if (n <= 0) return;
			if (sel)
			{
				for (; n>0 && !*sel; n--, sel++) I.Ptr++;
			}
			int ii = 0;
			typename CdSpExStruct::TReadGuard Guard(*this);
			SetStreamPos(I.Ptr);
			BYTE_LE<CdAllocator> SS(this->fAllocator);
			while (n > 0)
			{
				// get the skip count
				ssize_t n_skip = 0;
				if (sel)
				{
					const C_BOOL *base_sel = sel;
					for (; n>0 && !*sel; n--) sel++;
					n_skip = sel - base_sel;
					if (n <= 0) { I.Ptr += n_skip; break; }
				}
				// skip
				int sz = sizeof(C_UInt16);
				C_Int64 nzero = -1;
				while (n_skip > 0)
				{
					nzero = _INTERNAL::read_nzero(SS, sz);
					if (nzero == 0)
					{
						// fCurIndex should be = I.Ptr
						this->fCurStreamPosition += sz + sizeof(ElmTypeEx);
						I.Allocator->SetPosition(this->fCurStreamPosition);
						I.Ptr++; this->fCurIndex = I.Ptr;
						nzero = -1; n_skip --;
					} else {
						C_Int64 m = nzero;
						if (this->fCurIndex < I.Ptr) m -= I.Ptr - this->fCurIndex;
						if (m > n_skip) m = n_skip;
						I.Ptr += m; n_skip -= m;
						if (I.Ptr - this->fCurIndex >= nzero)
						{
							this->fCurIndex = I.Ptr;
							this->fCurStreamPosition += sz;
							nzero = -1;
						}
					}
				}
				// read
				if (nzero < 0)
					nzero = _INTERNAL::read_nzero(SS, sz);
				if (nzero == 0)
				{
					// IT->fCurIndex should be = I.Ptr, *sel = TRUE
					ElmTypeEx Val; SS >> Val;
					out_i.push_back(ii++);
					out_x.push_back(Val);
					if (sel) sel++;
					this->fCurStreamPosition += sz + sizeof(Val);
					I.Ptr++; this->fCurIndex = I.Ptr; n--;
				} else {
					C_Int64 m = nzero;
					if (this->fCurIndex < I.Ptr) m -= I.Ptr - this->fCurIndex;
					if (m > n) m = n;
					I.Ptr += m; n -= m;
					if (sel)
					{
						for (; m > 0; m--) if (*sel++) ii++;
					} else
						ii += m;
					if (I.Ptr - this->fCurIndex >= nzero)
					{
						this->fCurIndex = I.Ptr;
						this->fCurStreamPosition += sz;
					}
				}
			}
			Guard.Finished = true;
		}
	};


	// =====================================================================
	// Template for Allocator for sparse array
	// =====================================================================

	/// Template functions for allocator of variable-length signed integer
	template<typename TYPE, typename MEM_TYPE>
		struct COREARRAY_DLL_DEFAULT ALLOC_FUNC<TSpVal<TYPE>, MEM_TYPE>
	{
		typedef TSpVal<TYPE> SP_TYPE;

		/// read an array from CdAllocator
		static MEM_TYPE *Read(CdIterator &I, MEM_TYPE *p, ssize_t n)
		{
			if (n <= 0) return p;
			CdSpArray<SP_TYPE> *IT = static_cast<CdSpArray<SP_TYPE>*>(I.Handler);
			IT->SpWriteZero(IT->fAllocator);
			typename CdSpArray<SP_TYPE>::TReadGuard Guard(*IT);
			IT->SetStreamPos(I.Ptr);
			BYTE_LE<CdAllocator> SS(I.Allocator);
			while (n > 0)
			{
				int sz;
				C_Int64 nzero = _INTERNAL::read_nzero(SS, sz);
				if (nzero == 0)
				{
					// IT->fCurIndex should be = I.Ptr (calling SetStreamPos)
					TYPE Val; SS >> Val;
					*p++ = VAL_CONVERT(MEM_TYPE, TYPE, Val);
					IT->fCurStreamPosition += sizeof(C_UInt16) + sizeof(Val);
					I.Ptr++; IT->fCurIndex = I.Ptr; n--;
				} else {
					C_Int64 m = nzero;
					if (IT->fCurIndex < I.Ptr) m -= I.Ptr - IT->fCurIndex;
					if (m > n) m = n;
					_INTERNAL::SET_ZERO(p, m); p += m;
					I.Ptr += m; n -= m;
					if (I.Ptr - IT->fCurIndex >= nzero)
					{
						IT->fCurIndex = I.Ptr;
						IT->fCurStreamPosition += sz;
					}
				}
			}
			Guard.Finished = true;
			return p;
		}

		/// read an array from CdAllocator with selection
		static MEM_TYPE *ReadEx(CdIterator &I, MEM_TYPE *p, ssize_t n,
			const C_BOOL sel[])
		{
			if (n <= 0) return p;
			for (; n>0 && !*sel; n--, sel++) I.Ptr++;
			CdSpArray<SP_TYPE> *IT = static_cast<CdSpArray<SP_TYPE>*>(I.Handler);
			IT->SpWriteZero(IT->fAllocator);
			typename CdSpArray<SP_TYPE>::TReadGuard Guard(*IT);
			IT->SetStreamPos(I.Ptr);
			BYTE_LE<CdAllocator> SS(I.Allocator);
			size_t n_zero_fill = 0;
			while (n > 0)
			{
				// get the skip count
				const C_BOOL *base_sel = sel;
				for (; n>0 && !*sel; n--) sel++;
				ssize_t n_skip = sel - base_sel;
				if (n <= 0) { I.Ptr += n_skip; break; }
				// skip
				int sz = sizeof(C_UInt16);
				C_Int64 nzero = -1;
				while (n_skip > 0)
				{
					nzero = _INTERNAL::read_nzero(SS, sz);
					if (nzero == 0)
					{
						// IT->fCurIndex should be = I.Ptr
						IT->fCurStreamPosition += sz + sizeof(TYPE);
						I.Allocator->SetPosition(IT->fCurStreamPosition);
						I.Ptr++; IT->fCurIndex = I.Ptr;
						nzero = -1; n_skip --;
					} else {
						C_Int64 m = nzero;
						if (IT->fCurIndex < I.Ptr) m -= I.Ptr - IT->fCurIndex;
						if (m > n_skip) m = n_skip;
						I.Ptr += m; n_skip -= m;
						if (I.Ptr - IT->fCurIndex >= nzero)
						{
							IT->fCurIndex = I.Ptr;
							IT->fCurStreamPosition += sz;
							nzero = -1;
						}
					}
				}
				// read
				if (nzero < 0)
					nzero = _INTERNAL::read_nzero(SS, sz);
				if (nzero == 0)
				{
					// IT->fCurIndex should be = I.Ptr, *sel = TRUE
					if (n_zero_fill > 0)
					{
						_INTERNAL::SET_ZERO(p, n_zero_fill); p += n_zero_fill;
						n_zero_fill = 0;
					}
					TYPE Val; SS >> Val;
					*p++ = VAL_CONVERT(MEM_TYPE, TYPE, Val);
					sel++;
					IT->fCurStreamPosition += sz + sizeof(Val);
					I.Ptr++; IT->fCurIndex = I.Ptr; n--;
				} else {
					C_Int64 m = nzero;
					if (IT->fCurIndex < I.Ptr) m -= I.Ptr - IT->fCurIndex;
					if (m > n) m = n;
					I.Ptr += m; n -= m;
					for (; m > 0; m--)
						if (*sel++) n_zero_fill ++;
					if (I.Ptr - IT->fCurIndex >= nzero)
					{
						IT->fCurIndex = I.Ptr;
						IT->fCurStreamPosition += sz;
					}
				}
			}
			Guard.Finished = true;
			if (n_zero_fill > 0)
			{
				_INTERNAL::SET_ZERO(p, n_zero_fill);
				p += n_zero_fill;
			}
			return p;
		}

		inline static void append_index(C_Int64 I, CdSpArray<SP_TYPE> *IT)
		{
			IT->SpCountRecord(I, IT->fTotalStreamSize, sizeof(C_UInt16));
		}

		/// write an array to CdAllocator
		static const MEM_TYPE *Write(CdIterator &I, const MEM_TYPE *p,
			ssize_t n)
		{
			if (n <= 0) return p;
			CdSpArray<SP_TYPE> *IT = static_cast<CdSpArray<SP_TYPE>*>(I.Handler);
			if (I.Ptr < IT->fTotalCount)
			{
				throw ErrArray("Insert integers wrong, only append integers.");
			} else if (I.Ptr == IT->fTotalCount)
			{
				// append
				I.Allocator->SetPosition(IT->fTotalStreamSize);
				BYTE_LE<CdAllocator> SS(I.Allocator);
				// for-loop
				for (; n > 0; n--, p++)
				{
					I.Ptr ++;
					if (!_INTERNAL::IS_ZERO(*p))
					{
						if (IT->fNumZero > 0)
						{
							const int up_bound = 0xFFFF - 1;
							if (IT->fNumZero <= up_bound*3)
							{
								while (IT->fNumZero > 0)
								{
									C_UInt16 L = (IT->fNumZero <= up_bound) ?
										IT->fNumZero : up_bound;
									SS << L;
									IT->fTotalStreamSize += sizeof(L);
									append_index(I.Ptr-1 - IT->fNumZero + L, IT);
									IT->fNumZero -= L;
								}
							} else {
								SS << C_UInt16(0xFFFF) << TdGDSPos(IT->fNumZero);
								IT->fTotalStreamSize += sizeof(C_UInt16) + GDS_POS_SIZE;
								IT->fNumZero = 0;
								append_index(I.Ptr-1, IT);
							}
						}
						SS << C_UInt16(0) << VAL_CONVERT(TYPE, MEM_TYPE, *p);
						IT->fTotalStreamSize += sizeof(C_UInt16) + sizeof(TYPE);
						append_index(I.Ptr, IT);
					} else {
						IT->fNumZero ++;
					}
				}
			} else
				throw ErrArray("Invalid position for writing data.");
			return p;
		}
	};


	// =====================================================================
	// Sparse integer/real numbers in GDS files
	// =====================================================================

	typedef CdSpArray<TSpInt8>      CdSparseInt8;
	typedef CdSpArray<TSpUInt8>     CdSparseUInt8;
	typedef CdSpArray<TSpInt16>     CdSparseInt16;
	typedef CdSpArray<TSpUInt16>    CdSparseUInt16;
	typedef CdSpArray<TSpInt32>     CdSparseInt32;
	typedef CdSpArray<TSpUInt32>    CdSparseUInt32;
	typedef CdSpArray<TSpInt64>     CdSparseInt64;
	typedef CdSpArray<TSpUInt64>    CdSparseUInt64;
	typedef CdSpArray<TSpReal32>    CdSparseReal32;
	typedef CdSpArray<TSpReal64>    CdSparseReal64;


	/// get whether it is a sparse array or not
	bool IsSparseArray(CdGDSObj *Obj);

}

#endif /* _HEADER_COREARRAY_SPARSE_GDS_ */
