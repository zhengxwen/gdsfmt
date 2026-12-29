// ===========================================================
//     _/_/_/   _/_/_/  _/_/_/_/    _/_/_/_/  _/_/_/   _/_/_/
//      _/    _/       _/             _/    _/    _/   _/   _/
//     _/    _/       _/_/_/_/       _/    _/    _/   _/_/_/
//    _/    _/       _/             _/    _/    _/   _/
// _/_/_/   _/_/_/  _/_/_/_/_/     _/     _/_/_/   _/_/
// ===========================================================
//
// dBitMat.cpp: Bit matrix with sparse or dense rows in GDS format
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

#ifndef COREARRAY_COMPILER_OPTIMIZE_FLAG
#   define COREARRAY_COMPILER_OPTIMIZE_FLAG  3
#endif

#include "dBitMat.h"
#include <limits>


namespace CoreArray
{
	template<typename TClass> static CdObjRef *OnObjCreate()
	{
		return new TClass();
	}

	COREARRAY_DLL_LOCAL void RegisterClass_BitMat()
	{
		dObjManager().AddClass(TdTraits<TSpBit1>::StreamName(),
			OnObjCreate<CdSpBit1>, CdObjClassMgr::ctArray,
			"bit matrix with sparse or dense rows");
	}
}


// ===========================================================

using namespace std;
using namespace CoreArray;
using namespace CoreArray::_INTERNAL;

static const char *VAR_MASK = "MASK";

/// the bytes of the data stream between two checkpoints, the same as the default
/// size of a compressed block
static const SIZE64 CK_DIST = 256*1024;
/// the bytes of a checkpoint: the row, and the byte offset
static const int CK_SIZE = sizeof(C_Int64) + GDS_POS_SIZE;
/// the space in fEnc for the header of a row
static const size_t ENC_START = 8;

static const char *ERR_ROW_LEN =
	"There are too many elements in a row of a sparse bit matrix.";
static const char *ERR_ROW_CHANGE =
	"Only the dimension along which data are appended can be resized in a sparse bit matrix.";
static const char *ERR_ROW_IDX =
	"The indices should be in increasing order and less than the number of elements in a row.";

const int CdSpBit1::MAX_NUM_MASK;


/// round up to a multiple of 8, since 8 bytes are loaded at a time
static inline size_t Pad8(size_t n) { return (n + 7) & ~size_t(7); }

/// the number of ones in (bits XOR mask), 'mask' could be NULL
static size_t CountBit(const C_UInt8 *bits, const C_UInt8 *mask, size_t n_byte)
{
	size_t n = 0;
	if (mask)
	{
		for (size_t i=0; i < n_byte; i+=8)
			n += BM_NumBit(BM_Load64(bits + i) ^ BM_Load64(mask + i));
	} else {
		for (size_t i=0; i < n_byte; i+=8)
			n += BM_NumBit(BM_Load64(bits + i));
	}
	return n;
}

/// clear the bits from the bit n in the last byte
static inline void ClearTail(C_UInt8 *bits, C_Int64 n)
{
	if (n & 7) bits[n >> 3] &= (1 << (n & 7)) - 1;
}

/// append a variable-length integer
static inline void PushVarInt(vector<C_UInt8> &buf, C_UInt32 v)
{
	for (; v >= 0x80; v >>= 7) buf.push_back((C_UInt8)v | 0x80);
	buf.push_back((C_UInt8)v);
}

/// call f(i) for each of the ones in [st, ed)
template<typename FUNC>
	static inline void ForEachBit(const C_UInt8 *bits, C_Int64 st, C_Int64 ed,
		FUNC f)
{
	for (C_Int64 i = st & ~C_Int64(63); i < ed; i+=64)
	{
		C_UInt64 v = BM_Load64(bits + (i >> 3));
		if (i < st) v &= ~C_UInt64(0) << (st - i);
		if (ed - i < 64) v &= (C_UInt64(1) << (ed - i)) - 1;
		for (; v; v &= v - 1) f(i + BM_LowBit(v));
	}
}



CdSpBit1::CdSpBit1(): TBase()
{
	fNumRow = 0;
	fBufCnt = 0;
	fMaskStream = NULL;
	fCurMask = 0;
	fShift = HeaderShift(0);
	fLastCk = -1;
	fEncStream = NULL; fEncoder = NULL;
	fBlockIdx = 0; fBlockPos = 0;
	fRowLen = 0; SetRowLen(1);
	ResetCursor();
}

CdGDSObj *CdSpBit1::NewObject()
{
	return (new CdSpBit1)->AssignPipe(*this);
}

void CdSpBit1::ThrowCorrupt()
{
	throw ErrArray("Invalid data stream of a sparse bit matrix.");
}

void CdSpBit1::SetRowLen(C_Int64 L)
{
	if (L != fRowLen)
	{
		fRowLen = L;
		fRowByte = (L + 7) >> 3;
		fBuf.assign(Pad8(fRowByte), 0);
		fBufCnt = 0;
		if (!fMask.empty())
		{
			fMask.clear(); fCurMask = 0;
			fShift = HeaderShift(0);
			SaveMask();
		}
	}
}

void CdSpBit1::ResetCursor()
{
	fNextRow = 0; fNextPos = 0;
	fCurRow = -1;
	fPtr = fEnd = fBits = NULL;
	fMaskIdx = 0;
	fDense = fFlip = fIdxLoaded = false;
}

