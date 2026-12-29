// ===========================================================
//     _/_/_/   _/_/_/  _/_/_/_/    _/_/_/_/  _/_/_/   _/_/_/
//      _/    _/       _/             _/    _/    _/   _/   _/
//     _/    _/       _/_/_/_/       _/    _/    _/   _/_/_/
//    _/    _/       _/             _/    _/    _/   _/
// _/_/_/   _/_/_/  _/_/_/_/_/     _/     _/_/_/   _/_/
// ===========================================================
//
// dStrGDS.h: GDS format with character types and functions
//
// Copyright (C) 2007-2020    Xiuwen Zheng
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
 *	\file     dStrGDS.h
 *	\author   Xiuwen Zheng [zhengxwen@gmail.com]
 *	\version  1.0
 *	\date     2007 - 2020
 *	\brief    GDS format with character types and functions
 *	\details
**/

#ifndef _HEADER_COREARRAY_STRING_GDS_
#define _HEADER_COREARRAY_STRING_GDS_

#include "dStruct.h"

#include <typeinfo>


namespace CoreArray
{
	// =======================================================================
	// Fixed-length string
	// =======================================================================

	/// Fixed-length array
	/** \tparam TYPE  data type, e.g C_UTF8, C_UTF16 and C_UTF32
	**/
	template<typename TYPE> struct COREARRAY_DLL_DEFAULT FIXED_LEN
	{
		typedef TYPE TType;
	};


	template<> struct COREARRAY_DLL_DEFAULT TdTraits< FIXED_LEN<C_UTF8> >
	{
		typedef UTF8String TType;
		typedef C_UTF8 ElmType;
		typedef char RawType;
		static const int trVal = COREARRAY_TR_FIXED_LEN_STRING;
		static const unsigned BitOf = 8u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svStrUTF8;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dFStr8"; }
	};

	template<> struct COREARRAY_DLL_DEFAULT TdTraits< FIXED_LEN<C_UTF16> >
	{
		typedef UTF16String TType;
		typedef C_UTF16 ElmType;
		typedef C_UTF16 RawType;
		static const int trVal = COREARRAY_TR_FIXED_LEN_STRING;
		static const unsigned BitOf = 16u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svStrUTF16;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dFStr16"; }
	};

	template<> struct COREARRAY_DLL_DEFAULT TdTraits< FIXED_LEN<C_UTF32> >
	{
		typedef UTF32String TType;
		typedef C_UTF32 ElmType;
		typedef C_UTF32 RawType;
		static const int trVal = COREARRAY_TR_FIXED_LEN_STRING;
		static const unsigned BitOf = 32u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svCustomStr;

		static const char *TraitName() { return StreamName()+1; }
		static const char *StreamName() { return "dFStr32"; }
	};



	/// Fixed-length string container
	/** \tparam TYPE  should be C_UTF8, C_UTF16 or C_UTF32
	 *  \sa  CdFStr8, CdFStr16, CdFStr32
	**/
	template<typename TYPE> class COREARRAY_DLL_DEFAULT CdFixedStr:
		public CdArray< FIXED_LEN<TYPE> >
	{
	public:
		typedef typename TdTraits< FIXED_LEN<TYPE> >::TType TType;
		typedef TYPE ElmType;

		CdFixedStr(): CdArray< FIXED_LEN<TYPE> >()
		{
			this->vElmSize_Ptr = 0;
		}

		virtual CdGDSObj *NewObject()
		{
			return (new CdFixedStr<TYPE>)->AssignPipe(*this);
		}

		COREARRAY_INLINE ssize_t MaxLength() const
		{
			return this->fElmSize / (TdTraits<TYPE>::BitOf/8);
		}

		/// set the maximum length of fixed-length string
		void SetMaxLength(ssize_t NewLen)
		{
			if (NewLen > 0)
				this->SetElmSize(NewLen * (TdTraits<TYPE>::BitOf/8));
			else
				throw ErrArray("CdFixedStr::SetMaxLength, invalid parameter.");
		}

	protected:

		/// loading function for serialization
		virtual void Loading(CdReader &Reader, TdVersion Version)
		{
			static const char *VAR_ESIZE = "ESIZE";
			C_UInt32 esize = 0;
			Reader[VAR_ESIZE] >> esize;
			this->vElmSize_Ptr = Reader.PropPosition(VAR_ESIZE);
			this->fElmSize = esize;
			CdAllocArray::Loading(Reader, Version);
		}

		/// saving function for serialization
		virtual void Saving(CdWriter &Writer)
		{
			static const char *VAR_ESIZE = "ESIZE";
			Writer[VAR_ESIZE] << C_UInt32(this->fElmSize);
			this->vElmSize_Ptr = Writer.PropPosition(VAR_ESIZE);
			CdAllocArray::Saving(Writer);
		}

		virtual void UpdateInfoExt(CdBufStream *Sender)
		{
			if (this->vElmSize_Ptr != 0)
			{
				this->fGDSStream->SetPosition(this->vElmSize_Ptr);
				BYTE_LE<CdStream>(this->fGDSStream) << C_UInt32(this->fElmSize);
			}
		}

	private:
		SIZE64 vElmSize_Ptr;
	};



	/// Template functions for allocator
	
	template<typename TYPE, typename MEM_TYPE>
		struct COREARRAY_DLL_DEFAULT ALLOC_FUNC<FIXED_LEN<TYPE>, MEM_TYPE>
	{
		/// string type
		typedef typename TdTraits< FIXED_LEN<TYPE> >::TType StrType;

		/// read an array from CdAllocator
		static MEM_TYPE *Read(CdIterator &I, MEM_TYPE *p, ssize_t n)
		{
			if (n <= 0) return p;
			const typename TdTraits< FIXED_LEN<TYPE> >::RawType ZERO_CHAR = 0;
			const ssize_t ElmSize =
				static_cast<CdAllocArray*>(I.Handler)->ElmSize();
			const ssize_t N = ElmSize / sizeof(TYPE);
			StrType s(N, ZERO_CHAR), ss;

			// TODO: check string object
			I.Allocator->SetPosition(I.Ptr);
			I.Ptr += n * ElmSize;
			for (; n > 0; n--)
			{
				s.resize(N);
				I.Allocator->ReadData((void*)s.c_str(), ElmSize);
				size_t pos = s.find(ZERO_CHAR);
				if (pos != string::npos) s.resize(pos);
				COREARRAY_ENDIAN_LE_TO_NT_ARRAY((TYPE*)s.c_str(), s.size());
				ss.assign(s.begin(), s.end()); // compatible with platforms
				ValCvtArray(p, &ss, 1);
				p ++;
			}
			return p;
		}

