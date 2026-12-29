// ===========================================================
//     _/_/_/   _/_/_/  _/_/_/_/    _/_/_/_/  _/_/_/   _/_/_/
//      _/    _/       _/             _/    _/    _/   _/   _/
//     _/    _/       _/_/_/_/       _/    _/    _/   _/_/_/
//    _/    _/       _/             _/    _/    _/   _/
// _/_/_/   _/_/_/  _/_/_/_/_/     _/     _/_/_/   _/_/
// ===========================================================
//
// dSparse.cpp: Sparse array in GDS format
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

#ifndef COREARRAY_COMPILER_OPTIMIZE_FLAG
#   define COREARRAY_COMPILER_OPTIMIZE_FLAG  3
#endif

#include "dSparse.h"


namespace CoreArray
{
	template<typename TClass> static CdObjRef *OnObjCreate()
	{
		return new TClass();
	}

	COREARRAY_DLL_LOCAL void RegisterClass_Sparse()
	{
		#define REG_CLASS(T, CLASS, CType, Desp)	\
			dObjManager().AddClass(TdTraits< T >::StreamName(), \
				OnObjCreate< CLASS >, CdObjClassMgr::CType, Desp)

		// with variable-length numbers of zeros
		REG_CLASS(TSpv<C_Int8>,    CdSpInt8,    ctArray, "sparse signed integer of 8 bits");
		REG_CLASS(TSpv<C_Int16>,   CdSpInt16,   ctArray, "sparse signed integer of 16 bits");
		REG_CLASS(TSpv<C_Int32>,   CdSpInt32,   ctArray, "sparse signed integer of 32 bits");
		REG_CLASS(TSpv<C_Int64>,   CdSpInt64,   ctArray, "sparse signed integer of 64 bits");
		REG_CLASS(TSpv<C_UInt8>,   CdSpUInt8,   ctArray, "sparse unsigned integer of 8 bits");
		REG_CLASS(TSpv<C_UInt16>,  CdSpUInt16,  ctArray, "sparse unsigned integer of 16 bits");
		REG_CLASS(TSpv<C_UInt32>,  CdSpUInt32,  ctArray, "sparse unsigned integer of 32 bits");
		REG_CLASS(TSpv<C_UInt64>,  CdSpUInt64,  ctArray, "sparse unsigned integer of 64 bits");
		REG_CLASS(TSpv<C_Float32>, CdSpReal32,  ctArray, "sparse real number (32 bits)");
		REG_CLASS(TSpv<C_Float64>, CdSpReal64,  ctArray, "sparse real number (64 bits)");
		REG_CLASS(TSpv<TReal8>,    CdSpReal8,   ctArray, "sparse packed real number (signed 8 bits)");
		REG_CLASS(TSpv<TReal8u>,   CdSpReal8u,  ctArray, "sparse packed real number (unsigned 8 bits)");
		REG_CLASS(TSpv<TReal16>,   CdSpReal16,  ctArray, "sparse packed real number (signed 16 bits)");
		REG_CLASS(TSpv<TReal16u>,  CdSpReal16u, ctArray, "sparse packed real number (unsigned 16 bits)");

		// with 16-bit numbers of zeros, created by gdsfmt before v1.50.4
		// integers
		REG_CLASS(TSpInt8,  CdSparseInt8,  ctArray, "sparse signed integer of 8 bits");
		REG_CLASS(TSpInt16, CdSparseInt16, ctArray, "sparse signed integer of 16 bits");
		REG_CLASS(TSpInt32, CdSparseInt32, ctArray, "sparse signed integer of 32 bits");
		REG_CLASS(TSpInt64, CdSparseInt64, ctArray, "sparse signed integer of 64 bits");
		REG_CLASS(TSpUInt8,  CdSparseUInt8,  ctArray, "sparse unsigned integer of 8 bits");
		REG_CLASS(TSpUInt16, CdSparseUInt16, ctArray, "sparse unsigned integer of 16 bits");
		REG_CLASS(TSpUInt32, CdSparseUInt32, ctArray, "sparse unsigned integer of 32 bits");
		REG_CLASS(TSpUInt64, CdSparseUInt64, ctArray, "sparse unsigned integer of 64 bits");

		// real numbers
		REG_CLASS(TSpReal32, CdSparseReal32, ctArray, "sparse real number (32 bits)");
		REG_CLASS(TSpReal64, CdSparseReal64, ctArray, "sparse real number (64 bits)");

		#undef REG_CLASS
	}