void CdSpBit1::ResetDim(const C_Int32 DimLen[], int DCnt)
{
	// the number of elements in a row
	const C_Int64 MaxLen = TdTraits<C_Int32>::Max();
	C_Int64 L = 1;
	bool valid = (DCnt >= 1) && (DCnt <= (int)MAX_ARRAY_DIM);
	if (valid)
	{
		for (int i=1; i < DCnt; i++)
			if (DimLen[i] <= 0) L = 0;
		for (int i=1; (i < DCnt) && (L > 0); i++)
		{
			L *= DimLen[i];
			if (L > MaxLen) throw ErrArray(ERR_ROW_LEN);
		}
		// no element
		const bool empty = (L <= 0) || (DimLen[0] == 0);
		if (L <= 0) L = 1;
		if (fTotalCount > 0)
		{
			if (!empty && (L != fRowLen)) throw ErrArray(ERR_ROW_CHANGE);
		}
	}
	const C_Int64 OldLen = fRowLen;
	const bool no_data = (fTotalCount <= 0);
	if (valid && no_data) SetRowLen(L);
	try {
		TBase::ResetDim(DimLen, DCnt);
	} catch (...) {
		if (no_data && (fTotalCount <= 0)) SetRowLen(OldLen);
		throw;
	}
	if (fTotalCount <= 0) SetRowLen(L);
}

void CdSpBit1::GetOwnBlockStream(vector<const CdBlockStream*> &Out) const
{
	TBase::GetOwnBlockStream(Out);
	if (fMaskStream) Out.push_back(fMaskStream);
}

void CdSpBit1::GetOwnBlockStream(vector<CdStream*> &Out)
{
	TBase::GetOwnBlockStream(Out);
	if (fMaskStream) Out.push_back(fMaskStream);
}

void CdSpBit1::GetIndexStream(vector<const CdBlockStream*> &Out) const
{
	TBase::GetIndexStream(Out);
	if (fMaskStream) Out.push_back(fMaskStream);
}

void CdSpBit1::Loading(CdReader &Reader, TdVersion Version)
{
	TBase::Loading(Reader, Version);
	if (fDimension.empty()) ThrowCorrupt();
	const C_Int64 L = fDimension.front().DimElmCnt;
	if (L > TdTraits<C_Int32>::Max()) throw ErrArray(ERR_ROW_LEN);
	fMask.clear(); fMaskStream = NULL;
	fShift = HeaderShift(0);
	SetRowLen((L > 0) ? L : 1);
	fNumRow = fTotalCount / fRowLen;
	fBufCnt = 0;
	fCurMask = 0;
	fCkRow.clear(); fCkPos.clear(); fCkRecent.clear();
	fLastCk = -1;
	ResetCursor();
	if (fGDSStream && Reader.HaveProperty(VAR_MASK))
	{
		TdGDSBlockID ID;
		Reader[VAR_MASK] >> ID;
		fMaskStream = fGDSStream->Collection()[ID];
		LoadMask();
	}
}

void CdSpBit1::Saving(CdWriter &Writer)
{
	TBase::Saving(Writer);
	if (fGDSStream)
	{
		if (!fMaskStream)
		{
			fMaskStream = fGDSStream->Collection().NewBlockStream();
			SaveMask();
		}
		TdGDSBlockID ID = fMaskStream->ID();
		Writer[VAR_MASK] << ID;
	}
}

void CdSpBit1::CheckWritable()
{
	if (fPipeInfo && fAllocator.BufStream() &&
			!fPipeInfo->WriteMode(*fAllocator.BufStream()))
		throw ErrAllocWrite();
	// they are different after a failed writing, and more data would be at the
	// wrong rows
	if (fTotalCount != fNumRow * fRowLen + fBufCnt)
	{
		throw ErrArray(
			"The sparse bit matrix is incomplete after a failed write.");
	}
}

void CdSpBit1::AddCount(C_Int64 n)
{
	TDimItem &R = fDimension.front();
	fTotalCount += n;
	if (fTotalCount >= R.DimElmCnt*(R.DimLen+1))
	{
		R.DimLen = fTotalCount / R.DimElmCnt;
		_SetFlushEvent();
		fNeedUpdate = true;
	}
}


// ---- writing ----

bool CdSpBit1::EncodeSparse(const C_UInt8 *bits, const C_UInt8 *mask,
	bool flip, size_t MaxByte)
{
	const size_t limit = fEnc.size() + MaxByte;
	C_Int64 next = 0;
	for (C_Int64 i=0; i < fRowLen; i+=64)
	{
		C_UInt64 v = BM_Load64(bits + (i >> 3));
		if (mask) v ^= BM_Load64(mask + (i >> 3));
		if (flip) v = ~v;
		if (fRowLen - i < 64) v &= (C_UInt64(1) << (fRowLen - i)) - 1;
		if (!v) continue;
		for (; v; v &= v - 1)
		{
			const C_Int64 x = i + BM_LowBit(v);
			PushVarInt(fEnc, (C_UInt32)(x - next));
			next = x + 1;
		}
		if (fEnc.size() >= limit) return false;
	}
	return true;
}

void CdSpBit1::EncodeDense(const C_UInt8 *bits, const C_UInt8 *mask)
{
	const size_t n = fEnc.size();
	fEnc.insert(fEnc.end(), bits, bits + fRowByte);
	if (mask)
	{
		C_UInt8 *p = &fEnc[n];
		for (size_t i=0; i < fRowByte; i++) p[i] ^= mask[i];
	}
}

int CdSpBit1::Encode(const C_UInt8 *bits, int k, size_t MaxByte)
{
	const C_UInt8 *mask = (k > 0) ? &fMask[k-1][0] : NULL;
	const size_t n1 = CountBit(bits, mask, fRowByte);
	const size_t n0 = fRowLen - n1;
	// an index needs at least a byte
	if (min(min(n1, n0), fRowByte) >= MaxByte) return -1;
	fEnc.resize(ENC_START);
	int type = 2;
	if (n1 == 0)
		type = 0;
	else if (n0 == 0)
		type = 1;
	else if (n1 < fRowByte)
		{ if (EncodeSparse(bits, mask, false, fRowByte)) type = 0; }
	else if (n0 < fRowByte)
		{ if (EncodeSparse(bits, mask, true, fRowByte)) type = 1; }
	if (type == 2)
	{
		fEnc.resize(ENC_START);
		EncodeDense(bits, mask);
	}
	return (fEnc.size() - ENC_START < MaxByte) ? type : -1;
}