		/// read an array from CdAllocator with selection
		static MEM_TYPE *ReadEx(CdIterator &I, MEM_TYPE *p, ssize_t n,
			const C_BOOL sel[])
		{
			if (n <= 0) return p;
			const ssize_t ElmSize =
				static_cast<CdAllocArray*>(I.Handler)->ElmSize();
			for (; n>0 && !*sel; n--, sel++) I.Ptr += ElmSize;
			const typename TdTraits< FIXED_LEN<TYPE> >::RawType ZERO_CHAR = 0;
			const ssize_t N = ElmSize / sizeof(TYPE);
			StrType s(N, ZERO_CHAR), ss;

			// TODO: check string object
			I.Allocator->SetPosition(I.Ptr);
			I.Ptr += n * ElmSize;
			for (; n > 0; n--)
			{
				if (*sel++)
				{
					s.resize(N);
					I.Allocator->ReadData((void*)s.c_str(), ElmSize);
					size_t pos = s.find(ZERO_CHAR);
					if (pos != string::npos) s.resize(pos);
					COREARRAY_ENDIAN_LE_TO_NT_ARRAY((TYPE*)s.c_str(), s.size());
					ss.assign(s.begin(), s.end()); // compatible with platforms
					ValCvtArray(p, &ss, 1);
					p ++;
				} else {
					I.Allocator->SetPosition(
						I.Allocator->Position() + ElmSize);
				}
			}
			return p;
		}

		/// write an array to CdAllocator
		static const MEM_TYPE *Write(CdIterator &I, const MEM_TYPE *p, ssize_t n)
		{
			if (n <= 0) return p;
			CdFixedStr<TYPE> *Ary = static_cast< CdFixedStr<TYPE>* >(I.Handler);
			ssize_t ElmSize = Ary->ElmSize();
			StrType s;

			// determine whether need to extend ElmSize
			ssize_t MaxSize = 0;
			const MEM_TYPE *pp = p;
			for (ssize_t m=n; m > 0; m--, pp++)
			{
				VAL_CONV<StrType, MEM_TYPE>::Cvt(&s, pp, 1);
				ssize_t L = s.size()*sizeof(TYPE);
				if (L > MaxSize) MaxSize = L;
			}

			if (MaxSize > ElmSize)
			{
				Ary->SetMaxLength(MaxSize / sizeof(TYPE));
				I.Ptr = (I.Ptr / ElmSize) * MaxSize;
				ElmSize = MaxSize;
			}

			I.Allocator->SetPosition(I.Ptr);
			I.Ptr += n * ElmSize;
			const size_t N = ElmSize / sizeof(TYPE);

			for (; n > 0; n--)
			{
				VAL_CONV<StrType, MEM_TYPE>::Cvt(&s, p, 1);
				COREARRAY_ENDIAN_NT_TO_LE_ARRAY((TYPE*)s.c_str(), s.size());
				s.resize(N, 0);
				I.Allocator->WriteData(s.c_str(), ElmSize);
				p ++;
			}

			return p;
		}
	};


	/// Fixed-length UTF-8 string
	typedef CdFixedStr<C_UTF8>     CdFStr8;
	/// Fixed-length UTF-16 string
	typedef CdFixedStr<C_UTF16>    CdFStr16;
	/// Fixed-length UTF-32 string
	typedef CdFixedStr<C_UTF32>    CdFStr32;



	// =======================================================================
	// Variable-length null-terminated string (C string)
	// =======================================================================

	/// Variable-length array
	/** \tparam TYPE  data type, e.g C_UTF8, C_UTF16 and C_UTF32
	**/
	template<typename TYPE> struct COREARRAY_DLL_DEFAULT C_STRING
	{
		typedef TYPE TType;
	};

	template<> struct COREARRAY_DLL_DEFAULT TdTraits< C_STRING<C_UTF8> >
	{
		typedef UTF8String TType;
		typedef C_UTF8 ElmType;
		typedef char RawType;
		static const int trVal = COREARRAY_TR_VARIABLE_LEN_STRING;
		static const unsigned BitOf = 8u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svStrUTF8;

		static const char *StreamName() { return "dVStr8"; }
		static const char *TraitName() { return StreamName()+1; }
	};

	template<> struct COREARRAY_DLL_DEFAULT TdTraits< C_STRING<C_UTF16> >
	{
		typedef UTF16String TType;
		typedef C_UTF16 ElmType;
		typedef C_UTF16 RawType;
		static const int trVal = COREARRAY_TR_VARIABLE_LEN_STRING;
		static const unsigned BitOf = 16u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svStrUTF16;

		static const char *StreamName() { return "dVStr16"; }
		static const char *TraitName() { return StreamName()+1; }
	};

	template<> struct COREARRAY_DLL_DEFAULT TdTraits< C_STRING<C_UTF32> >
	{
		typedef UTF32String TType;
		typedef C_UTF32 ElmType;
		typedef C_UTF32 RawType;
		static const int trVal = COREARRAY_TR_VARIABLE_LEN_STRING;
		static const unsigned BitOf = 32u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svCustomStr;

		static const char *StreamName() { return "dVStr32"; }
		static const char *TraitName() { return StreamName()+1; }
	};