	/// get whether it is a sparse array or not
	bool IsSparseArray(CdGDSObj *Obj)
	{
		if (dynamic_cast<CdContainer*>(Obj))
		{
			CdContainer *p = static_cast<CdContainer*>(Obj);
			int tr = p->TraitFlag();
			return (tr == COREARRAY_TR_SPARSE_INTEGER) ||
				(tr == COREARRAY_TR_SPARSE_REAL);
		} else
			return false;
	}
}


// ===========================================================

using namespace CoreArray;

static const char *VAR_INDEX = "INDEX";

CdSpSelection::CdSpSelection(const C_BOOL *sel, int n)
{
	fStart = 0; fLength = (n > 0) ? n : 0;
	if (sel)
	{
		// leave out both ends which are not selected
		while (fLength > 0 && !sel[fLength-1]) fLength --;
		while (fLength > 0 && !sel[fStart]) { fStart ++; fLength --; }
		sel += fStart;
		int i = 0;
		while (i < fLength && sel[i]) i ++;
		if (i < fLength)
		{
			fCount = 0;
			fBlock.resize((size_t(fLength) + 63) / 64);
			for (size_t k=0; k < fBlock.size(); k++)
			{
				TBlock &B = fBlock[k];
				B.Bits = 0; B.Count = fCount;
				const int st = int(k * 64);
				const int m = (fLength - st < 64) ? (fLength - st) : 64;
				for (int j=0; j < m; j++)
				{
					if (sel[st + j])
						{ B.Bits |= C_UInt64(1) << j; fCount ++; }
				}
			}
			return;
		}
	}
	fCount = fLength;
}


CdSpExStruct::CdSpExStruct(int sz): SpElmSize(sz)
{
	fIndexingID = 0;
	fIndexingStream = NULL;
	fTotalStreamSize = fCurStreamPosition = 0;
	fCurIndex = fNumRecord = fNumIndex = fNumZero = 0;
}

void CdSpExStruct::SpLoad(CdReader &Reader, CdBlockStream *GDSStream,
	CdPipeMgrItem *PipeInfo, CdAllocator &Allocator)
{
	if (GDSStream)
	{
		// get the indexing stream
		Reader[VAR_INDEX] >> fIndexingID;
		fIndexingStream = GDSStream->Collection()[fIndexingID];
		fNumIndex = fIndexingStream->GetSize() / (sizeof(SIZE64) + GDS_POS_SIZE);
		// go on from the last checkpoint, or none is placed if a few records
		// are appended each time the file is opened
		fNumRecord = -1;
		fArrayIndex.clear();
		// get the total size
		fTotalStreamSize = 0;
		if (PipeInfo)
		{
			fTotalStreamSize = PipeInfo->StreamTotalIn();
		} else {
			if (Allocator.BufStream())
				fTotalStreamSize = Allocator.BufStream()->GetSize();
		}
		// initialize
		fCurIndex = fCurStreamPosition = 0;
		fNumZero = 0;
	}
}

void CdSpExStruct::SpSave(CdWriter &Writer, CdBlockStream *GDSStream)
{
	if (GDSStream)
	{
		if (!fIndexingStream)
			fIndexingStream = GDSStream->Collection().NewBlockStream();
		TdGDSBlockID Entry = fIndexingStream->ID();
		Writer[VAR_INDEX] << Entry;
	}
}

void CdSpExStruct::Sp16WriteZero(CdAllocator &Allocator)
{
	if (fNumZero > 0)
	{
		const int up_bound = 0xFFFF - 1;
		Allocator.SetPosition(fTotalStreamSize);
		BYTE_LE<CdAllocator> SS(Allocator);
		if (fNumZero <= up_bound*3)
		{
			for (int m=fNumZero; m > 0; )
			{
				C_UInt16 n = (m <= up_bound) ? m : up_bound;
				SS << n;
				fTotalStreamSize += sizeof(n);
				m -= n;
			}
		} else {
			SS << C_UInt16(0xFFFF) << TdGDSPos(fNumZero);
			fTotalStreamSize += sizeof(C_UInt16) + GDS_POS_SIZE;
		}
		fNumZero = 0;
	}
}