void CdSpBit1::WriteBits(const C_UInt8 *bits)
{
	const size_t MaxByte = numeric_limits<size_t>::max();
	int k = fCurMask;
	int type = Encode(bits, k, MaxByte);
	if (!fMask.empty())
	{
		// use another mask if it saves more than 8 bytes (fewer for a short
		// row), to avoid switching between masks frequently
		const size_t gap = min(C_Int64(8), fRowLen / 128);
		size_t num = fEnc.size() - ENC_START;
		if (num > gap)
		{
			num -= gap;
			size_t minor = NumMinor(bits, k);
			fEncBest.swap(fEnc);
			const int cur = k;
			for (int i=0; i <= (int)fMask.size(); i++)
			{
				if (i == cur) continue;
				size_t limit = num;
				if (type == 2)
				{
					// all dense rows have the same number of bytes, but fewer
					// different bits need fewer bytes after the compression
					const size_t n = NumMinor(bits, i);
					if (n >= minor) continue;
					minor = n; limit = MaxByte;
				}
				const int t = Encode(bits, i, limit);
				if (t >= 0)
				{
					num = fEnc.size() - ENC_START;
					type = t; k = i;
					fEncBest.swap(fEnc);
				}
			}
			fEncBest.swap(fEnc);
			fCurMask = k;
		}
	}
	WriteEnc(type, k);
}

size_t CdSpBit1::NumMinor(const C_UInt8 *bits, int k) const
{
	const size_t n = CountBit(bits, (k > 0) ? &fMask[k-1][0] : NULL, fRowByte);
	return min(n, size_t(fRowLen) - n);
}

void CdSpBit1::WriteEnc(int type, int mask)
{
	const size_t n = fEnc.size() - ENC_START;
	// the header is in front of the bytes
	C_UInt8 h[ENC_START];
	int m = 0;
	C_UInt64 v = (C_UInt64(n) << fShift) | (mask*4 + type);
	for (; v >= 0x80; v >>= 7) h[m++] = (C_UInt8)v | 0x80;
	h[m++] = (C_UInt8)v;
	memcpy(&fEnc[ENC_START - m], h, m);
	// the last checkpoint
	if (fLastCk < 0)
	{
		CkLoad();
		fLastCk = 0;
		for (size_t i=fCkRow.size(); i > 0; i--)
		{
			if (fCkRow[i-1] != numeric_limits<C_Int64>::max())
				{ fLastCk = fCkPos[i-1]; break; }
		}
	}
	const SIZE64 pos = fTotalStreamSize;
	fAllocator.SetPosition(pos);
	fAllocator.WriteData(&fEnc[ENC_START - m], m + n);
	// a checkpoint goes in once the bytes it points at are there
	CdRecodeStream *E = CkEncoder();
	if (E)
	{
		fCkRecent.push_back(pair<C_Int64, SIZE64>(fNumRow, pos));
		if (fCkRecent.size() >= 256) CkResolve(E, false);
	} else if (pos - fLastCk >= CK_DIST)
		CkStore(fNumRow, pos);
	fTotalStreamSize += m + n;
	fNumRow ++;
}

void CdSpBit1::CloseWriter()
{
	CdRecodeStream *E = CkEncoder();
	if (E)
	{
		fAllocator.BufStream()->FlushWrite();
		CkResolve(E, true);
	}
	TBase::CloseWriter();
}

void CdSpBit1::FlushRow()
{
	WriteBits(&fBuf[0]);
	fBufCnt = 0;
}

void CdSpBit1::AppendRow(const C_Int32 Idx[], C_Int32 Num, bool Flip)
{
	if ((Num < 0) || (Num > fRowLen)) throw ErrArray(ERR_ROW_IDX);
	if (fBufCnt > 0)
		throw ErrArray("The last row of the sparse bit matrix is incomplete.");
	_CheckAppend(fRowLen);
	CheckWritable();
	_SetLargeBuffer();

	if ((Num == 0) || (fMask.empty() && ((size_t)Num < fRowByte)))
	{
		fEnc.resize(ENC_START);
		C_Int64 next = 0;
		for (C_Int32 i=0; i < Num; i++)
		{
			const C_Int64 x = Idx[i];
			if ((x < next) || (x >= fRowLen)) throw ErrArray(ERR_ROW_IDX);
			PushVarInt(fEnc, (C_UInt32)(x - next));
			next = x + 1;
		}
		if ((Num == 0) || (fEnc.size() - ENC_START < fRowByte))
		{
			if (Num == 0) fCurMask = 0;
			WriteEnc(Flip ? 1 : 0, 0);
			AddCount(fRowLen);
			return;
		}
	}

	// packed bits
	fill(fBuf.begin(), fBuf.end(), Flip ? 0xFF : 0);
	if (Flip)
	{
		ClearTail(&fBuf[0], fRowLen);
		fill(fBuf.begin() + fRowByte, fBuf.end(), 0);
	}
	C_Int64 next = 0;
	for (C_Int32 i=0; i < Num; i++)
	{
		const C_Int64 x = Idx[i];
		if ((x < next) || (x >= fRowLen)) throw ErrArray(ERR_ROW_IDX);
		fBuf[x >> 3] ^= 1 << (x & 7);
		next = x + 1;
	}
	WriteBits(&fBuf[0]);
	AddCount(fRowLen);
}