	/// Variable-length string container
	/** \tparam T  should be C_STRING<C_UTF8>,
	 *             C_STRING<C_UTF16> or C_STRING<C_UTF32>
	 *  \sa  CdVStr8, CdVStr16, CdVStr32
	**/
	template<typename TYPE> class COREARRAY_DLL_DEFAULT CdCString:
		public CdArray< C_STRING<TYPE> >
	{
	public:
		template<typename ALLOC_TYPE, typename MEM_TYPE> friend struct ALLOC_FUNC;

		typedef typename TdTraits< C_STRING<TYPE> >::TType TType;
		typedef TYPE ElmType;
		typedef typename TdTraits< C_STRING<TYPE> >::RawType RawType;

		CdCString(): CdArray< C_STRING<TYPE> >()
		{
			this->_ActualPosition = 0;
			this->_CurrentIndex = 0;
			this->_TotalSize = 0;
			this->fIndexingID = 0;
		}

		/// get a list of CdBlockStream owned by this object, except fGDSStream
		virtual void GetOwnBlockStream(vector<const CdBlockStream*> &Out) const
		{
			CdArray< C_STRING<TYPE> >::GetOwnBlockStream(Out);
			if (fPersistIndex.Stream()) Out.push_back(fPersistIndex.Stream());
		}

		/// get a list of CdStream owned by this object, except fGDSStream
		virtual void GetOwnBlockStream(vector<CdStream*> &Out)
		{
			CdArray< C_STRING<TYPE> >::GetOwnBlockStream(Out);
			if (fPersistIndex.Stream()) Out.push_back(fPersistIndex.Stream());
		}

		virtual void GetIndexStream(vector<const CdBlockStream*> &Out) const
		{
			Out.clear();
			if (fPersistIndex.Stream()) Out.push_back(fPersistIndex.Stream());
		}

        virtual CdGDSObj *NewObject()
		{
			return (new CdCString<TYPE>)->AssignPipe(*this);
		}

		virtual void SetDLen(int I, C_Int32 Value)
		{
			this->_CheckSetDLen(I, Value);
			CdAllocArray::TDimItem &pDim = this->fDimension[I];
			if (pDim.DimLen != Value)
				throw ErrArray("The current version does not support this function.");
		}

		/// append Count elements from an iterator
		/** If the source is a container of exactly the same type, the on-disk
		 *  encoding of the two is identical, so the elements can be appended as
		 *  a raw byte block instead of being decoded and re-encoded one string
		 *  at a time. Otherwise fall back to the element-wise implementation.
		**/
		virtual void AppendIter(CdIterator &I, C_Int64 Count)
		{
			this->_CheckAppend(Count);
			if ((Count > 0) && (typeid(*this) == typeid(*I.Handler)))
			{
				CdCString<TYPE> *Src = static_cast< CdCString<TYPE>* >(I.Handler);
				CdBufStream *DstBuf = this->fAllocator.BufStream();
				C_Int64 Idx = I.Ptr / sizeof(TYPE), IdxEnd = Idx + Count;
				if ((Src != this) && DstBuf && Src->fAllocator.BufStream() &&
					(Idx >= 0) && (IdxEnd <= Src->fTotalCount))
				{
					// the byte range [pS, pE) holding the source elements
					Src->_Find_Position(Idx);
					SIZE64 pS = Src->_ActualPosition, pE;
					if (IdxEnd < Src->fTotalCount)
					{
						Src->_Find_Position(IdxEnd);
						pE = Src->_ActualPosition;
					} else
						pE = Src->_Find_End();

					// Copy the block to the end of this container. A large block
					// is copied between the underlying streams, which move whole
					// compressed blocks over unchanged when both containers use
					// the same random-access compression. A small one is
					// compressed again, so that appending many small containers
					// does not leave as many small compressed blocks behind.
					// A source still being compressed cannot be read back, and
					// is left to CopyTo to report that.
					this->_SetLargeBuffer();
					DstBuf->SetPosition(this->_TotalSize);
					CdBufStream *SrcBuf = Src->fAllocator.BufStream();
					if ((Count >= 65536) && !(Src->PipeInfo() &&
						Src->PipeInfo()->WriteMode(*SrcBuf)))
					{
						SrcBuf->FlushWrite();
						DstBuf->CopyFrom(*SrcBuf->Stream(), pS, pE - pS);
					} else
						Src->fAllocator.CopyTo(*DstBuf, pS, pE - pS);

					// Carry the checkpoints over. Appended element
					// fTotalCount+k is source element Idx+k, and the two lie a
					// constant Delta apart in their streams, so each checkpoint
					// is just a source offset plus Delta. Asking the source for
					// those offsets reuses its own index: when the two
					// containers share the stride alignment every answer is an
					// O(1) lookup, and otherwise it degrades to one forward
					// walk of the copied range rather than a second parse.
					if (fPersistIndex.Stream())
					{
						const C_Int64 SD = CdVarLenIndex::STRIDE;
						SIZE64 Delta = this->_TotalSize - pS;
						C_Int64 base = this->fTotalCount;
						for (C_Int64 t = (base/SD + 1) * SD; t <= base + Count;
							t += SD)
						{
							C_Int64 si = Idx + (t - base);
							if (si < Src->fTotalCount)
							{
								Src->_Find_Position(si);
								fPersistIndex.Store(t,
									Src->_ActualPosition + Delta);
							} else {
								// one past the copied range: its offset is the
								// end of the block, not a locatable element
								fPersistIndex.Store(t, pE + Delta);
							}
						}
						this->fNeedUpdate = true;
					}

					// the copy and the checkpoint lookups leave the source stream
					// away from the end of the block; _Find_Position only
					// re-seeks when the index moves, so the source cursor has to
					// be left consistent with it here
					Src->_ActualPosition = pE;
					Src->_CurrentIndex = IdxEnd;
					Src->fAllocator.SetPosition(pE);

					this->_TotalSize += (pE - pS);
					this->_ActualPosition = this->_TotalSize;
					I.Ptr += Count * sizeof(TYPE);

					// update the total count and the first dimension
					CdAllocArray::TDimItem &R = this->fDimension.front();
					this->fTotalCount += Count;
					if (this->fTotalCount >= R.DimElmCnt*(R.DimLen+1))
					{
						R.DimLen = this->fTotalCount / R.DimElmCnt;
						this->_SetFlushEvent();
						this->fNeedUpdate = true;
					}
					this->_CurrentIndex = this->fTotalCount;
					fIndexing.Reset(this->fTotalCount);
					return;
				}
			}
			CdAllocArray::AppendIter(I, Count);
		}

	protected:
		/// indexing object
		CdStreamIndex fIndexing;

		/// the size in byte of an empty string: a null character
		static const ssize_t EMPTY_SIZE = sizeof(TYPE);

		/// append n empty strings
		virtual void IterInit(CdIterator &I, SIZE64 n)
		{
			const C_Int64 Idx = I.Ptr / sizeof(TYPE);
			if ((Idx == this->fTotalCount) && (n > 0))
			{
				this->fAllocator.ZeroFill(this->_TotalSize, n * EMPTY_SIZE);
				fPersistIndex.StoreFixed(Idx, n, this->_TotalSize, EMPTY_SIZE);
				this->_TotalSize += n * EMPTY_SIZE;
				_SetCursorEnd(Idx + n);
				this->fNeedUpdate = true;
			}
		}

		/// remove the last n elements
		virtual void IterDone(CdIterator &I, SIZE64 n)
		{
			const C_Int64 Idx = I.Ptr / sizeof(TYPE);
			if ((Idx + n) == this->fTotalCount)
			{
				_Find_Position(Idx);
				this->_TotalSize = this->_ActualPosition;
				// the data past Idx is going away; the checkpoints beyond it
				// would otherwise still be counted by the stream size
				fPersistIndex.Truncate(Idx);
				_SetCursorEnd(Idx);
				this->fNeedUpdate = true;
			}
		}

		/// set the size of the data and the checkpoints to the end of the last string
		virtual SIZE64 TrimTail()
		{
			SIZE64 pos = -1;
			try {
				pos = _Find_End();
			} catch (...) { }
			if (pos != this->_TotalSize)
			{
				const SIZE64 p = pos;
				const bool usable = fPersistIndex.Usable();
				_ResetCursor();
				fPersistIndex.SetUsable(false);
				pos = _Find_End();
				if (pos == p) fPersistIndex.SetUsable(usable);
			}
			this->_TotalSize = pos;
			fPersistIndex.Truncate(this->fTotalCount);
			_SetCursorEnd(this->fTotalCount);
			return this->_TotalSize;
		}

		/// the array has Count elements now, and the cursor is at the end
		void _SetCursorEnd(C_Int64 Count)
		{
			this->_ActualPosition = this->_TotalSize;
			this->_CurrentIndex = Count;
			fIndexing.Reset(Count);
		}

		virtual SIZE64 AllocSize(C_Int64 Num)
		{
			if (Num >= this->fTotalCount)
			{
				return this->_TotalSize +
					(Num - this->fTotalCount) * EMPTY_SIZE;
			} else if (Num > 0)
			{
				_Find_Position(Num);
				return _ActualPosition;
			} else
				return 0;
		}

		virtual void Loading(CdReader &Reader, TdVersion Version)
		{
			CdAllocArray::Loading(Reader, Version);

			this->_ActualPosition = 0;
			this->_CurrentIndex = 0;
			this->_TotalSize = 0;
			this->_InitTail();
			fIndexing.Reset(this->fTotalCount);
			fIndexing.Initialize();

			fPersistIndex.Clear();

			if (this->fGDSStream)
			{
				if (this->fPipeInfo)
				{
					this->_TotalSize = this->fPipeInfo->StreamTotalIn();
				} else {
					if (this->fAllocator.BufStream())
						this->_TotalSize = this->fAllocator.BufStream()->GetSize();
				}
				// files written before the checkpoint table existed have no
				// such property, so it has to be optional here
				if (Reader.HaveProperty(CdVarLenIndex::VarName()))
				{
					Reader[CdVarLenIndex::VarName()] >> fIndexingID;
					fPersistIndex.Attach(
						this->fGDSStream->Collection()[fIndexingID]);
				}
			}
		}

		virtual void Saving(CdWriter &Writer)
		{
			CdAllocArray::Saving(Writer);
			if (this->fGDSStream)
			{
				if (!fPersistIndex.Stream())
				{
					fPersistIndex.Attach(
						this->fGDSStream->Collection().NewBlockStream());
				}
				fIndexingID = fPersistIndex.Stream()->ID();
				Writer[CdVarLenIndex::VarName()] << fIndexingID;
			}
		}

		SIZE64 _ActualPosition;
		C_Int64 _CurrentIndex;
		SIZE64 _TotalSize;

		/// on-disk checkpoint table, complete as soon as the data is written
		CdVarLenIndex fPersistIndex;
		/// block ID of the on-disk checkpoint table
		TdGDSBlockID fIndexingID;

		/// go back to the first string after a failed reading
		/** The strings read before the error may be damaged as well, so neither
		 *  the cursor nor the positions kept in fIndexing can be trusted. **/
		void _ResetCursor()
		{
			this->_ActualPosition = 0;
			this->_CurrentIndex = 0;
			fIndexing.Reset(this->fTotalCount);
		}

		/// compare the cursor with the on-disk checkpoint
		COREARRAY_INLINE void _CheckCursor()
		{
			if (!(this->_CurrentIndex % CdVarLenIndex::STRIDE))
			{
				if (!fPersistIndex.Match(this->_CurrentIndex, this->_ActualPosition))
					_CheckRest();
			}
		}

		/// the cursor is not at the checkpoint, so either of them is wrong
		/** The strings are fine if they agree with a later checkpoint, or the
		 *  rest of them ends at the end of the data, and then the checkpoints
		 *  are not used any more. **/
		void _CheckRest()
		{
			const C_Int64 idx = this->_CurrentIndex;
			const SIZE64 pos = this->_ActualPosition;
			bool ok = false;
			fPersistIndex.SetUsable(false);
			try {
				while (!ok && (this->_CurrentIndex < this->fTotalCount))
				{
					_SkipString();
					ok = !(this->_CurrentIndex % CdVarLenIndex::STRIDE) &&
						fPersistIndex.Confirm(this->_CurrentIndex,
							this->_ActualPosition);
				}
				if (!ok) ok = (this->_ActualPosition == this->_TotalSize);
			} catch (...) { ok = false; }
			if (!ok)
			{
				fPersistIndex.SetUsable(true);
				throw ErrArray("Damaged strings found before element %lld.",
					(long long)idx + 1);
			}
			this->_CurrentIndex = idx;
			this->_ActualPosition = pos;
			fIndexing.Reposition(idx);
			this->fAllocator.SetPosition(pos);
		}

		COREARRAY_INLINE TType _ReadString()
		{
			TType s;
			while (true)
			{
				TYPE ch;
				this->fAllocator.ReadVar(ch);
				if (ch != 0) s.push_back(ch); else break;
			}
			this->_ActualPosition += sizeof(TYPE) * (s.size() + 1);
			fIndexing.Forward(this->_ActualPosition);
			this->_CurrentIndex ++;
			_CheckCursor();
			COREARRAY_ENDIAN_LE_TO_NT_ARRAY((TYPE*)s.c_str(), s.size());
			return s;
		}

		COREARRAY_INLINE void _SkipString()
		{
			// the cursor does not move if the reading fails in the middle
			SIZE64 pos = this->_ActualPosition;
			TYPE ch;
			do {
				this->fAllocator.ReadVar(ch);
				pos += sizeof(ch);
			} while (ch != 0);
			this->_ActualPosition = pos;
			this->_CurrentIndex ++;
			fIndexing.Forward(this->_ActualPosition);
			_CheckCursor();
		}

		COREARRAY_INLINE void _WriteString(const TType &val)
		{
			TYPE ch = 0;
			size_t pos = val.find(ch);
			if (pos == string::npos) pos = val.length();
			ssize_t str_size = pos * sizeof(TYPE);

			ssize_t old_len = 0;
			this->fAllocator.SetPosition(this->_ActualPosition);
			do {
				this->fAllocator.ReadData(&ch, sizeof(ch));
				if (ch != 0) old_len += sizeof(TYPE);
			} while (ch != 0);

			if (old_len != str_size)
			{
				this->fAllocator.Move(this->_ActualPosition + old_len,
					this->_ActualPosition + str_size,
					this->_TotalSize - this->_ActualPosition - old_len);
				this->_TotalSize += (str_size - old_len);
				// everything after this element just moved by a constant
				fPersistIndex.Shift(this->_CurrentIndex, str_size - old_len);
				this->fNeedUpdate = true;
			}

			BYTE_LE<CdAllocator> ss(this->fAllocator);
			ss.SetPosition(this->_ActualPosition);
			ss.W((TYPE*)val.c_str(), pos+1);

			this->_ActualPosition += str_size + sizeof(ch);
			this->_CurrentIndex ++;
			fIndexing.Reset(this->fTotalCount);
		}

		COREARRAY_INLINE void _AppendString(const TType &val)
		{
			const RawType ch = 0;
			size_t pos = val.find(ch);
			if (pos == string::npos) pos = val.length();

			BYTE_LE<CdAllocator> ss(this->fAllocator);
			ss.SetPosition(this->_TotalSize);
			ss.W((TYPE*)val.c_str(), pos+1);

			this->_ActualPosition = this->_TotalSize = ss.Position();
			this->_CurrentIndex ++;
			// the new element ends where the next one starts, so once the
			// count reaches a multiple of STRIDE this is that element's offset
			if (!(this->_CurrentIndex % CdVarLenIndex::STRIDE))
			{
				fPersistIndex.Store(this->_CurrentIndex, this->_TotalSize);
				this->fNeedUpdate = true;
			}
			fIndexing.Reset(this->_CurrentIndex);
		}

		/// the byte offset after the last string
		SIZE64 _Find_End()
		{
			if (!this->fHasTail) return this->_TotalSize;
			if (this->fTotalCount <= 0) return 0;
			if (this->_CurrentIndex != this->fTotalCount)
			{
				_Find_Position(this->fTotalCount - 1);
				try {
					_SkipString();
				} catch (...) {
					_ResetCursor(); throw;
				}
			}
			return this->_ActualPosition;
		}

		COREARRAY_INLINE void _Find_Position(SIZE64 Index)
		{
			if (Index != this->_CurrentIndex)
			{
				fIndexing.Set(Index, this->_CurrentIndex, this->_ActualPosition);
				// the on-disk table can start closer than either the cursor or
				// the in-memory index -- notably just after the file is opened,
				// when the latter holds nothing but element zero; it is read only
				// if a checkpoint lies between the cursor and Index (STRIDE is a
				// power of 2, so the divisions are compiled to bit shifts)
				C_Int64 pi; SIZE64 pp;
				if ((Index / CdVarLenIndex::STRIDE > this->_CurrentIndex / CdVarLenIndex::STRIDE) &&
					fPersistIndex.Lookup(Index, pi, pp))
				{
					if (pi > this->_CurrentIndex)
					{
						this->_CurrentIndex = pi;
						this->_ActualPosition = pp;
						fIndexing.Reposition(pi);
					}
				}
				BYTE_LE<CdAllocator> ss(this->fAllocator);
				ss.SetPosition(this->_ActualPosition);
				try {
					while (this->_CurrentIndex < Index) _SkipString();
				} catch (...) {
					_ResetCursor(); throw;
				}
			} else {
				// fIndexing may have been reset since the cursor was set
				fIndexing.Reposition(Index);
				// the last reading may have failed in the middle of a string
				this->fAllocator.SetPosition(this->_ActualPosition);
			}
		}
	};