void CdSpExStruct::Sp16SetPos(C_Int64 idx, CdAllocator &Allocator,
	C_Int64 TotalCount)
{
	if (fCurIndex == idx)
	{
		Allocator.SetPosition(fCurStreamPosition);
		return;
	} else if (idx == 0)
	{
		fCurIndex = fCurStreamPosition = 0;
		Allocator.SetPosition(fCurStreamPosition);
		return;
	} else {
		BYTE_LE<CdAllocator> SS(Allocator);
		int sz;
		if (idx == TotalCount)
		{
			fCurIndex = TotalCount;
			fCurStreamPosition = fTotalStreamSize;
			Allocator.SetPosition(fCurStreamPosition);
			return;
		} else if ((idx > TotalCount) || (idx < 0))
		{
			throw ErrArray("CdSpArray::SetStreamPos: Invalid Index.");
		} else if (idx > fCurIndex)
		{
			Allocator.SetPosition(fCurStreamPosition);
			C_Int64 NZero = _INTERNAL::read_nzero(SS, sz);
			if (idx < fCurIndex + NZero)
			{
				Allocator.SetPosition(fCurStreamPosition);
				return;
			}
		} else {
			fCurIndex = 0;
			fCurStreamPosition = 0;
		}

		SpFindIndex(idx);

		// move forward to the correct position (fCurIndex <= idx)
		SS.SetPosition(fCurStreamPosition);
		while (fCurIndex < idx)
		{
			C_Int64 NZero = _INTERNAL::read_nzero(SS, sz);
			if (NZero == 0)
			{
				fCurStreamPosition += sz + SpElmSize;
				SS.SetPosition(fCurStreamPosition);
				fCurIndex ++;
			} else if (fCurIndex + NZero <= idx)
			{
				fCurStreamPosition += sz;
				fCurIndex += NZero;
			} else {
				SS.SetPosition(fCurStreamPosition);
				break;
			}
		}
	}
}

void CdSpExStruct::SpvWriteZero(CdAllocator &Allocator)
{
	if (fNumZero > 0)
	{
		// there is no value to follow, so the last zero takes its place
		static const C_UInt8 ZERO[sizeof(C_UInt64)] = { 0 };
		Allocator.SetPosition(fTotalStreamSize);
		while (fNumZero > 0)
		{
			C_Int64 n = fNumZero - 1;
			if (n > _INTERNAL::SPV_MAX_ZERO) n = _INTERNAL::SPV_MAX_ZERO;
			C_UInt8 Buf[_INTERNAL::SPV_MAX_SIZE];
			const int sz = _INTERNAL::SPV_StoreZero(Buf, n);
			Allocator.WriteData(Buf, sz);
			Allocator.WriteData(ZERO, SpElmSize);
			fTotalStreamSize += sz + SpElmSize;
			fNumZero -= n + 1;
			// counted here, but a checkpoint waits for the next non-zero value
			if (fNumRecord >= 0) fNumRecord ++;
		}
	}
}

void CdSpExStruct::SpvSetPos(C_Int64 idx, CdAllocator &Allocator,
	C_Int64 TotalCount)
{
	if ((idx < 0) || (idx > TotalCount))
		throw ErrArray("CdSpvArray::SetStreamPos: Invalid Index.");
	if (idx == TotalCount)
	{
		fCurIndex = TotalCount;
		fCurStreamPosition = fTotalStreamSize;
	} else if (idx != fCurIndex)
	{
		BYTE_LE<CdAllocator> SS(Allocator);
		int sz;
		if (idx > fCurIndex)
		{
			// it is likely to be in the same record
			SS.SetPosition(fCurStreamPosition);
			if (idx <= fCurIndex + _INTERNAL::SPV_ReadZero(SS, sz))
			{
				SS.SetPosition(fCurStreamPosition);
				return;
			}
		} else
			fCurIndex = fCurStreamPosition = 0;
		SpFindIndex(idx);
		// move forward to the record holding the element (fCurIndex <= idx)
		while (fCurIndex < idx)
		{
			SS.SetPosition(fCurStreamPosition);
			const C_Int64 n = _INTERNAL::SPV_ReadZero(SS, sz);
			if (idx <= fCurIndex + n) break;
			fCurIndex += n + 1;
			fCurStreamPosition += sz + SpElmSize;
		}
	}
	Allocator.SetPosition(fCurStreamPosition);
}

void CdSpExStruct::SpFindIndex(C_Int64 idx)
{
	// binary search
	if (fIndexingStream && fNumIndex > 0)
	{
		LoadArrayIndex();
		C_Int64 st=0, ed=fNumIndex, CI=0, CI_i=0;
		while (st < ed)
		{
			C_Int64 mid = (st + ed) / 2;
			C_Int64 I = fArrayIndex[mid];
			if (I <= idx)
			{
				CI = I; CI_i = mid;
				if (I == idx) break; else st = mid + 1;
			} else
				ed = mid;
		}
		if (CI > fCurIndex)
		{
			const int SIZE = sizeof(SIZE64) + GDS_POS_SIZE;
			fIndexingStream->SetPosition(CI_i * SIZE + sizeof(C_Int64));
			TdGDSPos s;
			BYTE_LE<CdStream>(fIndexingStream) >> s;
			// both or none, since the reading may fail
			fCurIndex = CI;
			fCurStreamPosition = s;
		}
	}
}