void CdSpBit1::AppendZero(C_Int64 n)
{
	if (fBufCnt > 0)
	{
		const C_Int64 m = min(n, fRowLen - fBufCnt);
		const C_Int64 st = (fBufCnt + 7) >> 3, ed = (fBufCnt + m + 7) >> 3;
		if (st < ed) memset(&fBuf[st], 0, ed - st);
		fBufCnt += m; n -= m;
		if (fBufCnt >= fRowLen) FlushRow();
	}
	for (; n >= fRowLen; n -= fRowLen)
	{
		fEnc.resize(ENC_START);
		WriteEnc(0, 0);
	}
	if (n > 0)
	{
		memset(&fBuf[0], 0, (n + 7) >> 3);
		fBufCnt = n;
	}
}

void CdSpBit1::IterInit(CdIterator &I, SIZE64 n)
{
	if ((I.Ptr == fTotalCount) && (n > 0))
	{
		CheckWritable();
		AppendZero(n);
		fNeedUpdate = true;
	}
}

void CdSpBit1::IterDone(CdIterator &I, SIZE64 n)
{
	if (n <= 0) return;
	if (I.Ptr + n != fTotalCount)
	{
		throw ErrArray(
			"A sparse bit matrix can only remove its last elements.");
	}
	TruncateTo(I.Ptr);
	fNeedUpdate = true;
}

void CdSpBit1::TruncateTo(C_Int64 Num)
{
	const C_Int64 row = Num / fRowLen, m = Num - row * fRowLen;
	if (row >= fNumRow)
	{
		// only the incomplete row in memory
		fBufCnt = Num - fNumRow * fRowLen;
		ClearTail(&fBuf[0], fBufCnt);
		return;
	}
	if (fPipeInfo)
	{
		throw ErrArray(
			"A compressed sparse bit matrix cannot remove the elements already written.");
	}
	vector<C_UInt8> bits;
	if (m > 0)
	{
		LoadRow(row);
		const C_UInt8 *s = GetBits();
		bits.assign(s, s + fRowByte);
	}
	try {
		Seek(row, true);
	} catch (...) {
		ResetCursor(); throw;
	}
	const SIZE64 pos = fNextPos;
	// the checkpoints go first: they must never point beyond the data
	CkTruncate(row);
	fTotalStreamSize = pos;
	fNumRow = row;
	fBufCnt = m;
	if (m > 0)
	{
		copy(bits.begin(), bits.end(), fBuf.begin());
		ClearTail(&fBuf[0], m);
	}
	ResetCursor();
}

SIZE64 CdSpBit1::TrimTail()
{
	SIZE64 pos = -1;
	try {
		Seek(fNumRow, true);
		pos = fNextPos;
	} catch (...) {
		ResetCursor();
	}
	if (pos != fTotalStreamSize)
	{
		// find it again without the checkpoints, since they might be damaged
		ResetCursor();
		try {
			Seek(fNumRow, false);
		} catch (...) {
			ResetCursor(); throw;
		}
		if (fNextPos != pos)
		{
			SpResizeIndex(0);
			fCkRow.clear(); fCkPos.clear();
		}
		pos = fNextPos;
	}
	CkTruncate(fNumRow);
	fTotalStreamSize = pos;
	return pos;
}


// ---- checkpoints ----

void CdSpBit1::CkStore(C_Int64 Row, SIZE64 Pos)
{
	fLastCk = Pos;
	if (!fIndexingStream) return;
	fIndexingStream->SetPosition(fNumIndex * CK_SIZE);
	BYTE_LE<CdStream>(fIndexingStream) << Row << TdGDSPos(Pos);
	// a loaded cache is kept in step
	if ((C_Int64)fCkRow.size() == fNumIndex)
		{ fCkRow.push_back(Row); fCkPos.push_back(Pos); }
	fNumIndex ++;
}

CdRecodeStream *CdSpBit1::CkEncoder()
{
	CdBufStream *Buf = fAllocator.BufStream();
	CdStream *s = (fPipeInfo && Buf) ? Buf->Stream() : NULL;
	if (s != fEncStream)
	{
		fEncStream = s;
		fEncoder = dynamic_cast<CdRecodeStream*>(s);
		if (fEncoder && (fEncoder->NumBlock() < 0)) fEncoder = NULL;
		fBlockIdx = 0; fBlockPos = 0;
	}
	return fEncoder;
}

void CdSpBit1::CkResolve(CdRecodeStream *E, bool All)
{
	// all blocks starting before 'End' are known
	const SIZE64 End = All ? fTotalStreamSize : E->TotalIn();
	const C_Int32 NumBlock = E->NumBlock();
	size_t i = 0;
	for (; (i < fCkRecent.size()) && (fCkRecent[i].second < End); i++)
	{
		const SIZE64 pos = fCkRecent[i].second;
		// the start of the buffer when reading this row, see CdBufStream
		const SIZE64 st = (pos >> BufStreamAlign) << BufStreamAlign;
		// whether it is the first row which can be read without the previous
		// block
		bool first = false;
		while (fBlockIdx < NumBlock)
		{
			const SIZE64 p = fBlockPos + E->BlockRawSize(fBlockIdx);
			if (p > st) break;
			fBlockPos = p; fBlockIdx ++;
			first = true;
		}
		if ((first && (pos > fLastCk)) || (pos - fLastCk >= CK_DIST))
			CkStore(fCkRecent[i].first, pos);
	}
	fCkRecent.erase(fCkRecent.begin(), fCkRecent.begin() + i);
}

void CdSpBit1::CkLoad()
{
	if ((C_Int64)fCkRow.size() == fNumIndex) return;
	// not a part of the table if the reading fails
	vector<C_Int64> idx(fNumIndex);
	vector<SIZE64> ps(fNumIndex);
	BYTE_LE<CdStream> IS(fIndexingStream);
	IS.SetPosition(0);
	C_Int64 last_idx = 0;
	SIZE64 last_pos = 0;
	for (C_Int64 i=0; i < fNumIndex; i++)
	{
		TdGDSPos pos;
		IS >> idx[i] >> pos;
		ps[i] = pos;
		// checkpoints are in increasing order; if not, the table is damaged
		// from here on, and 'max' makes the remaining ones never be used
		if ((idx[i] > last_idx) && (ps[i] > last_pos) &&
			(ps[i] <= fTotalStreamSize))
		{
			last_idx = idx[i]; last_pos = ps[i];
		} else
			last_idx = idx[i] = numeric_limits<C_Int64>::max();
	}
	fCkRow.swap(idx);
	fCkPos.swap(ps);
}