	/// Template functions for allocator
	
	template<typename TYPE, typename MEM_TYPE>
		struct COREARRAY_DLL_DEFAULT ALLOC_FUNC<C_STRING<TYPE>, MEM_TYPE>
	{
		/// string type
		typedef typename TdTraits< C_STRING<TYPE> >::TType StrType;

		/// read an array from CdAllocator
		static MEM_TYPE *Read(CdIterator &I, MEM_TYPE *p, ssize_t n)
		{
			if (n <= 0) return p;
			CdCString<TYPE> *IT = static_cast< CdCString<TYPE>* >(I.Handler);
			IT->_Find_Position(I.Ptr / sizeof(TYPE));
			I.Ptr += n * sizeof(TYPE);
			try {
				for (; n > 0; n--)
					*p++ = VAL_CONVERT(MEM_TYPE, StrType, IT->_ReadString());
			} catch (...) {
				IT->_ResetCursor(); throw;
			}
			return p;
		}

		/// read an array from CdAllocator with selection
		static MEM_TYPE *ReadEx(CdIterator &I, MEM_TYPE *p, ssize_t n,
			const C_BOOL sel[])
		{
			if (n <= 0) return p;
			for (; n>0 && !*sel; n--, sel++) I.Ptr += sizeof(TYPE);
			if (n <= 0) return p;  // nothing is selected, I.Ptr may be the end
			CdCString<TYPE> *IT = static_cast< CdCString<TYPE>* >(I.Handler);
			IT->_Find_Position(I.Ptr / sizeof(TYPE));
			I.Ptr += n * sizeof(TYPE);
			try {
				for (; n > 0; n--)
				{
					if (*sel++)
						*p++ = VAL_CONVERT(MEM_TYPE, StrType, IT->_ReadString());
					else
						IT->_SkipString();
				}
			} catch (...) {
				IT->_ResetCursor(); throw;
			}
			return p;
		}