void CdSpExStruct::SpStoreIndex(C_Int64 Index, SIZE64 Pos)
{
	if (!fIndexingStream) return;
	// checkpoints are appended in increasing order of index, so the size of
	// the table is where the next one goes
	fIndexingStream->SetPosition(fIndexingStream->GetSize());
	BYTE_LE<CdStream>(fIndexingStream) << Index << TdGDSPos(Pos);
	// an already loaded cache is kept in step; an empty one is loaded in full
	// when it is next needed
	if (!fArrayIndex.empty()) fArrayIndex.push_back(Index);
	fNumIndex ++;
}

void CdSpExStruct::SpTruncate(C_Int64 Num, CdAllocator &Allocator,
	C_Int64 TotalCount)
{
	if (TotalCount - Num <= fNumZero)
	{
		// only the zeros in memory go
		fNumZero -= TotalCount - Num;
		return;
	}
	SpWriteZero(Allocator);
	// cut at the record holding element Num; if Num is inside a run of zeros,
	// the zeros before it go back into memory
	SpSetPos(Num, Allocator, TotalCount);
	fTotalStreamSize = fCurStreamPosition;
	fNumZero = Num - fCurIndex;
	// the checkpoints must never point beyond the data
	if (fIndexingStream && (fNumIndex > 0))
	{
		LoadArrayIndex();
		C_Int64 n = fNumIndex;
		while ((n > 0) && (fArrayIndex[n-1] > fCurIndex)) n --;
		SpResizeIndex(n);
	}
	// the last checkpoint may be another one
	fNumRecord = -1;
}

void CdSpExStruct::SpTrimTail(CdAllocator &Allocator, C_Int64 TotalCount)
{
	// element TotalCount is the first one to be removed, if any
	const C_Int64 Total = TotalCount + 1;
	SIZE64 pos = -1;
	try {
		SpSetPos(TotalCount, Allocator, Total);
		pos = fCurStreamPosition;
	} catch (...) { }
	if ((fCurIndex != TotalCount) || (pos != fTotalStreamSize))
	{
		// find it again without the checkpoints, since they might be damaged
		const C_Int64 n = fNumIndex;
		fCurIndex = fCurStreamPosition = 0;
		fNumIndex = 0;
		try {
			SpSetPos(TotalCount, Allocator, Total);
		} catch (...) {
			fNumIndex = n; throw;
		}
		fNumIndex = n;
		if (fCurStreamPosition != pos) SpResizeIndex(0);
	}
	SpTruncate(TotalCount, Allocator, Total);
}

void CdSpExStruct::SpResizeIndex(C_Int64 Num)
{
	if (fIndexingStream && (Num < fNumIndex))
	{
		fIndexingStream->SetSize(Num * (sizeof(SIZE64) + GDS_POS_SIZE));
		if (!fArrayIndex.empty()) fArrayIndex.resize(Num);
		fNumIndex = Num;
	}
}

C_Int64 CdSpExStruct::SpMaxNumRecord(SIZE64 Pos, int MinSize)
{
	TdGDSPos p = 0;
	if (fIndexingStream && (fNumIndex > 0))
	{
		const int SIZE = sizeof(SIZE64) + GDS_POS_SIZE;
		fIndexingStream->SetPosition((fNumIndex - 1)*SIZE + sizeof(C_Int64));
		BYTE_LE<CdStream>(fIndexingStream) >> p;
	}
	const SIZE64 n = Pos - SIZE64(p);
	return (n > 0) ? n / MinSize : 0;
}

void CdSpExStruct::LoadArrayIndex()
{
	if (fArrayIndex.empty())
	{
		// not a part of the index if the reading fails
		vector<C_Int64> idx(fNumIndex);
		const int SIZE = sizeof(SIZE64) + GDS_POS_SIZE;
		BYTE_LE<CdStream> IS(fIndexingStream);
		C_Int64 last = 0;
		for (C_Int64 i=0; i < fNumIndex; i++)
		{
			IS.SetPosition(i * SIZE);
			IS >> idx[i];
			// checkpoints are in increasing order; if not, the table is damaged
			// from here on, and 'max' makes the remaining ones never be used
			if (idx[i] <= last) idx[i] = numeric_limits<C_Int64>::max();
			last = idx[i];
		}
		fArrayIndex.swap(idx);
	}
}