void CdSpBit1::CkTruncate(C_Int64 Row)
{
	CkLoad();
	size_t k = fCkRow.size();
	while ((k > 0) && (fCkRow[k-1] >= Row)) k --;
	if (k < fCkRow.size())
	{
		SpResizeIndex(k);
		fCkRow.resize(k); fCkPos.resize(k);
	}
	fLastCk = (k > 0) ? fCkPos[k-1] : 0;
}


// ---- reading ----

int CdSpBit1::ReadHeader(SIZE64 Pos, int &sz, size_t &n)
{
	if (Pos >= fTotalStreamSize) ThrowCorrupt();
	fAllocator.SetPosition(Pos);
	C_UInt64 v = fAllocator.R8b();
	sz = 1;
	if (v >= 0x80)
	{
		v &= 0x7F;
		for (int shift=7; ; shift+=7)
		{
			if (shift > 42) ThrowCorrupt();
			const C_UInt64 b = fAllocator.R8b();
			sz ++;
			v |= (b & 0x7F) << shift;
			if (b < 0x80) break;
		}
	}
	const C_UInt64 m = v >> fShift;
	if ((m > fRowByte) || (Pos + sz + (SIZE64)m > fTotalStreamSize))
		ThrowCorrupt();
	n = m;
	return v & ((1 << fShift) - 1);
}

void CdSpBit1::Seek(C_Int64 Row, bool use_ck)
{
	if (Row < fNextRow) { fNextRow = 0; fNextPos = 0; }
	if (use_ck && (Row - fNextRow > 16) && (fNumIndex > 0))
	{
		// the last checkpoint not after the row
		CkLoad();
		const size_t i = upper_bound(fCkRow.begin(), fCkRow.end(), Row) -
			fCkRow.begin();
		if ((i > 0) && (fCkRow[i-1] > fNextRow))
			{ fNextRow = fCkRow[i-1]; fNextPos = fCkPos[i-1]; }
	}
	while (fNextRow < Row)
	{
		int sz;
		size_t n;
		ReadHeader(fNextPos, sz, n);
		fNextPos += sz + n;
		fNextRow ++;
	}
}

void CdSpBit1::DoLoadRow(C_Int64 Row)
{
	if ((Row < 0) || (Row > fNumRow) || ((Row == fNumRow) && (fBufCnt <= 0)))
		throw ErrArray("Invalid row index of a sparse bit matrix.");
	fCurRow = -1;
	fIdxLoaded = false;
	fMaskIdx = 0;
	if (Row == fNumRow)
	{
		// the incomplete row, which could be changed later
		fBits = &fBuf[0];
		fDense = true; fFlip = false;
		return;
	}
	try {
		Seek(Row, true);
		int sz;
		size_t n;
		const int v = ReadHeader(fNextPos, sz, n);
		if (fData.size() < n) fData.resize(n);
		if (n > 0) fAllocator.ReadData(&fData[0], n);
		fPtr = fData.empty() ? NULL : &fData[0];
		fEnd = fPtr + n;
		const int type = v & 0x03;
		fMaskIdx = v >> 2;
		if ((type == 3) || (fMaskIdx > (int)fMask.size())) ThrowCorrupt();
		fDense = (type == 2); fFlip = (type == 1);
		if (fDense && (size_t(fEnd - fPtr) != fRowByte)) ThrowCorrupt();
		fNextRow = Row + 1;
		fNextPos += sz + n;
	} catch (...) {
		// the cursor stops in the damaged data
		ResetCursor(); throw;
	}
	fBits = NULL;
	fCurRow = Row;
}

const C_UInt8 *CdSpBit1::DoGetBits()
{
	const C_UInt8 *mask = (fMaskIdx > 0) ? &fMask[fMaskIdx - 1][0] : NULL;
	if (mask && !fDense && !fFlip && (fPtr == fEnd))
		return fBits = mask;
	fBitBuf.resize(fBuf.size());
	C_UInt8 *s = &fBitBuf[0];
	if (fDense)
	{
		memcpy(s, fPtr, fRowByte);
		if (mask)
			for (size_t i=0; i < fRowByte; i++) s[i] ^= mask[i];
	} else {
		if (mask)
			memcpy(s, mask, fRowByte);
		else
			memset(s, 0, fRowByte);
		ForEachIndex([s](C_Int64 i) { s[i >> 3] ^= 1 << (i & 7); });
		if (fFlip)
			for (size_t i=0; i < fRowByte; i++) s[i] = ~s[i];
	}
	ClearTail(s, fRowLen);
	for (size_t i=fRowByte; i < fBitBuf.size(); i++) s[i] = 0;
	return fBits = s;
}

void CdSpBit1::ReadRow(C_Int64 Row, TRow &Out)
{
	if (Row >= fNumRow)
		throw ErrArray("Invalid row index of a sparse bit matrix.");
	LoadRow(Row);
	if (fIdxLoaded || IsSparse())
	{
		if (!fIdxLoaded)
		{
			// an index needs at least a byte
			const size_t n = fEnd - fPtr;
			if (fIdxBuf.size() < n + 1) fIdxBuf.resize(n + 1);
			C_Int32 *p = &fIdxBuf[0];
			ForEachIndex([&p](C_Int64 i) { *p++ = (C_Int32)i; });
			fIdxNum = p - &fIdxBuf[0];
			fIdxLoaded = true;
		}
		Out.Bits = NULL; Out.Idx = &fIdxBuf[0];
		Out.Num = fIdxNum; Out.Flip = fFlip;
	} else {
		Out.Bits = GetBits(); Out.Idx = NULL;
		Out.Num = 0; Out.Flip = false;
	}
}