		/// write an array to CdAllocator
		static const MEM_TYPE *Write(CdIterator &I, const MEM_TYPE *p,
			ssize_t n)
		{
			if (n <= 0) return p;
			CdCString<TYPE> *IT = static_cast< CdCString<TYPE>* >(I.Handler);
			SIZE64 Idx = I.Ptr / sizeof(TYPE);
			if (Idx < IT->fTotalCount)
				IT->_Find_Position(Idx);
			else {
				// appending: _AppendString assigns _ActualPosition absolutely but
				// only increments _CurrentIndex, so the cursor has to start at the
				// end of the data or both it and fIndexing's count end up short
				IT->_ActualPosition = IT->_TotalSize;
				IT->_CurrentIndex   = IT->fTotalCount;
			}
			for (; n > 0; n--)
			{
				if (Idx < IT->fTotalCount)
					IT->_WriteString(VAL_CONVERT(StrType, MEM_TYPE, *p++));
				else
					IT->_AppendString(VAL_CONVERT(StrType, MEM_TYPE, *p++));
			}
			// shorter strings leave unused bytes at the end, which would be
			// taken as data when the node is loaded again
			if ((Idx < IT->fTotalCount) &&
				(IT->fAllocator.GetSize() > IT->_TotalSize))
			{
				IT->fAllocator.SetSize(IT->_TotalSize);
				// keep the position of the cursor
				IT->fAllocator.SetPosition(IT->_ActualPosition);
			}
			return p;
		}
	};


	/// Variable-length of UTF-8 string
	typedef CdCString<C_UTF8>     CdVStr8;
	/// Variable-length of UTF-16 string
	typedef CdCString<C_UTF16>    CdVStr16;
	/// Variable-length of UTF-32 string
	typedef CdCString<C_UTF32>    CdVStr32;



	// =======================================================================
	// Variable-length string allowing null character
	// =======================================================================

	/// Variable-length array
	/** \tparam TYPE  data type, e.g C_UTF8, C_UTF16 and C_UTF32
	**/
	template<typename TYPE> struct COREARRAY_DLL_DEFAULT VARIABLE_LEN
	{
		typedef TYPE TType;
		C_UInt8 LengthCoding;
	};

	template<> struct COREARRAY_DLL_DEFAULT TdTraits< VARIABLE_LEN<C_UTF8> >
	{
		typedef UTF8String TType;
		typedef C_UTF8 ElmType;
		typedef char RawType;
		static const int trVal = COREARRAY_TR_VARIABLE_LEN_STRING;
		static const unsigned BitOf = 8u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svStrUTF8;

		static const char *StreamName() { return "dStr8"; }
		static const char *TraitName() { return StreamName()+1; }
	};

	template<> struct COREARRAY_DLL_DEFAULT TdTraits< VARIABLE_LEN<C_UTF16> >
	{
		typedef UTF16String TType;
		typedef C_UTF16 ElmType;
		typedef C_UTF16 RawType;
		static const int trVal = COREARRAY_TR_VARIABLE_LEN_STRING;
		static const unsigned BitOf = 16u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svStrUTF16;

		static const char *StreamName() { return "dStr16"; }
		static const char *TraitName() { return StreamName()+1; }
	};

	template<> struct COREARRAY_DLL_DEFAULT TdTraits< VARIABLE_LEN<C_UTF32> >
	{
		typedef UTF32String TType;
		typedef C_UTF32 ElmType;
		typedef C_UTF32 RawType;
		static const int trVal = COREARRAY_TR_VARIABLE_LEN_STRING;
		static const unsigned BitOf = 32u;
		static const bool IsPrimitive = false;
		static const C_SVType SVType = svCustomStr;

		static const char *StreamName() { return "dStr32"; }
		static const char *TraitName() { return StreamName()+1; }
	};


	/// Variable-length string container
	/** \tparam T  should be VARIABLE_LEN<C_UTF8>,
	 *             VARIABLE_LEN<C_UTF16> or VARIABLE_LEN<C_UTF32>
	 *  \sa  CdStr8, CdStr16, CdStr32
	**/
	template<typename TYPE> class COREARRAY_DLL_DEFAULT CdString:
		public CdArray< VARIABLE_LEN<TYPE> >
	{
	public:
		template<typename ALLOC_TYPE, typename MEM_TYPE> friend struct ALLOC_FUNC;

		typedef typename TdTraits< VARIABLE_LEN<TYPE> >::TType TType;
		typedef TYPE ElmType;
		typedef typename TdTraits< VARIABLE_LEN<TYPE> >::RawType RawType;

		CdString(): CdArray< VARIABLE_LEN<TYPE> >()
		{
			this->_ActualPosition = 0;
			this->_CurrentIndex = 0;
			this->_TotalSize = 0;
			this->fIndexingID = 0;
		}

		/// get a list of CdBlockStream owned by this object, except fGDSStream
		virtual void GetOwnBlockStream(vector<const CdBlockStream*> &Out) const
		{
			CdArray< VARIABLE_LEN<TYPE> >::GetOwnBlockStream(Out);
			if (fPersistIndex.Stream()) Out.push_back(fPersistIndex.Stream());
		}

		/// get a list of CdStream owned by this object, except fGDSStream
		virtual void GetOwnBlockStream(vector<CdStream*> &Out)
		{
			CdArray< VARIABLE_LEN<TYPE> >::GetOwnBlockStream(Out);
			if (fPersistIndex.Stream()) Out.push_back(fPersistIndex.Stream());
		}

		virtual void GetIndexStream(vector<const CdBlockStream*> &Out) const
		{
			Out.clear();
			if (fPersistIndex.Stream()) Out.push_back(fPersistIndex.Stream());
		}

        virtual CdGDSObj *NewObject()
		{
			return (new CdString<TYPE>)->AssignPipe(*this);
		}

		virtual void SetDLen(int I, C_Int32 Value)
		{
			this->_CheckSetDLen(I, Value);
			CdAllocArray::TDimItem &pDim = this->fDimension[I];
			if (pDim.DimLen != Value)
				throw ErrArray("The current version does not support this function.");
		}

		/// append Count elements from an iterator
		/** If the source is a container of exactly the same type, the on-disk
		 *  encoding of the two is identical, so the elements can be appended as
		 *  a raw byte block instead of being decoded and re-encoded one string
		 *  at a time. Otherwise fall back to the element-wise implementation.
		**/
		virtual void AppendIter(CdIterator &I, C_Int64 Count)
		{
			this->_CheckAppend(Count);
			if ((Count > 0) && (typeid(*this) == typeid(*I.Handler)))
			{
				CdString<TYPE> *Src = static_cast< CdString<TYPE>* >(I.Handler);
				CdBufStream *DstBuf = this->fAllocator.BufStream();
				C_Int64 Idx = I.Ptr / sizeof(TYPE), IdxEnd = Idx + Count;
				if ((Src != this) && DstBuf && Src->fAllocator.BufStream() &&
					(Idx >= 0) && (IdxEnd <= Src->fTotalCount))
				{
					// the byte range [pS, pE) holding the source elements
					Src->_Find_Position(Idx);
					SIZE64 pS = Src->_ActualPosition, pE;
					if (IdxEnd < Src->fTotalCount)
					{
						Src->_Find_Position(IdxEnd);
						pE = Src->_ActualPosition;
					} else
						pE = Src->_Find_End();

					// Copy the block to the end of this container. A large block
					// is copied between the underlying streams, which move whole
					// compressed blocks over unchanged when both containers use
					// the same random-access compression. A small one is
					// compressed again, so that appending many small containers
					// does not leave as many small compressed blocks behind.
					// A source still being compressed cannot be read back, and
					// is left to CopyTo to report that.
					this->_SetLargeBuffer();
					DstBuf->SetPosition(this->_TotalSize);
					CdBufStream *SrcBuf = Src->fAllocator.BufStream();
					if ((Count >= 65536) && !(Src->PipeInfo() &&
						Src->PipeInfo()->WriteMode(*SrcBuf)))
					{
						SrcBuf->FlushWrite();
						DstBuf->CopyFrom(*SrcBuf->Stream(), pS, pE - pS);
					} else
						Src->fAllocator.CopyTo(*DstBuf, pS, pE - pS);

					// Carry the checkpoints over. Appended element
					// fTotalCount+k is source element Idx+k, and the two lie a
					// constant Delta apart in their streams, so each checkpoint
					// is just a source offset plus Delta. Asking the source for
					// those offsets reuses its own index: when the two
					// containers share the stride alignment every answer is an
					// O(1) lookup, and otherwise it degrades to one forward
					// walk of the copied range rather than a second parse.
					if (fPersistIndex.Stream())
					{
						const C_Int64 SD = CdVarLenIndex::STRIDE;
						SIZE64 Delta = this->_TotalSize - pS;
						C_Int64 base = this->fTotalCount;
						for (C_Int64 t = (base/SD + 1) * SD; t <= base + Count;
							t += SD)
						{
							C_Int64 si = Idx + (t - base);
							if (si < Src->fTotalCount)
							{
								Src->_Find_Position(si);
								fPersistIndex.Store(t,
									Src->_ActualPosition + Delta);
							} else {
								// one past the copied range: its offset is the
								// end of the block, not a locatable element
								fPersistIndex.Store(t, pE + Delta);
							}
						}
						this->fNeedUpdate = true;
					}

					// the copy and the checkpoint lookups leave the source stream
					// away from the end of the block; _Find_Position only
					// re-seeks when the index moves, so the source cursor has to
					// be left consistent with it here
					Src->_ActualPosition = pE;
					Src->_CurrentIndex = IdxEnd;
					Src->fAllocator.SetPosition(pE);

					this->_TotalSize += (pE - pS);
					this->_ActualPosition = this->_TotalSize;
					I.Ptr += Count * sizeof(TYPE);

					// update the total count and the first dimension
					CdAllocArray::TDimItem &R = this->fDimension.front();
					this->fTotalCount += Count;
					if (this->fTotalCount >= R.DimElmCnt*(R.DimLen+1))
					{
						R.DimLen = this->fTotalCount / R.DimElmCnt;
						this->_SetFlushEvent();
						this->fNeedUpdate = true;
					}
					this->_CurrentIndex = this->fTotalCount;
					fIndexing.Reset(this->fTotalCount);
					return;
				}
			}
			CdAllocArray::AppendIter(I, Count);
		}

	protected:
		/// indexing object
		CdStreamIndex fIndexing;

		/// the size in byte of an empty string: a length of zero
		static const ssize_t EMPTY_SIZE = 1;

		/// append n empty strings
		virtual void IterInit(CdIterator &I, SIZE64 n)
		{
			const C_Int64 Idx = I.Ptr / sizeof(TYPE);
			if ((Idx == this->fTotalCount) && (n > 0))
			{
				this->fAllocator.ZeroFill(this->_TotalSize, n * EMPTY_SIZE);
				fPersistIndex.StoreFixed(Idx, n, this->_TotalSize, EMPTY_SIZE);
				this->_TotalSize += n * EMPTY_SIZE;
				_SetCursorEnd(Idx + n);
				this->fNeedUpdate = true;
			}
		}

		/// remove the last n elements
		virtual void IterDone(CdIterator &I, SIZE64 n)
		{
			const C_Int64 Idx = I.Ptr / sizeof(TYPE);
			if ((Idx + n) == this->fTotalCount)
			{
				_Find_Position(Idx);
				this->_TotalSize = this->_ActualPosition;
				// the data past Idx is going away; the checkpoints beyond it
				// would otherwise still be counted by the stream size
				fPersistIndex.Truncate(Idx);
				_SetCursorEnd(Idx);
				this->fNeedUpdate = true;
			}
		}

		/// set the size of the data and the checkpoints to the end of the last string
		virtual SIZE64 TrimTail()
		{
			SIZE64 pos = -1;
			try {
				pos = _Find_End();
			} catch (...) { }
			if (pos != this->_TotalSize)
			{
				const SIZE64 p = pos;
				const bool usable = fPersistIndex.Usable();
				_ResetCursor();
				fPersistIndex.SetUsable(false);
				pos = _Find_End();
				if (pos == p) fPersistIndex.SetUsable(usable);
			}
			this->_TotalSize = pos;
			fPersistIndex.Truncate(this->fTotalCount);
			_SetCursorEnd(this->fTotalCount);
			return this->_TotalSize;
		}

		/// the array has Count elements now, and the cursor is at the end
		void _SetCursorEnd(C_Int64 Count)
		{
			this->_ActualPosition = this->_TotalSize;
			this->_CurrentIndex = Count;
			fIndexing.Reset(Count);
		}

		virtual SIZE64 AllocSize(C_Int64 Num)
		{
			if (Num >= this->fTotalCount)
			{
				return this->_TotalSize +
					(Num - this->fTotalCount) * EMPTY_SIZE;
			} else if (Num > 0)
			{
				_Find_Position(Num);
				return _ActualPosition;
			} else
				return 0;
		}

		virtual void Loading(CdReader &Reader, TdVersion Version)
		{
			CdAllocArray::Loading(Reader, Version);

			this->_ActualPosition = 0;
			this->_CurrentIndex = 0;
			this->_TotalSize = 0;
			this->_InitTail();
			fIndexing.Reset(this->fTotalCount);
			fIndexing.Initialize();

			fPersistIndex.Clear();

			if (this->fGDSStream)
			{
				if (this->fPipeInfo)
				{
					this->_TotalSize = this->fPipeInfo->StreamTotalIn();
				} else {
					if (this->fAllocator.BufStream())
						this->_TotalSize = this->fAllocator.BufStream()->GetSize();
				}
				// files written before the checkpoint table existed have no
				// such property, so it has to be optional here
				if (Reader.HaveProperty(CdVarLenIndex::VarName()))
				{
					Reader[CdVarLenIndex::VarName()] >> fIndexingID;
					fPersistIndex.Attach(
						this->fGDSStream->Collection()[fIndexingID]);
				}
			}
		}

		virtual void Saving(CdWriter &Writer)
		{
			CdAllocArray::Saving(Writer);
			if (this->fGDSStream)
			{
				if (!fPersistIndex.Stream())
				{
					fPersistIndex.Attach(
						this->fGDSStream->Collection().NewBlockStream());
				}
				fIndexingID = fPersistIndex.Stream()->ID();
				Writer[CdVarLenIndex::VarName()] << fIndexingID;
			}
		}

		SIZE64 _ActualPosition;
		C_Int64 _CurrentIndex;
		SIZE64 _TotalSize;

		/// on-disk checkpoint table, complete as soon as the data is written
		CdVarLenIndex fPersistIndex;
		/// block ID of the on-disk checkpoint table
		TdGDSBlockID fIndexingID;

		/// go back to the first string after a failed reading
		/** The strings read before the error may be damaged as well, so neither
		 *  the cursor nor the positions kept in fIndexing can be trusted. **/
		void _ResetCursor()
		{
			this->_ActualPosition = 0;
			this->_CurrentIndex = 0;
			fIndexing.Reset(this->fTotalCount);
		}

		/// compare the cursor with the on-disk checkpoint
		COREARRAY_INLINE void _CheckCursor()
		{
			if (!(this->_CurrentIndex % CdVarLenIndex::STRIDE))
			{
				if (!fPersistIndex.Match(this->_CurrentIndex, this->_ActualPosition))
					_CheckRest();
			}
		}

		/// the cursor is not at the checkpoint, so either of them is wrong
		/** The strings are fine if they agree with a later checkpoint, or the
		 *  rest of them ends at the end of the data, and then the checkpoints
		 *  are not used any more. **/
		void _CheckRest()
		{
			const C_Int64 idx = this->_CurrentIndex;
			const SIZE64 pos = this->_ActualPosition;
			bool ok = false;
			fPersistIndex.SetUsable(false);
			try {
				while (!ok && (this->_CurrentIndex < this->fTotalCount))
				{
					_SkipString();
					ok = !(this->_CurrentIndex % CdVarLenIndex::STRIDE) &&
						fPersistIndex.Confirm(this->_CurrentIndex,
							this->_ActualPosition);
				}
				if (!ok) ok = (this->_ActualPosition == this->_TotalSize);
			} catch (...) { ok = false; }
			if (!ok)
			{
				fPersistIndex.SetUsable(true);
				throw ErrArray("Damaged strings found before element %lld.",
					(long long)idx + 1);
			}
			this->_CurrentIndex = idx;
			this->_ActualPosition = pos;
			fIndexing.Reposition(idx);
			this->fAllocator.SetPosition(pos);
		}

		/// read the length of a string at the current position
		/** \param Size  the number of bytes used to store the length **/
		COREARRAY_INLINE C_Int64 _ReadLength(SIZE64 &Size)
		{
			C_UInt8 ch = this->fAllocator.R8b();
			C_Int64 n = ch & 0x7F;
			Size = 1;
			for (; ch & 0x80; Size++)
			{
				if (Size >= 8)
					throw ErrArray("Invalid length of a string in the data.");
				ch = this->fAllocator.R8b();
				n |= C_Int64(ch & 0x7F) << (7*Size);
			}
			return n;
		}

		COREARRAY_INLINE TType _ReadString()
		{
			// get the length of string
			SIZE64 len_byte;
			const C_Int64 n = _ReadLength(len_byte);

			// a long string is read part by part: a damaged length gives an
			// error at the end of the data, instead of using a lot of memory
			const C_Int64 PART = 1048576;
			TType s;
			for (C_Int64 i=0; i < n; )
			{
				const ssize_t m = (n - i <= PART) ? (n - i) : PART;
				s.resize(i + m);
				TYPE *p = (TYPE*)&s[i];
				this->fAllocator.ReadData(p, m * sizeof(TYPE));
				COREARRAY_ENDIAN_LE_TO_NT_ARRAY(p, m);
				i += m;
			}
			len_byte += n * sizeof(TYPE);

			this->_ActualPosition += len_byte;
			fIndexing.Forward(this->_ActualPosition);
			this->_CurrentIndex ++;
			_CheckCursor();
			return s;
		}

		COREARRAY_INLINE void _SkipString()
		{
			SIZE64 len_byte;
			const C_Int64 n = _ReadLength(len_byte);
			len_byte += n * sizeof(TYPE);

			this->_ActualPosition += len_byte;
			if (n > 0)
				this->fAllocator.SetPosition(this->_ActualPosition);
			fIndexing.Forward(this->_ActualPosition);
			this->_CurrentIndex ++;
			_CheckCursor();
		}

		COREARRAY_INLINE void _WriteString(const TType &val)
		{
			// calculate the total length in bytes for the new string
			ssize_t n = val.size(), len_byte = 0;
			size_t m = n;
			do {
				m >>= 7; len_byte ++;
			} while (m > 0);
			len_byte += n * sizeof(TYPE);

			// get the total length in bytes for the old string
			this->fAllocator.SetPosition(this->_ActualPosition);
			SIZE64 old_len;
			const C_Int64 old_n = _ReadLength(old_len);
			old_len += old_n * sizeof(TYPE);
			if (old_len > this->_TotalSize - this->_ActualPosition)
				throw ErrArray("Invalid length of a string in the data.");

			// move data if needed
			if (old_len != len_byte)
			{
				this->fAllocator.Move(this->_ActualPosition + old_len,
					this->_ActualPosition + len_byte,
					this->_TotalSize - this->_ActualPosition - old_len);
				this->_TotalSize += (len_byte - old_len);
				// everything after this element just moved by a constant
				fPersistIndex.Shift(this->_CurrentIndex, len_byte - old_len);
				this->fNeedUpdate = true;
			}

			// write the length
			this->fAllocator.SetPosition(this->_ActualPosition);
			m = n;
			do {
				C_UInt8 ch = (m & 0x7F); m >>= 7;
				if (m > 0) ch |= 0x80;
				this->fAllocator.W8b(ch);
			} while (m > 0);
			// write the string
			if (n > 0)
			{
				BYTE_LE<CdAllocator> ss(this->fAllocator);
				ss.W((const TYPE*)&val[0], n);
			}

			this->_ActualPosition += len_byte;
			this->_CurrentIndex ++;
			fIndexing.Reset(this->fTotalCount);
		}

		COREARRAY_INLINE void _AppendString(const TType &val)
		{
			// write the length
			size_t n = val.size(), len_byte = 0;
			this->fAllocator.SetPosition(this->_TotalSize);
			size_t m = n;
			do {
				C_UInt8 ch = (m & 0x7F); m >>= 7;
				if (m > 0) ch |= 0x80;
				this->fAllocator.W8b(ch);
				len_byte ++;
			} while (m > 0);
			// write the string
			if (n > 0)
			{
				BYTE_LE<CdAllocator> ss(this->fAllocator);
				ss.W((const TYPE*)&val[0], n);
				len_byte += n * sizeof(TYPE);
			}

			this->_TotalSize += len_byte;
			this->_ActualPosition = this->_TotalSize;
			this->_CurrentIndex ++;
			// the new element ends where the next one starts, so once the
			// count reaches a multiple of STRIDE this is that element's offset
			if (!(this->_CurrentIndex % CdVarLenIndex::STRIDE))
			{
				fPersistIndex.Store(this->_CurrentIndex, this->_TotalSize);
				this->fNeedUpdate = true;
			}
			fIndexing.Reset(this->_CurrentIndex);
		}

		/// the byte offset after the last string
		SIZE64 _Find_End()
		{
			if (!this->fHasTail) return this->_TotalSize;
			if (this->fTotalCount <= 0) return 0;
			if (this->_CurrentIndex != this->fTotalCount)
			{
				_Find_Position(this->fTotalCount - 1);
				try {
					_SkipString();
				} catch (...) {
					_ResetCursor(); throw;
				}
			}
			return this->_ActualPosition;
		}

		COREARRAY_INLINE void _Find_Position(SIZE64 Index)
		{
			if (Index != this->_CurrentIndex)
			{
				fIndexing.Set(Index, this->_CurrentIndex, this->_ActualPosition);
				// the on-disk table can start closer than either the cursor or
				// the in-memory index -- notably just after the file is opened,
				// when the latter holds nothing but element zero; it is read only
				// if a checkpoint lies between the cursor and Index (STRIDE is a
				// power of 2, so the divisions are compiled to bit shifts)
				C_Int64 pi; SIZE64 pp;
				if ((Index / CdVarLenIndex::STRIDE > this->_CurrentIndex / CdVarLenIndex::STRIDE) &&
					fPersistIndex.Lookup(Index, pi, pp))
				{
					if (pi > this->_CurrentIndex)
					{
						this->_CurrentIndex = pi;
						this->_ActualPosition = pp;
						fIndexing.Reposition(pi);
					}
				}
				this->fAllocator.SetPosition(this->_ActualPosition);
				try {
					while (this->_CurrentIndex < Index) _SkipString();
				} catch (...) {
					_ResetCursor(); throw;
				}
			} else {
				// fIndexing may have been reset since the cursor was set
				fIndexing.Reposition(Index);
				// the last reading may have failed in the middle of a string
				this->fAllocator.SetPosition(this->_ActualPosition);
			}
		}
	};