template<typename MEM_TYPE> void CdSpBit1::ReadSparse(CdIterator &I,
	const CdSpSelection &sel, vector<int> &out_i, vector<MEM_TYPE> &out_x)
{
	if (sel.Length() <= 0) return;
	const C_Int64 Start = I.Ptr;
	C_Int64 pos = Start + sel.Start();
	const C_Int64 End = pos + sel.Length();
	for (C_Int64 row = pos / fRowLen; pos < End; row++)
	{
		const C_Int64 base = row * fRowLen;
		const C_Int64 st = pos - base, ed = min(End - base, fRowLen);
		LoadRow(row);
		auto f = [&](C_Int64 i)
			{
				const int j = sel.Index(int(base + i - Start));
				if (j >= 0) { out_i.push_back(j); out_x.push_back(1); }
			};
		if (IsSparse() && !fFlip)
			ForEachIndex([&](C_Int64 i) { if ((st <= i) && (i < ed)) f(i); });
		else
			ForEachBit(GetBits(), st, ed, f);
		pos = base + ed;
	}
}

void CdSpBit1::read_sp(CdIterator &I, const CdSpSelection &sel,
	vector<int> &out_i, vector<double> &out_x)
{
	ReadSparse(I, sel, out_i, out_x);
}

void CdSpBit1::read_sp(CdIterator &I, const CdSpSelection &sel,
	vector<int> &out_i, vector<C_Int32> &out_x)
{
	ReadSparse(I, sel, out_i, out_x);
}


// ---- copying ----

void CdSpBit1::AppendIter(CdIterator &I, C_Int64 Count)
{
	_CheckAppend(Count);
	CdSpBit1 *Src = dynamic_cast<CdSpBit1*>(I.Handler);
	if (Src && (Src != this) && (Src->fRowLen == fRowLen) && (fBufCnt == 0) &&
		(I.Ptr % fRowLen == 0) && (Count >= fRowLen) &&
		fAllocator.BufStream() && Src->fAllocator.BufStream())
	{
		const C_Int64 st = I.Ptr / fRowLen, n = Count / fRowLen;
		if ((st < 0) || (st + n > Src->fNumRow))
			throw ErrArray("Invalid row index of a sparse bit matrix.");
		CheckWritable();
		_SetLargeBuffer();
		// the same masks are needed to copy the bytes
		if (fMask.empty() && (fNumRow == 0))
			AddMask(Src->fMask);
		if (fMask == Src->fMask)
		{
			CdBufStream *SBuf = Src->fAllocator.BufStream();
			// both ends of the rows
			SIZE64 p1, p2;
			try {
				Src->Seek(st, true); p1 = Src->fNextPos;
				Src->Seek(st + n, true); p2 = Src->fNextPos;
			} catch (...) {
				Src->ResetCursor(); throw;
			}
			Src->CkLoad();
			// A large block is copied between the underlying streams, which
			// move the whole compressed blocks over unchanged if both use the
			// same random-access compression. A small one is compressed again,
			// so that there are not many small compressed blocks. A source
			// still being compressed cannot be read back, and is left to
			// CopyTo to report that.
			CdBufStream *DBuf = fAllocator.BufStream();
			CdRecodeStream *E = CkEncoder();
			if (E)
			{
				// the checkpoints should be in increasing order
				DBuf->FlushWrite();
				CkResolve(E, true);
			}
			DBuf->SetPosition(fTotalStreamSize);
			if ((p2 - p1 >= 65536) && !(Src->fPipeInfo &&
				Src->fPipeInfo->WriteMode(*SBuf)))
			{
				SBuf->FlushWrite();
				DBuf->CopyFrom(*SBuf->Stream(), p1, p2 - p1);
			} else
				Src->fAllocator.CopyTo(*DBuf, p1, p2 - p1);
			// the checkpoints of the rows copied
			CkLoad();
			for (size_t i=0; i < Src->fCkRow.size(); i++)
			{
				const C_Int64 r = Src->fCkRow[i];
				if ((r >= st) && (r < st + n) && (fNumRow + r - st > 0))
				{
					CkStore(fNumRow + r - st,
						fTotalStreamSize + Src->fCkPos[i] - p1);
				}
			}
			fTotalStreamSize += p2 - p1;
			fNumRow += n;
			AddCount(n * fRowLen);
			// pass over the blocks which have been copied
			if (E)
			{
				for (; fBlockIdx < E->NumBlock(); fBlockIdx++)
				{
					const SIZE64 p = fBlockPos + E->BlockRawSize(fBlockIdx);
					if (p >= fTotalStreamSize) break;
					fBlockPos = p;
				}
			}
		} else {
			// also use the masks of the source
			vector<TMask> v;
			for (size_t i=0; i < Src->fMask.size(); i++)
			{
				if (find(fMask.begin(), fMask.end(), Src->fMask[i]) == fMask.end())
					v.push_back(Src->fMask[i]);
			}
			const size_t m = fMask.size() + v.size();
			if ((m <= (size_t)MAX_NUM_MASK) &&
					((fNumRow == 0) || (HeaderShift(m) == fShift)))
				AddMask(v);
			for (C_Int64 i=0; i < n; i++)
			{
				Src->LoadRow(st + i);
				WriteBits(Src->GetBits());
				AddCount(fRowLen);
			}
		}
		I.Ptr += n * fRowLen;
		Count -= n * fRowLen;
		if (Count <= 0) return;
	}
	CdAbstractArray::AppendIter(I, Count);
}


// ---- masks ----