	/// Template functions for allocator
	
	template<typename TYPE, typename MEM_TYPE>
		struct COREARRAY_DLL_DEFAULT ALLOC_FUNC<VARIABLE_LEN<TYPE>, MEM_TYPE>
	{
		/// string type
		typedef typename TdTraits< VARIABLE_LEN<TYPE> >::TType StrType;

		/// read an array from CdAllocator
		static MEM_TYPE *Read(CdIterator &I, MEM_TYPE *p, ssize_t n)
		{
			if (n <= 0) return p;
			CdString<TYPE> *IT = static_cast< CdString<TYPE>* >(I.Handler);
			IT->_Find_Position(I.Ptr / sizeof(TYPE));
			I.Ptr += n * sizeof(TYPE);
			try {
				for (; n > 0; n--)
					*p++ = VAL_CONVERT(MEM_TYPE, StrType, IT->_ReadString());
			} catch (...) {
				IT->_ResetCursor(); throw;
			}
			return p;
		}

		/// read an array from CdAllocator with selection
		static MEM_TYPE *ReadEx(CdIterator &I, MEM_TYPE *p, ssize_t n,
			const C_BOOL sel[])
		{
			if (n <= 0) return p;
			for (; n>0 && !*sel; n--, sel++) I.Ptr += sizeof(TYPE);
			if (n <= 0) return p;  // nothing is selected, I.Ptr may be the end
			CdString<TYPE> *IT = static_cast< CdString<TYPE>* >(I.Handler);
			IT->_Find_Position(I.Ptr / sizeof(TYPE));
			I.Ptr += n * sizeof(TYPE);
			try {
				for (; n > 0; n--)
				{
					if (*sel++)
						*p++ = VAL_CONVERT(MEM_TYPE, StrType, IT->_ReadString());
					else
						IT->_SkipString();
				}
			} catch (...) {
				IT->_ResetCursor(); throw;
			}
			return p;
		}