void CdSpBit1::AddMask(const vector<TMask> &Masks)
{
	if (Masks.empty()) return;
	if (fMask.size() + Masks.size() > (size_t)MAX_NUM_MASK)
		throw ErrArray("There are too many masks in a sparse bit matrix.");
	const int shift = HeaderShift(fMask.size() + Masks.size());
	if ((shift != fShift) && (fNumRow > 0))
	{
		throw ErrArray(
			"The masks should be added before the data in a sparse bit matrix.");
	}
	for (size_t i=0; i < Masks.size(); i++)
	{
		if (Masks[i].size() < fRowByte)
			throw ErrArray("Invalid mask of a sparse bit matrix.");
	}
	for (size_t i=0; i < Masks.size(); i++)
	{
		TMask m(Masks[i].begin(), Masks[i].begin() + fRowByte);
		ClearTail(&m[0], fRowLen);
		m.resize(Pad8(fRowByte), 0);
		fMask.push_back(m);
	}
	fShift = shift;
	// fBits might point to a mask
	ResetCursor();
	SaveMask();
}

void CdSpBit1::SaveMask()
{
	if (!fMaskStream) return;
	vector<C_UInt8> buf;
	if (!fMask.empty())
	{
		vector<C_UInt8> s;
		for (size_t i=0; i < fMask.size(); i++)
			s.insert(s.end(), fMask[i].begin(), fMask[i].begin() + fRowByte);
		uLongf n = compressBound(s.size());
		buf.resize(1 + n);
		buf[0] = fMask.size();
		if (compress2(&buf[1], &n, &s[0], s.size(), Z_BEST_COMPRESSION) != Z_OK)
			throw ErrArray("Fail to compress the masks of a sparse bit matrix.");
		buf.resize(1 + n);
	}
	fMaskStream->SetSize(buf.size());
	if (!buf.empty())
	{
		fMaskStream->SetPosition(0);
		fMaskStream->WriteData(&buf[0], buf.size());
	}
}

void CdSpBit1::LoadMask()
{
	const SIZE64 size = fMaskStream->GetSize();
	if (size <= 0) return;
	static const char *ERR = "Invalid masks of a sparse bit matrix.";
	C_UInt8 num = 0;
	fMaskStream->SetPosition(0);
	fMaskStream->ReadData(&num, 1);
	const SIZE64 total = SIZE64(num) * fRowByte;
	// the largest ratio of the compression is about 1032
	if ((num <= 0) || (num > MAX_NUM_MASK) || (size <= 1) ||
			(total / 1040 > size) || (size - 1 > total + total/100 + 1024))
		throw ErrArray(ERR);
	vector<C_UInt8> buf(size - 1), s(total);
	fMaskStream->ReadData(&buf[0], buf.size());
	uLongf n = total;
	if ((uncompress(&s[0], &n, &buf[0], buf.size()) != Z_OK) ||
			((SIZE64)n != total))
		throw ErrArray(ERR);
	for (int i=0; i < num; i++)
	{
		TMask m(s.begin() + i*fRowByte, s.begin() + (i + 1)*fRowByte);
		ClearTail(&m[0], fRowLen);
		m.resize(Pad8(fRowByte), 0);
		fMask.push_back(m);
	}
	fShift = HeaderShift(num);
}


/// find the masks: the rows with similar bits are in the same group, and a bit is
/// one in the mask if it is one in more than half of the rows of the group, which
/// minimizes the total number of the bits different from the mask
class COREARRAY_DLL_LOCAL CdMaskFinder
{
public:
	/// a group of rows with similar bits
	struct TGroup
	{
		vector<C_UInt64> Bit;   ///< the mask
		size_t NumBit;          ///< min(the number of ones, the number of zeros)
		/// the number of rows with a one, the k-th bits of the numbers are in
		/// Count[k], so that 64 numbers are increased at a time
		vector< vector<C_UInt64> > Count;
		C_Int64 Num;            ///< the number of rows
		C_Int64 First;          ///< the first row
		int NumBlock;           ///< the number of rows in the current block
		C_Int64 NumDense;       ///< the number of rows in the blocks in which the
		                        ///  group has at least a quarter of rows
		double Save;            ///< the number of bytes saved by the mask
	};
	vector<TGroup> List;

	CdMaskFinder(size_t row_len): RowLen(row_len), RowByte((row_len + 7) / 8),
		NumWord((row_len + 63) / 64), NumRow(0), Row(NumWord) { }

	/// add a row
	/** \param bits   packed bits
	 *  \param len    the number of bytes used by the row without any mask
	**/
	void Add(const C_UInt8 *bits, size_t len)
	{
		NumRow ++;
		for (size_t i=0; i < NumWord; i++) Row[i] = BM_Load64(bits + i*8);
		// the number of bits different from all zeros or ones
		const size_t num = NumMinor(Row);
		// the most similar group
		size_t best = num;
		TGroup *g = NULL;
		for (size_t i=0; i < List.size(); i++)
		{
			const size_t d = Diff(Row, List[i].Bit, best);
			if (d < best) { best = d; g = &List[i]; }
		}
		// at least half of the bits should be explained by the mask
		if (!g || (best > num / 2))
		{
			if (List.size() < MAX_GROUP)
			{
				List.push_back(TGroup());
				g = &List.back();
			} else {
				g = &List[0];
				for (size_t i=1; i < List.size(); i++)
					if (List[i].Num < g->Num) g = &List[i];
			}
			g->Bit = Row; g->NumBit = num;
			g->Count.clear();
			g->Num = 0; g->First = NumRow; g->Save = 0;
			g->NumBlock = 0; g->NumDense = 0;
			best = 0;
		}
		// increase the numbers
		for (size_t i=0; i < NumWord; i++)
		{
			C_UInt64 c = Row[i];
			for (size_t k=0; c; k++)
			{
				if (k >= g->Count.size())
					g->Count.push_back(vector<C_UInt64>(NumWord, 0));
				C_UInt64 &v = g->Count[k][i];
				const C_UInt64 t = v & c;
				v ^= c; c = t;
			}
		}
		g->Num ++;
		g->NumBlock ++;
		g->Save += double(len) - double(min(best, RowByte));
		// update the mask when there are 8, 16, 32, ... rows
		if ((g->Num >= 8) && ((g->Num & (g->Num - 1)) == 0)) Update(*g);
		if (NumRow % BLOCK_SIZE == 0) EndBlock(BLOCK_SIZE);
	}

	/// get the masks after adding all rows
	void Done(double min_row)
	{
		EndBlock(NumRow % BLOCK_SIZE);
		for (size_t i=0; i < List.size(); i++) Update(List[i]);
		// merge the groups if the masks are almost the same
		for (size_t i=0; i < List.size(); i++)
		{
			for (size_t j=i+1; j < List.size(); )
			{
				TGroup &a = List[i], &b = List[j];
				const size_t n = max(a.NumBit, b.NumBit) / 8;
				if (Diff(a.Bit, b.Bit, n + 1) <= n)
				{
					Merge(a, b);
					a.Num += b.Num; a.NumDense += b.NumDense; a.Save += b.Save;
					a.First = min(a.First, b.First);
					Update(a);
					List.erase(List.begin() + j);
					j = i + 1;
				} else
					j ++;
			}
		}
		// it should save the bytes of 'min_row' dense rows, and most of the rows
		// should be in a region instead of scattered
		for (size_t i=0; i < List.size(); )
		{
			const TGroup &g = List[i];
			if ((g.NumBit == 0) || (g.Save < min_row * RowByte) ||
					(g.NumDense * 2 < g.Num))
				List.erase(List.begin() + i);
			else
				i ++;
		}
		sort(List.begin(), List.end(), Less);
	}

private:
	static const size_t MAX_GROUP = 16;  ///< the maximum number of groups
	static const int BLOCK_SIZE = 256;   ///< the number of rows in a block
	const size_t RowLen, RowByte, NumWord;
	C_Int64 NumRow;                      ///< the number of the rows used
	vector<C_UInt64> Row;

	static bool Less(const TGroup &a, const TGroup &b)
		{ return a.First < b.First; }
	/// min(the number of ones, the number of zeros)
	size_t NumMinor(const vector<C_UInt64> &a) const
	{
		size_t n = 0;
		for (size_t i=0; i < NumWord; i++) n += BM_NumBit(a[i]);
		return min(n, RowLen - n);
	}
	/// the number of different bits, stop if it is not less than 'limit'
	size_t Diff(const vector<C_UInt64> &a, const vector<C_UInt64> &b,
		size_t limit) const
	{
		size_t n = 0;
		for (size_t i=0; (i < NumWord) && (n < limit); )
		{
			const size_t ed = min(i + 64, NumWord);
			for (; i < ed; i++) n += BM_NumBit(a[i] ^ b[i]);
		}
		return n;
	}
	/// called at the end of a block
	void EndBlock(int num)
	{
		for (size_t i=0; i < List.size(); i++)
		{
			TGroup &g = List[i];
			if (g.NumBlock * 4 >= num) g.NumDense += g.NumBlock;
			g.NumBlock = 0;
		}
	}
	/// a bit is one in the mask if it is one in more than half of the rows
	void Update(TGroup &g)
	{
		const C_UInt64 half = g.Num / 2;
		int top = g.Count.size();
		while (half >> top) top ++;
		for (size_t i=0; i < NumWord; i++)
		{
			// compare 64 numbers with 'half' from the highest bit
			C_UInt64 gt = 0, eq = ~C_UInt64(0);
			for (int k=top-1; k >= 0; k--)
			{
				const C_UInt64 v = (k < (int)g.Count.size()) ? g.Count[k][i] : 0;
				if ((half >> k) & 1)
					eq &= v;
				else
					{ gt |= eq & v; eq &= ~v; }
			}
			g.Bit[i] = gt;
		}
		g.NumBit = NumMinor(g.Bit);
	}
	/// add the numbers of b to a
	void Merge(TGroup &a, const TGroup &b)
	{
		vector<C_UInt64> c(NumWord, 0);
		for (size_t k=0; ; k++)
		{
			if (k >= b.Count.size())
			{
				bool zero = true;
				for (size_t i=0; i < NumWord; i++) if (c[i]) zero = false;
				if (zero) break;
			}
			if (k >= a.Count.size())
				a.Count.push_back(vector<C_UInt64>(NumWord, 0));
			for (size_t i=0; i < NumWord; i++)
			{
				const C_UInt64 x = a.Count[k][i];
				const C_UInt64 y = (k < b.Count.size()) ? b.Count[k][i] : 0;
				a.Count[k][i] = x ^ y ^ c[i];
				c[i] = (x & y) | (x & c[i]) | (y & c[i]);
			}
		}
	}
};

void CdSpBit1::FindMask(double MinRow, vector<TMask> &Out)
{
	Out.clear();
	CdMaskFinder find(fRowLen);
	for (C_Int64 i=0; i < fNumRow; i++)
	{
		LoadRow(i);
		// a short row is not useful
		const size_t n = fEnd - fPtr;
		if (fMaskIdx <= 0)
			if ((n < 2) || (n < fRowByte / 8)) continue;
		find.Add(GetBits(), n);
	}
	find.Done(MinRow);
	for (size_t i=0; i < find.List.size(); i++)
	{
		const vector<C_UInt64> &s = find.List[i].Bit;
		TMask m(fBuf.size(), 0);
		for (size_t k=0; k < m.size(); k++)
			m[k] = C_UInt8(s[k >> 3] >> ((k & 7)*8));
		Out.push_back(m);
	}
}