		/// write an array to CdAllocator
		static const MEM_TYPE *Write(CdIterator &I, const MEM_TYPE *p,
			ssize_t n)
		{
			if (n <= 0) return p;
			CdString<TYPE> *IT = static_cast< CdString<TYPE>* >(I.Handler);
			SIZE64 Idx = I.Ptr / sizeof(TYPE);
			if (Idx < IT->fTotalCount)
				IT->_Find_Position(Idx);
			else {
				// appending: _AppendString assigns _ActualPosition absolutely but
				// only increments _CurrentIndex, so the cursor has to start at the
				// end of the data or both it and fIndexing's count end up short
				IT->_ActualPosition = IT->_TotalSize;
				IT->_CurrentIndex   = IT->fTotalCount;
			}

			for (; n > 0; n--)
			{
				if (Idx < IT->fTotalCount)
					IT->_WriteString(VAL_CONVERT(StrType, MEM_TYPE, *p++));
				else
					IT->_AppendString(VAL_CONVERT(StrType, MEM_TYPE, *p++));
			}
			// shorter strings leave unused bytes at the end, which would be
			// taken as data when the node is loaded again
			if ((Idx < IT->fTotalCount) &&
				(IT->fAllocator.GetSize() > IT->_TotalSize))
			{
				IT->fAllocator.SetSize(IT->_TotalSize);
				// keep the position of the cursor
				IT->fAllocator.SetPosition(IT->_ActualPosition);
			}
			return p;
		}
	};


	/// Variable-length of UTF-8 string
	typedef CdString<C_UTF8>     CdStr8;
	/// Variable-length of UTF-16 string
	typedef CdString<C_UTF16>    CdStr16;
	/// Variable-length of UTF-32 string
	typedef CdString<C_UTF32>    CdStr32;
}

#endif /* _HEADER_COREARRAY_STRING_GDS_ */
