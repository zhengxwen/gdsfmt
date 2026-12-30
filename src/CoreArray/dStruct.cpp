// ===========================================================
//     _/_/_/   _/_/_/  _/_/_/_/    _/_/_/_/  _/_/_/   _/_/_/
//      _/    _/       _/             _/    _/    _/   _/   _/
//     _/    _/       _/_/_/_/       _/    _/    _/   _/_/_/
//    _/    _/       _/             _/    _/    _/   _/
// _/_/_/   _/_/_/  _/_/_/_/_/     _/     _/_/_/   _/_/
// ===========================================================
//
// dStruct.cpp: Data container - array, matrix, etc
//
// Copyright (C) 2007-2026    Xiuwen Zheng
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

#include "dStruct.h"
#include "dParallel.h"
#include <memory>
#include <algorithm>
#include <typeinfo>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>


using namespace std;
using namespace CoreArray;
using namespace CoreArray::_INTERNAL;


static const char *ERR_SVTYPE = "Invalid SVType.";


// =====================================================================
// CdVarLenIndex: on-disk checkpoint table for variable-length elements
// =====================================================================

bool CdVarLenIndex::Lookup(C_Int64 Index, C_Int64 &OutIndex, SIZE64 &OutPos) const
{
	if (!fStream || !fUsable || (Index < STRIDE)) return false;
	C_Int64 i = Index / STRIDE;
	// checkpoints are written in order, so the stream size says how many
	// exist -- while data is being written the table trails it, and a lookup
	// past its end settles for the last one written
	C_Int64 avail = fStream->GetSize() / GDS_POS_SIZE;
	if (i > avail) i = avail;
	if (i < 1) return false;
	for (; i >= 1; i--)
	{
		fStream->SetPosition((i-1)*GDS_POS_SIZE);
		TdGDSPos pos;
		BYTE_LE<CdStream>(fStream) >> pos;
		// an element takes at least one byte, so a smaller offset is a gap
		// left by an earlier version (see Store)
		if (SIZE64(pos) >= i * STRIDE)
		{
			OutIndex = i * STRIDE;
			OutPos = pos;
			return true;
		}
	}
	return false;
}

bool CdVarLenIndex::Match(C_Int64 Index, SIZE64 Pos) const
{
	const C_Int64 i = Index / STRIDE;
	if (!fStream || !fUsable || (i < 1)) return true;
	if (i > fStream->GetSize() / GDS_POS_SIZE) return true;
	fStream->SetPosition((i-1)*GDS_POS_SIZE);
	TdGDSPos p;
	BYTE_LE<CdStream>(fStream) >> p;
	return (SIZE64(p) == Pos) || (SIZE64(p) < i * STRIDE);  // or a gap
}

bool CdVarLenIndex::Confirm(C_Int64 Index, SIZE64 Pos) const
{
	const C_Int64 i = Index / STRIDE;
	if (!fStream || (i < 1) || (i > fStream->GetSize() / GDS_POS_SIZE))
		return false;
	fStream->SetPosition((i-1)*GDS_POS_SIZE);
	TdGDSPos p;
	BYTE_LE<CdStream>(fStream) >> p;
	return SIZE64(p) == Pos;
}

void CdVarLenIndex::Store(C_Int64 Index, SIZE64 Pos)
{
	if (!fStream || (Index < STRIDE)) return;
	SIZE64 at = (Index / STRIDE - 1) * GDS_POS_SIZE;
	// never leave a gap: the table can be shorter than the data (e.g., data
	// written by a version without the table), and it then stays as it is
	if (at > fStream->GetSize()) return;
	// grow first: CdBlockStream refuses a seek past its end
	if (fStream->GetSize() < at + GDS_POS_SIZE)
		fStream->SetSize(at + GDS_POS_SIZE);
	fStream->SetPosition(at);
	BYTE_LE<CdStream>(fStream) << TdGDSPos(Pos);
}

void CdVarLenIndex::StoreFixed(C_Int64 Index, C_Int64 Cnt, SIZE64 Pos,
	ssize_t ElmSize)
{
	if (!fStream) return;
	for (C_Int64 t = (Index/STRIDE + 1)*STRIDE; t <= Index + Cnt; t += STRIDE)
		Store(t, Pos + (t - Index)*ElmSize);
}

void CdVarLenIndex::Shift(C_Int64 Index, SIZE64 Delta)
{
	if (!fStream || (Delta == 0)) return;
	C_Int64 avail = fStream->GetSize() / GDS_POS_SIZE;
	// checkpoint i marks element i*STRIDE; it moved only if that element lies
	// strictly after the one just rewritten
	for (C_Int64 i = Index / STRIDE + 1; i <= avail; i++)
	{
		SIZE64 at = (i-1)*GDS_POS_SIZE;
		fStream->SetPosition(at);
		TdGDSPos pos;
		BYTE_LE<CdStream>(fStream) >> pos;
		if (SIZE64(pos) < i * STRIDE) continue;  // a gap, see Lookup
		fStream->SetPosition(at);
		BYTE_LE<CdStream>(fStream) << TdGDSPos(SIZE64(pos) + Delta);
	}
}

void CdVarLenIndex::Truncate(C_Int64 Count)
{
	if (!fStream) return;
	SIZE64 want = (Count / STRIDE) * GDS_POS_SIZE;
	if (fStream->GetSize() > want) fStream->SetSize(want);
}


// =====================================================================
// CdIterator
// =====================================================================

CdIterator& CdIterator::operator++()
{
	Handler->IterOffset(*this, +1);
	return *this;
}

CdIterator& CdIterator::operator--()
{
	Handler->IterOffset(*this, -1);
	return *this;
}

CdIterator& CdIterator::operator+= (SIZE64 offset)
{
	Handler->IterOffset(*this, offset);
	return *this;
}

CdIterator& CdIterator::operator-= (SIZE64 offset)
{
	Handler->IterOffset(*this, -offset);
	return *this;
}

C_Int64 CdIterator::GetInteger()
{
	return Handler->IterGetInteger(*this);
}

double CdIterator::GetFloat()
{
	return Handler->IterGetFloat(*this);
}

UTF16String CdIterator::GetString()
{
	return Handler->IterGetString(*this);
}

void CdIterator::SetInteger(C_Int64 val)
{
	Handler->IterSetInteger(*this, val);
}

void CdIterator::SetFloat(double val)
{
	Handler->IterSetFloat(*this, val);
}

void CdIterator::SetString(const UTF16String &val)
{
	Handler->IterSetString(*this, val);
}

void *CdIterator::ReadData(void *OutBuf, ssize_t n, C_SVType OutSV)
{
    return Handler->IterRData(*this, OutBuf, n, OutSV);
}

void *CdIterator::ReadDataEx(void *OutBuf, ssize_t n, C_SVType OutSV, const C_BOOL Selection[])
{
    return Handler->IterRDataEx(*this, OutBuf, n, OutSV, Selection);
}

const void *CdIterator::WriteData(const void *InBuf, ssize_t n, C_SVType InSV)
{
    return Handler->IterWData(*this, InBuf, n, InSV);
}

void CdIterator::Copy(CdIterator &d, CdIterator &s, C_Int64 Count)
{
	#define ITER_COPY(TYPE, SV) \
		{ \
			const ssize_t SIZE = COREARRAY_STREAM_BUFFER / sizeof(TYPE); \
			TYPE Buffer[SIZE]; \
			while (Count > 0) \
			{ \
				ssize_t n = (Count <= SIZE) ? Count : SIZE; \
				s.ReadData(Buffer, n, SV); \
				d.WriteData(Buffer, n, SV); \
				Count -= n; \
			} \
			break; \
		}

	switch (d.Handler->SVType())
	{
		case svInt8:
			ITER_COPY(C_Int8, svInt8);
		case svUInt8:
			ITER_COPY(C_UInt8, svUInt8);
		case svInt16:
			ITER_COPY(C_Int16, svInt16);
		case svUInt16:
			ITER_COPY(C_UInt16, svUInt16);
		case svInt32:
			ITER_COPY(C_Int32, svInt32);
		case svUInt32:
			ITER_COPY(C_UInt32, svUInt32);
		case svInt64: case svCustomInt:
			ITER_COPY(C_Int64, svInt64);
		case svUInt64: case svCustomUInt:
			ITER_COPY(C_UInt64, svUInt64);
		case svFloat32:
			ITER_COPY(C_Float32, svFloat32);
		case svFloat64: case svCustomFloat:
			ITER_COPY(C_Float64, svFloat64);
		case svStrUTF8:
			ITER_COPY(UTF8String, svStrUTF8);
		case svStrUTF16: case svCustomStr:
			ITER_COPY(UTF16String, svStrUTF16);
		default:
			throw ErrContainer(ERR_SVTYPE);
	}

	#undef ITER_COPY
}



// =====================================================================
// CdContainer
// =====================================================================

CdContainer::CdContainer(): CdGDSObjPipe()
{ }

CdContainer::~CdContainer()
{ }

void CdContainer::Caching()
{
	// do nothing ...
}

SIZE64 CdContainer::GDSStreamSize()
{
	return -1;
}

void *CdContainer::IterRData(CdIterator &I, void *OutBuf, ssize_t n,
	C_SVType OutSV)
{
	#define ITER_READ_INT(TYPE) { \
			TYPE *p = (TYPE*)OutBuf; \
			for (; n > 0; n--, ++I) *p++ = I.GetInteger(); \
			return p; \
		}
	#define ITER_READ_FLOAT(TYPE) { \
			TYPE *p = (TYPE*)OutBuf; \
			for (; n > 0; n--, ++I) *p++ = I.GetFloat(); \
			return p; \
		}

	switch (OutSV)
	{
		case svInt8:
			ITER_READ_INT(C_Int8);
		case svUInt8:
			ITER_READ_INT(C_UInt8);
		case svInt16:
			ITER_READ_INT(C_Int16);
		case svUInt16:
			ITER_READ_INT(C_UInt16);
		case svInt32:
			ITER_READ_INT(C_Int32);
		case svUInt32:
			ITER_READ_INT(C_UInt32);
		case svInt64:
			ITER_READ_INT(C_Int64);
		case svUInt64:
			ITER_READ_INT(C_UInt64);
		case svFloat32:
			ITER_READ_FLOAT(C_Float32);
		case svFloat64:
			ITER_READ_FLOAT(C_Float64);
		case svStrUTF8:
			{
				UTF8String *p = (UTF8String*)OutBuf;
				for (; n > 0; n--, ++I) *p++ = UTF16ToUTF8(I.GetString());
				return p;
			}
		case svStrUTF16:
			{
				UTF16String *p = (UTF16String*)OutBuf;
				for (; n > 0; n--, ++I) *p++ = I.GetString();
				return p;
			}
		default:
			throw ErrContainer(ERR_SVTYPE);
	}

	return OutBuf;

	#undef ITER_READ_INT
	#undef ITER_READ_FLOAT
}

void *CdContainer::IterRDataEx(CdIterator &I, void *OutBuf, ssize_t n,
	C_SVType OutSV, const C_BOOL Selection[])
{
	#define ITER_READ_INT(TYPE) { \
			TYPE *p = (TYPE*)OutBuf; \
			for (; n > 0; n--, ++I) \
				if (*Selection++) *p++ = I.GetInteger(); \
			return p; \
		}
	#define ITER_READ_FLOAT(TYPE) { \
			TYPE *p = (TYPE*)OutBuf; \
			for (; n > 0; n--, ++I) \
				if (*Selection++) *p++ = I.GetFloat(); \
			return p; \
		}

	switch (OutSV)
	{
		case svInt8:
			ITER_READ_INT(C_Int8);
		case svUInt8:
			ITER_READ_INT(C_UInt8);
		case svInt16:
			ITER_READ_INT(C_Int16);
		case svUInt16:
			ITER_READ_INT(C_UInt16);
		case svInt32:
			ITER_READ_INT(C_Int32);
		case svUInt32:
			ITER_READ_INT(C_UInt32);
		case svInt64:
			ITER_READ_INT(C_Int64);
		case svUInt64:
			ITER_READ_INT(C_UInt64);
		case svFloat32:
			ITER_READ_FLOAT(C_Float32);
		case svFloat64:
			ITER_READ_FLOAT(C_Float64);
		case svStrUTF8:
			{
				UTF8String *p = (UTF8String*)OutBuf;
				for (; n > 0; n--, ++I)
					if (*Selection++) *p++ = UTF16ToUTF8(I.GetString());
				return p;
			}
		case svStrUTF16:
			{
				UTF16String *p = (UTF16String*)OutBuf;
				for (; n > 0; n--, ++I)
					if (*Selection++) *p++ = I.GetString();
				return p;
			}
		default:
			throw ErrContainer(ERR_SVTYPE);
	}

	return OutBuf;

	#undef ITER_READ_INT
	#undef ITER_READ_FLOAT
}

const void *CdContainer::IterWData(CdIterator &I, const void *InBuf,
	ssize_t n, C_SVType InSV)
{
	#define ITER_WRITE_INT(TYPE) { \
			const TYPE *p = (const TYPE*)InBuf; \
			for (; n > 0; n--, ++I) I.SetInteger(*p++); \
			return p; \
		}
	#define ITER_WRITE_FLOAT(TYPE) { \
			const TYPE *p = (const TYPE*)InBuf; \
			for (; n > 0; n--, ++I) I.SetFloat(*p++); \
			return p; \
		}

	switch (InSV)
	{
		case svInt8:
			ITER_WRITE_INT(C_Int8);
		case svUInt8:
			ITER_WRITE_INT(C_UInt8);
		case svInt16:
			ITER_WRITE_INT(C_Int16);
		case svUInt16:
			ITER_WRITE_INT(C_UInt16);
		case svInt32:
			ITER_WRITE_INT(C_Int32);
		case svUInt32:
			ITER_WRITE_INT(C_UInt32);
		case svInt64:
			ITER_WRITE_INT(C_Int64);
		case svUInt64:
			ITER_WRITE_INT(C_UInt64);
		case svFloat32:
			ITER_WRITE_FLOAT(C_Float32);
		case svFloat64:
			ITER_WRITE_FLOAT(C_Float64);
		case svStrUTF8:
			{
				const UTF8String *p = (const UTF8String*)InBuf;
				for (; n > 0; n--, ++I) I.SetString(UTF8ToUTF16(*p++));
				return p;
			}
		case svStrUTF16:
			{
				const UTF16String *p = (const UTF16String*)InBuf;
				for (; n > 0; n--, ++I) I.SetString(*p++);
				return p;
			}
		default:
			throw ErrContainer(ERR_SVTYPE);
	}

	return InBuf;

	#undef ITER_WRITE_INT
	#undef ITER_WRITE_FLOAT
}



// =====================================================================
// CdAbstractArray
// =====================================================================

static const char *ERR_READ_INV_SV   = "ReadData: Invalid SVType.";
static const char *ERR_READEX_INV_SV = "ReadDataEx: Invalid SVType.";
static const char *ERR_WRITE_INV_SV  = "WriteData: Invalid SVType.";
static const char *ERR_INV_DIM_RECT  = "Invalid dimension 'Start' and 'Length'.";

namespace CoreArray
{
	namespace _INTERNAL
	{
		template<typename TYPE> struct COREARRAY_DLL_LOCAL ITER_INT
		{
			/// read an array from an iterator
			static TYPE *Read(CdIterator &I, TYPE *p, ssize_t n)
			{
				for (; n > 0; n--, ++I) *p++ = I.GetInteger();
				return p;
			}
			/// read an array with selection from an iterator
			static TYPE *ReadEx(CdIterator &I, TYPE *p, ssize_t n, const C_BOOL *Sel)
			{
				for (; n > 0; n--, ++I, Sel++)
					if (*Sel) *p++ = I.GetInteger();
				return p;
			}
			/// write an array to an iterator
			static const TYPE *Write(CdIterator &I, const TYPE *p, ssize_t n)
			{
				for (; n > 0; n--, ++I) I.SetInteger(*p++);
				return p;
			}
		};

		template<typename TYPE> struct COREARRAY_DLL_LOCAL ITER_FLOAT
		{
			/// read an array from an iterator
			static TYPE *Read(CdIterator &I, TYPE *p, ssize_t n)
			{
				for (; n > 0; n--, ++I) *p++ = I.GetFloat();
				return p;
			}
			/// read an array with selection from an iterator
			static TYPE *ReadEx(CdIterator &I, TYPE *p, ssize_t n, const C_BOOL *Sel)
			{
				for (; n > 0; n--, ++I, Sel++)
					if (*Sel) *p++ = I.GetFloat();
				return p;
			}
			/// write an array to an iterator
			static const TYPE *Write(CdIterator &I, const TYPE *p, ssize_t n)
			{
				for (; n > 0; n--, ++I) I.SetFloat(*p++);
				return p;
			}
		};

		/// read an array from an iterator
		static UTF8String *ITER_STR8_Read(CdIterator &I, UTF8String *p, ssize_t n)
		{
			for (; n > 0; n--, ++I) *p++ = UTF16ToUTF8(I.GetString());
			return p;
		}
		/// read an array with selection from an iterator
		static UTF8String *ITER_STR8_ReadEx(CdIterator &I, UTF8String *p, ssize_t n, const C_BOOL *Sel)
		{
			for (; n > 0; n--, ++I, Sel++)
				if (*Sel) *p++ = UTF16ToUTF8(I.GetString());
			return p;
		}

		/// read an array from an iterator
		static UTF16String *ITER_STR16_Read(CdIterator &I, UTF16String *p, ssize_t n)
		{
			for (; n > 0; n--, ++I) *p++ = I.GetString();
			return p;
		}
		/// read an array with selection from an iterator
		static UTF16String *ITER_STR16_ReadEx(CdIterator &I, UTF16String *p, ssize_t n, const C_BOOL *Sel)
		{
			for (; n > 0; n--, ++I, Sel++)
				if (*Sel) *p++ = I.GetString();
			return p;
		}

		/// write an array to an iterator
		static const UTF8String *ITER_STR8_Write(CdIterator &I, const UTF8String *p, ssize_t n)
		{
			for (; n > 0; n--, ++I) I.SetString(UTF8ToUTF16(*p++));
			return p;
		}
		/// write an array to an iterator
		static const UTF16String *ITER_STR16_Write(CdIterator &I, const UTF16String *p, ssize_t n)
		{
			for (; n > 0; n--, ++I) I.SetString(*p++);
			return p;
		}
	}
}

CdAbstractArray::CdAbstractArray(): CdContainer()
{ }

CdAbstractArray::~CdAbstractArray()
{ }

void CdAbstractArray::Assign(CdGDSObj &Source, bool Full)
{
	// nothing to do; going on would empty the array before reading it
	if (&Source == this) return;
	if (dynamic_cast<CdContainer*>(&Source))
	{
		CdContainer &Array = *static_cast<CdContainer*>(&Source);
		if (Full)
			AssignAttribute(Source);
		if (dynamic_cast<CdAbstractArray*>(&Source))
		{
			static_cast<CdAbstractArray*>(&Source)->_AssignToDim(*this);
		}
		C_Int64 Count = Array.TotalCount();
		CdIterator I = Array.IterBegin();
		this->AppendIter(I, Count);
		CloseWriter();
	} else
		RaiseInvalidAssign(dName(), &Source);
}

void *CdAbstractArray::ReadData(const C_Int32 *Start, const C_Int32 *Length,
	void *OutBuffer, C_SVType OutSV)
{
	TArrayDim DStart, DLength;
	if (!Start)
	{
		memset(DStart, 0, sizeof(C_Int32)*DimCnt());
		Start = DStart;
	}
	if (!Length)
	{
		GetDim(DLength);
		Length = DLength;
	}

	_CheckRect(Start, Length);
	switch (OutSV)
	{
		case svInt8:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_Int8*)OutBuffer, IIndex, ITER_INT<C_Int8>::Read);
		case svUInt8:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_UInt8*)OutBuffer, IIndex, ITER_INT<C_UInt8>::Read);
		case svInt16:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_Int16*)OutBuffer, IIndex, ITER_INT<C_Int16>::Read);
		case svUInt16:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_UInt16*)OutBuffer, IIndex, ITER_INT<C_UInt16>::Read);
		case svInt32:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_Int32*)OutBuffer, IIndex, ITER_INT<C_Int32>::Read);
		case svUInt32:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_UInt32*)OutBuffer, IIndex, ITER_INT<C_UInt32>::Read);
		case svInt64:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_Int64*)OutBuffer, IIndex, ITER_INT<C_Int64>::Read);
		case svUInt64:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_UInt64*)OutBuffer, IIndex, ITER_INT<C_UInt64>::Read);
		case svFloat32:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_Float32*)OutBuffer, IIndex, ITER_FLOAT<C_Float32>::Read);
		case svFloat64:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(C_Float64*)OutBuffer, IIndex, ITER_FLOAT<C_Float64>::Read);
		case svStrUTF8:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(UTF8String*)OutBuffer, IIndex, ITER_STR8_Read);
		case svStrUTF16:
			return ArrayRIterRect(Start, Length, DimCnt(), *this,
				(UTF16String*)OutBuffer, IIndex, ITER_STR16_Read);
		default:
			throw ErrArray(ERR_READ_INV_SV);
	}
}

void *CdAbstractArray::ReadDataEx(const C_Int32 *Start, const C_Int32 *Length,
	const C_BOOL *const Selection[], void *OutBuffer, C_SVType OutSV)
{
	if (Selection == NULL)
		return ReadData(Start, Length, OutBuffer, OutSV);

	TArrayDim DStart, DLength;
	if (!Start)
	{
		memset(DStart, 0, sizeof(C_Int32)*DimCnt());
		Start = DStart;
	}
	if (!Length)
	{
		GetDim(DLength);
		Length = DLength;
	}

	_CheckRect(Start, Length);
	switch (OutSV)
	{
		case svInt8:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_Int8*)OutBuffer, IIndex, ITER_INT<C_Int8>::ReadEx);
		case svUInt8:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_UInt8*)OutBuffer, IIndex, ITER_INT<C_UInt8>::ReadEx);
		case svInt16:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_Int16*)OutBuffer, IIndex, ITER_INT<C_Int16>::ReadEx);
		case svUInt16:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_UInt16*)OutBuffer, IIndex, ITER_INT<C_UInt16>::ReadEx);
		case svInt32:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_Int32*)OutBuffer, IIndex, ITER_INT<C_Int32>::ReadEx);
		case svUInt32:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_UInt32*)OutBuffer, IIndex, ITER_INT<C_UInt32>::ReadEx);
		case svInt64:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_Int64*)OutBuffer, IIndex, ITER_INT<C_Int64>::ReadEx);
		case svUInt64:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_UInt64*)OutBuffer, IIndex, ITER_INT<C_UInt64>::ReadEx);
		case svFloat32:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_Float32*)OutBuffer, IIndex, ITER_FLOAT<C_Float32>::ReadEx);
		case svFloat64:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(C_Float64*)OutBuffer, IIndex, ITER_FLOAT<C_Float64>::ReadEx);
		case svStrUTF8:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(UTF8String*)OutBuffer, IIndex, ITER_STR8_ReadEx);
		case svStrUTF16:
			return ArrayRIterRectEx(Start, Length, Selection, DimCnt(), *this,
				(UTF16String*)OutBuffer, IIndex, ITER_STR16_ReadEx);
		default:
			throw ErrArray(ERR_READEX_INV_SV);
	}
}

const void *CdAbstractArray::WriteData(const C_Int32 *Start,
	const C_Int32 *Length, const void *InBuffer, C_SVType InSV)
{
	TArrayDim DStart, DLength;
	if (!Start)
	{
		memset(DStart, 0, sizeof(C_Int32)*DimCnt());
		Start = DStart;
	}
	if (!Length)
	{
		GetDim(DLength);
		Length = DLength;
	}

	_CheckRect(Start, Length);
	switch (InSV)
	{
		case svInt8:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_Int8*)InBuffer, IIndex, ITER_INT<C_Int8>::Write);
		case svUInt8:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_UInt8*)InBuffer, IIndex, ITER_INT<C_UInt8>::Write);
		case svInt16:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_Int16*)InBuffer, IIndex, ITER_INT<C_Int16>::Write);
		case svUInt16:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_UInt16*)InBuffer, IIndex, ITER_INT<C_UInt16>::Write);
		case svInt32:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_Int32*)InBuffer, IIndex, ITER_INT<C_Int32>::Write);
		case svUInt32:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_UInt32*)InBuffer, IIndex, ITER_INT<C_UInt32>::Write);
		case svInt64:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_Int64*)InBuffer, IIndex, ITER_INT<C_Int64>::Write);
		case svUInt64:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_UInt64*)InBuffer, IIndex, ITER_INT<C_UInt64>::Write);
		case svFloat32:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_Float32*)InBuffer, IIndex, ITER_FLOAT<C_Float32>::Write);
		case svFloat64:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const C_Float64*)InBuffer, IIndex, ITER_FLOAT<C_Float64>::Write);
		case svStrUTF8:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const UTF8String*)InBuffer, IIndex, ITER_STR8_Write);
		case svStrUTF16:
			return ArrayWIterRect(Start, Length, DimCnt(), *this,
				(const UTF16String*)InBuffer, IIndex, ITER_STR16_Write);
		default:
			throw ErrArray(ERR_WRITE_INV_SV);
	}
}

void CdAbstractArray::AppendIter(CdIterator &I, C_Int64 Count)
{
	#define ITER_APPEND(TYPE, SV) \
		{ \
			const ssize_t SIZE = COREARRAY_STREAM_BUFFER / sizeof(TYPE); \
			TYPE Buffer[SIZE]; \
			while (Count > 0) \
			{ \
				ssize_t n = (Count <= SIZE) ? Count : SIZE; \
				I.ReadData(Buffer, n, SV); \
				this->Append(Buffer, n, SV); \
				Count -= n; \
			} \
			break; \
		}

	switch (SVType())
	{
		case svInt8:
			ITER_APPEND(C_Int8, svInt8);
		case svUInt8:
			ITER_APPEND(C_UInt8, svUInt8);
		case svInt16:
			ITER_APPEND(C_Int16, svInt16);
		case svUInt16:
			ITER_APPEND(C_UInt16, svUInt16);
		case svInt32:
			ITER_APPEND(C_Int32, svInt32);
		case svUInt32:
			ITER_APPEND(C_UInt32, svUInt32);
		case svInt64: case svCustomInt:
			ITER_APPEND(C_Int64, svInt64);
		case svUInt64: case svCustomUInt:
			ITER_APPEND(C_UInt64, svUInt64);
		case svFloat32:
			ITER_APPEND(C_Float32, svFloat32);
		case svFloat64: case svCustomFloat:
			ITER_APPEND(C_Float64, svFloat64);
		case svStrUTF8:
			ITER_APPEND(UTF8String, svStrUTF8);
		case svStrUTF16: case svCustomStr:
			ITER_APPEND(UTF16String, svStrUTF16);
		default:
			throw ErrContainer(ERR_SVTYPE);
	}

	#undef ITER_APPEND
}

void CdAbstractArray::_CheckRect(const C_Int32 Start[],
	const C_Int32 Length[]) const
{
	if ((Start==NULL) || (Length==NULL))
		throw ErrArray(ERR_INV_DIM_RECT);
	for (int i=0; i < DimCnt(); i++)
	{
		if ((*Start < 0) || (*Length < 0) || ((*Start + *Length)>GetDLen(i)))
			throw ErrArray(ERR_INV_DIM_RECT);
		Start ++; Length ++;
	}
}

void CdAbstractArray::_AssignToDim(CdAbstractArray &Dest) const
{
	TArrayDim dims;
	GetDim(dims);
	if (DimCnt() > 0) dims[0] = 0;
	Dest.ResetDim(dims, DimCnt());
}

void CdAbstractArray::IIndex(CdAbstractArray &Obj, CdIterator &I,
	const C_Int32 DimI[])
{
	I = Obj.Iterator(DimI);
}


// fill selection, return true if it is a block
static bool fill_selection(C_Int32 DimSize, const C_BOOL Selection[],
	C_Int32 &OutStart, C_Int32 &OutCnt, C_Int32 &OutCntValid)
{
	if (Selection)
	{
		// find the first
		const C_BOOL *s = Selection;
		OutStart = 0;
		for (C_Int32 D = DimSize; D > 0; D--)
		{
			if (*s) break;
			s ++; OutStart ++;
		}
		if (OutStart >= DimSize)
		{
			OutStart = 0; OutCnt = 0; OutCntValid = 0;
			return true;
		} 

		// find the last
		s = Selection + DimSize - 1;
		C_Int32 _st = DimSize - 1;
		for (C_Int32 D = DimSize; D > 0; D--)
		{
			if (*s) break;
			s --; _st --;
		}

		// the block size
		OutCnt = _st - OutStart + 1;
		OutCntValid = 0;
		bool rv = true;

		s = &Selection[OutStart];
		for (C_Int32 i=0; i < OutCnt; i++)
		{
			if (*s)
				OutCntValid ++;
			else
				rv = false;
			s ++;
		}

		return rv;

	} else {
		OutStart = 0;
		OutCnt = DimSize;
		OutCntValid = DimSize;
		return true;
	}
}

void CdAbstractArray::GetInfoSelection(const C_BOOL *const Selection[],
	C_Int32 OutStart[], C_Int32 OutBlockLen[], C_Int32 OutValidCnt[])
{
	// no need a memory buffer
	if (Selection)
	{
		// with selection
		for (int i=0; i < DimCnt(); i++)
		{
			C_Int32 S, L, C;
			fill_selection(GetDLen(i), Selection[i], S, L, C);
			if (OutStart) OutStart[i] = S;
			if (OutBlockLen) OutBlockLen[i] = L;
			if (OutValidCnt) OutValidCnt[i] = C;
		}
	} else {
		// no selection, using all data
		for (int i=0; i < DimCnt(); i++)
		{
			if (OutStart) OutStart[i] = 0;
			C_Int32 L = GetDLen(i);
			if (OutValidCnt) OutValidCnt[i] = L;
			if (OutBlockLen) OutBlockLen[i] = L;
		}
	}
}

void CdAbstractArray::GetInfoSelection(const C_Int32 Start[],
	const C_Int32 Length[], const C_BOOL *const Selection[],
	C_Int32 OutStart[], C_Int32 OutBlockLen[], C_Int32 OutValidCnt[])
{
	// no need a memory buffer
	if (Selection)
	{
		// with selection
		for (int i=0; i < DimCnt(); i++)
		{
			C_Int32 S, L, C;
			fill_selection(Length[i], Selection[i], S, L, C);
			if (OutStart) OutStart[i] = Start[i]+S;
			if (OutBlockLen) OutBlockLen[i] = L;
			if (OutValidCnt) OutValidCnt[i] = C;
		}
	} else {
		// no selection, using all data
		for (int i=0; i < DimCnt(); i++)
		{
			if (OutStart) OutStart[i] = Start[i];
			if (OutBlockLen) OutBlockLen[i] = Length[i];
			if (OutValidCnt) OutValidCnt[i] = Length[i];
		}
	}
}



// =====================================================================
// CdAllocArray
// =====================================================================

static const char *VAR_DATA = "DATA";
static const char *VAR_DCNT = "DCNT";
static const char *VAR_DIM  = "DIM";

static const char *ERR_ELM_SIZE      = "%s: Invalid ElmSize (%d).";
static const char *ERR_INV_DIM_CNT   = "%s: Invalid number of dimensions (%d).";
static const char *ERR_INV_DIMLEN    = "%s: Invalid length of the %d dimension (%d).";
static const char *ERR_INV_DIM_INDEX = "%s: Invalid index of dimentions (%d).";
static const char *ERR_DIM_INDEX     = "Invalid dimension index.";
static const char *ERR_DIM_INDEX_VAL = "Invalid %d-th dimension size: %d.";
static const char *ERR_APPEND_SV     = "Invalid 'InSV' in 'CdAllocArray::Append'.";
static const char *ERR_APPEND_LEN    =
	"Too many elements to append: the length of the dimension along which data are appended should not be greater than %d.";
static const char *ERR_APPEND_DIM    =
	"No data can be appended, since the length of another dimension is zero.";
static const char *ERR_SETDLEN_VARLEN =
	"Only the dimension along which data are appended can be resized, since the elements are of variable length.";
static const char *ERR_PACKED_MODE   = "Invalid packed/compression method '%s'.";
static const char *ERR_SETELMSIZE    = "CdAllocArray::SetElmSize, Invalid parameter.";
static const char *ERR_TOT_OVERFLOW  = "%s: total element count overflows C_Int64 (dim %d: %d).";

/// Multiply the running C_Int64 `acc` by `dim` (a non-negative C_Int32),
/// throwing ErrArray via the supplied site name if the result would
/// overflow. Caller guarantees `acc >= 0` and `dim >= 0`.
static inline C_Int64 CheckedMulDim(C_Int64 acc, C_Int32 dim,
	const char *site, int dimIdx)
{
	// acc == 0 stays 0; avoids a divide by zero in the overflow check and
	// matches R's view that a zero dimension collapses the product.
	if (acc == 0) return 0;
	if (dim < 0)
		throw ErrArray(ERR_INV_DIMLEN, site, dimIdx, (int)dim);
	// Saturating check: detect overflow before it happens.
	if ((C_UInt64)acc > (C_UInt64)TdTraits<C_Int64>::Max() / (C_UInt64)(dim ? dim : 1))
		throw ErrArray(ERR_TOT_OVERFLOW, site, dimIdx, (int)dim);
	return acc * (C_Int64)dim;
}


CdAllocArray::CdAllocArray(ssize_t vElmSize): CdAbstractArray()
{
	fElmSize = vElmSize;
	if (vElmSize <= 0)
		throw ErrArray(ERR_ELM_SIZE, "CdAllocArray::CdAllocArray", vElmSize);
	fDimension.resize(1);
	fDimension[0].DimElmSize = fElmSize;
	fDimension[0].DimElmCnt = 1;
	fTotalCount = 0;
	vAllocID = 0;
	vAllocStream = NULL;
	vAlloc_Ptr = vCnt_Ptr = 0;
	fNeedUpdate = false;
	fSyncCount = -1;
	fHasTail = false;
}

CdAllocArray::~CdAllocArray()
{
	// CdGDSFile::CloseFile() has done it before to get the error
	try {
		CloseWriter();
		if (fGDSStream) Synchronize();
	} catch (...) { }
}

bool CdAllocArray::Empty()
{
	return (fTotalCount <= 0);
}

C_Int64 CdAllocArray::TotalCount()
{
	return fTotalCount;
}

int CdAllocArray::DimCnt() const
{
	return fDimension.size();
}

void CdAllocArray::GetDim(C_Int32 DimLen[]) const
{
	vector<TDimItem>::const_iterator it;
	for (it=fDimension.begin(); it != fDimension.end();)
	{
		*DimLen = it->DimLen;
		DimLen ++;
		it ++;
	}
}

void CdAllocArray::ResetDim(const C_Int32 DimLen[], int DCnt)
{
	if ((DCnt <= 0) || (DCnt > (int)MAX_ARRAY_DIM))
		throw ErrArray(ERR_INV_DIM_CNT, "CdAllocArray::ResetDim", DCnt);

	for (int i=0; i < DCnt; i++)
	{
		if (DimLen[i] < 0)
		{
			throw ErrArray(ERR_INV_DIMLEN,
				"CdAllocArray::ResetDim", i, DimLen[i]);
		}
	}

	// the total count of DimLen, overflow-checked
	C_Int64 TotCnt = 1;
	for (int i=0; i < DCnt; i++)
		TotCnt = CheckedMulDim(TotCnt, DimLen[i], "CdAllocArray::ResetDim", i);

	// compressed data cannot be changed: fail before anything is modified
	if ((TotCnt != fTotalCount) && fPipeInfo && fAllocator.BufStream() &&
			!fPipeInfo->WriteMode(*fAllocator.BufStream()))
		throw ErrAllocWrite();

	if (TotCnt > fTotalCount)
	{
		if (fHasTail) _RemoveTail();
		CdIterator I = IterEnd();
		fAllocator.SetSize(AllocSize(TotCnt));
		IterInit(I, TotCnt - fTotalCount);
	} else if (TotCnt < fTotalCount)
	{
		CdIterator I = IterBegin();
		IterOffset(I, TotCnt);
		IterDone(I, fTotalCount - TotCnt);
		fAllocator.SetSize(AllocSize(TotCnt));
		fHasTail = false;
	}
	fTotalCount = TotCnt;

	// set fDimension
	_ResetDim(DimLen, DCnt);

	fChanged = true;
	if (fGDSStream) SaveToBlockStream();
}

C_Int32 CdAllocArray::GetDLen(int I) const
{
	if ((I < 0) || (I >= (int)fDimension.size()))
		throw ErrArray(ERR_INV_DIM_INDEX, "CdAllocArray::GetDLen", I);

	return fDimension[I].DimLen;
}

void CdAllocArray::SetDLen(int I, C_Int32 Value)
{
	_CheckSetDLen(I, Value);

	CdIterator it;
	C_Int64 MDimOld, MDimNew, LStep, DCnt, DResid;
	SIZE64 pS, pD;
	TDimItem &pDim = fDimension[I];

	if (pDim.DimLen != Value)
	{
		_CheckWritable();

		C_Int64 S = pDim.DimElmCnt * pDim.DimLen;
		if (fTotalCount > S)
		{
			it.Handler = this;
			it.Ptr = S * fElmSize;
			IterDone(it, fTotalCount - S);
		}

		if (pDim.DimElmSize > 0)
		{
			DCnt = 1;
			for (int i=I-1; i >= 0; i--)
				DCnt *= fDimension[i].DimLen;
			if (DCnt > 0)
			{
				MDimOld = pDim.DimLen * pDim.DimElmSize;
				MDimNew = Value * pDim.DimElmSize;
				if (pDim.DimLen < Value)
				{
					fAllocator.SetSize(DCnt * MDimNew);
					DResid = (Value - pDim.DimLen) * pDim.DimElmCnt;
					pS = (DCnt-1)*MDimOld; pD = (DCnt-1)*MDimNew;
					it.Handler = this;
					while (DCnt > 0)
					{
						fAllocator.Move(pS, pD, MDimOld);
						it.Ptr = pD + MDimOld;
						IterInit(it, DResid);
						pS -= MDimOld; pD -= MDimNew;
						DCnt --;
					}
				} else {
					LStep = MDimOld - MDimNew;
					DResid = (pDim.DimLen - Value) * pDim.DimElmCnt;
					it.Handler = this; it.Ptr = 0;
					pD = pS = 0;
					while (DCnt > 0)
					{
						it.Ptr += MDimNew;
						IterDone(it, DResid);
						it.Ptr += LStep;
						fAllocator.Move(pS, pD, MDimNew);
						pS += MDimOld; pD += MDimNew;
						DCnt --;
                    }
				}
			}
		}
		pDim.DimLen = Value;
		_SetDimAuto(I);

		// Notify32(mcDimLength, DimIndex);
		// Notify(mcDimChanged);

		fChanged = true;
		if (fGDSStream) SaveToBlockStream();
	}
}

C_Int64 CdAllocArray::TotalArrayCount()
{
	TDimItem &R = fDimension[0];
	return R.DimLen * R.DimElmCnt;
}

SIZE64 CdAllocArray::AllocSize(C_Int64 Num)
{
	return fElmSize * Num;
}

CdIterator CdAllocArray::IterBegin()
{
	CdIterator I;
	I.Allocator = &fAllocator;
	I.Ptr = 0;
	I.Handler = this;
	return I;
}

CdIterator CdAllocArray::IterEnd()
{
	CdIterator I;
	I.Allocator = &fAllocator;
	I.Ptr = fTotalCount * fElmSize;
	I.Handler = this;
	return I;
}

CdIterator CdAllocArray::Iterator(const C_Int32 DimIndex[])
{
	_CheckRange(DimIndex);
	CdIterator it;
	it.Allocator = &fAllocator;
	it.Handler = this;
	it.Ptr = _IndexPtr(DimIndex);
	return it;
}

void CdAllocArray::IterOffset(CdIterator &I, SIZE64 val)
{
	I.Ptr += val * fElmSize;
}

void CdAllocArray::IterInit(CdIterator &I, SIZE64 n)
{
	fAllocator.SetPosition(I.Ptr);
	fAllocator.ZeroFill(n * fElmSize);
}

void CdAllocArray::IterDone(CdIterator &I, SIZE64 n)
{
	// do nothing
}

void CdAllocArray::Clear()
{
	// TODO
	if (fPipeInfo == NULL)
	{
		C_Int32 ZERO = 0;
		ResetDim(&ZERO, 1);
	}
}

void CdAllocArray::Synchronize()
{
	CdAbstractArray::Synchronize();

	if (fGDSStream && !fGDSStream->ReadOnly())
	{
		// data may have been written after the last update
		if (fAllocator.BufStream())
			fAllocator.BufStream()->FlushWrite();
		if (fNeedUpdate) UpdateInfo(NULL);
	}
}

void CdAllocArray::SyncWriter()
{
	CdBufStream *Buf = fAllocator.BufStream();
	if (!fPipeInfo || !Buf || !fGDSStream || fGDSStream->ReadOnly()) return;
	if (!fPipeInfo->WriteMode(*Buf)) return;

	Buf->FlushWrite();
	CdRecodeStream *Stream = dynamic_cast<CdRecodeStream*>(Buf->Stream());
	if (!Stream) return;
	Stream->SyncData();

	C_Int64 n = fTotalCount;
	// the last bits, which do not fill a byte, are not in the stream yet
	if (fPipeInfo->Remainder().Size > 0)
		n = Stream->TotalIn() * 8 / BitOf();
	if (n != fSyncCount)
	{
		// the header is updated after the data
		if (_GetStreamPipeInfo(Buf, false))
			_UpdateStreamPipeInfo(*fGDSStream);
		fSyncCount = n;
		_UpdateHeaderDim();
		UpdateInfoExt(NULL);
		fNeedUpdate = false;
	}
}

void CdAllocArray::CloseWriter()
{
	if (fAllocator.BufStream())
	{
		fAllocator.BufStream()->OnFlush.Clear();
		fAllocator.BufStream()->FlushWrite();
		if (fPipeInfo)
		{
			if (fPipeInfo->WriteMode(*fAllocator.BufStream()))
			{
            	fPipeInfo->ClosePipe(*fAllocator.BufStream());
				fSyncCount = -1;
				fNeedUpdate = true;
				UpdateInfo(NULL);

				vAllocStream->AddRef();
				fAllocator.Free();
				vAllocStream->SetPosition(0);
				fAllocator.Initialize(*vAllocStream, true, false);

				if (fPipeInfo)
					fPipeInfo->PushReadPipe(*fAllocator.BufStream());
				vAllocStream->Release();
            }
		} else {
			fNeedUpdate = true;
			Synchronize();
		}
	}
}

/// writes the progress file, and removes it in the destructor -- on both normal
/// completion and if an exception is thrown midway through the copy loop
struct COREARRAY_DLL_LOCAL TRecodeProgress
{
	string FileName;  // the progress file itself
	string GDSName, NodeName;
	time_t Start;
	int LastPercent;
	TRecodeProgress(const string &fn, const string &gds,
		const string &node):
		FileName(fn), GDSName(gds), NodeName(node),
		Start(time(NULL)), LastPercent(-1) {}
	~TRecodeProgress() { remove(FileName.c_str()); }
	void Update(SIZE64 Done, SIZE64 Total)
	{
		// only rewrite when the integer percent changes, so
		// at most ~101 tiny writes happen for a whole array
		int Percent = (Total > 0) ?
			(int)(100.0 * Done / Total) : 100;
		if (Percent == LastPercent) return;
		LastPercent = Percent;
		FILE *F = fopen(FileName.c_str(), "w");
		if (!F) return;
		// estimate the remaining time from the average rate
		char eta[64];
		double Elapsed = difftime(time(NULL), Start);
		if ((Done > 0) && (Done < Total) && (Elapsed > 0))
		{
			long r = (long)(Elapsed *
				(double)(Total - Done) / Done + 0.5);
			snprintf(eta, sizeof(eta), "%ld:%02ld:%02ld",
				r/3600, (r/60)%60, r%60);
		} else
			snprintf(eta, sizeof(eta), "--:--:--");
		fprintf(F, "File: %s\nNode: %s\n"
			"%d%%, %lld/%lld bytes, ETA %s\n",
			GDSName.c_str(), NodeName.c_str(),
			Percent, (long long)Done, (long long)Total, eta);
		fclose(F);
	}
};


/// a view of a stream for a thread, with its own position and buffer
/** All of the views of a stream share the mutex, so the threads can read the
 *  stream at the same time. **/
class COREARRAY_DLL_LOCAL CdSharedStream: public CdStream
{
public:
	CdSharedStream(CdStream &Source, SIZE64 Size, CdThreadMutex &Mutex):
		CdStream(), fSource(Source), fMutex(Mutex), fBuffer(256*1024)
	{
		fSize = Size;
		fPosition = fBufStart = fBufEnd = 0;
	}

	virtual ssize_t Read(void *Buffer, ssize_t Count)
	{
		C_UInt8 *p = (C_UInt8*)Buffer;
		while ((Count > 0) && (fPosition < fSize))
		{
			if ((fPosition < fBufStart) || (fPosition >= fBufEnd))
			{
				TdAutoMutex Auto(&fMutex);
				fSource.SetPosition(fPosition);
				const ssize_t n = fSource.Read(&fBuffer[0], fBuffer.size());
				fBufStart = fBufEnd = fPosition;
				if (n <= 0) break;
				fBufEnd += n;
			}
			ssize_t n = fBufEnd - fPosition;
			if (n > Count) n = Count;
			memcpy(p, &fBuffer[fPosition - fBufStart], n);
			p += n; fPosition += n; Count -= n;
		}
		return p - (C_UInt8*)Buffer;
	}

	virtual ssize_t Write(const void *Buffer, ssize_t Count)
	{
		throw ErrStream("CdSharedStream is read-only.");
	}

	virtual SIZE64 Seek(SIZE64 Offset, TdSysSeekOrg Origin)
	{
		if (Origin == soCurrent)
			Offset += fPosition;
		else if (Origin == soEnd)
			Offset += fSize;
		if ((Offset < 0) || (Offset > fSize))
			throw ErrStream("CdSharedStream: invalid position.");
		return (fPosition = Offset);
	}

	virtual SIZE64 GetSize() { return fSize; }

	virtual void SetSize(SIZE64 NewSize)
	{
		throw ErrStream("CdSharedStream is read-only.");
	}

private:
	CdStream &fSource;
	CdThreadMutex &fMutex;
	vector<C_UInt8> fBuffer;  ///< the data in [fBufStart, fBufEnd)
	SIZE64 fSize, fPosition, fBufStart, fBufEnd;
};


/// decompresses and compresses the data with multiple threads
/** The uncompressed data are divided into segments evenly. Each thread takes
 *  the next segment, and compresses it into its own temporary file. Then the
 *  compressed blocks are copied in the order of segments. **/
class COREARRAY_DLL_LOCAL CdParRecode
{
public:
	/// OldPipe is NULL if the data in Source are not compressed
	CdParRecode(CdStream &Source, CdPipeMgrItem *OldPipe, CdPipeMgrItem &NewPipe,
		SIZE64 TotalSize, int nSegment, int nThread, const string &GDSName,
		const string &NodeName): fSource(Source), fOldPipe(OldPipe),
		fNewPipe(NewPipe), fSegment(nSegment)
	{
		fSourceSize = Source.GetSize();
		fTotalSize = TotalSize;
		// a multiple of 16 bytes is better for compressing numbers
		fSegSize = (TotalSize / nSegment) & ~SIZE64(15);
		fNext = 0; fDone = 0;
		// the temporary files are created in the main thread
		if (nThread > nSegment) nThread = nSegment;
		fTemp.List.reserve(nThread);
		for (int i=0; i < nThread; i++)
		{
			fTemp.List.push_back(new CdTempStream);
			fTemp.List.back()->AddRef();
		}
		fProgress.reset(new TRecodeProgress(fTemp.List[0]->FileName() +
			".progress.txt", GDSName, NodeName));
		fProgress->Update(0, fTotalSize);
	}

	/// compress all of the segments
	void Compress()
	{
		Parallel::CParallelBase threads(fTemp.List.size());
		threads.RunThreads(ThreadProc, this);
	}

	/// save the compressed data to Dest
	void Save(CdStream &Dest)
	{
		Dest.SetPosition(0);
		TdAutoRef<CdBufStream> Output(new CdBufStream(&Dest));
		fNewPipe.PushWritePipe(*Output);
		for (size_t i=0; i < fSegment.size(); i++)
		{
			CdTempStream *s = fTemp.List[fSegment[i].Thread];
			s->SetPosition(fSegment[i].Start);
			TdAutoRef<CdBufStream> Input(new CdBufStream(s));
			fNewPipe.PushReadPipe(*Input);
			// copy the compressed blocks without decompressing them
			Output->Stream()->CopyFrom(*Input->Stream(), 0, SegLength(i));
		}
		Output->FlushWrite();
		fNewPipe.ClosePipe(*Output);
		fNewPipe.GetStreamInfo(Output.get());
	}

	/// return the number of segments, or 1 if one thread should be used
	/** It depends on the data only, so the compressed data do not depend on
	 *  the number of threads if there is more than one. **/
	static int NumSegment(CdPipeMgrItem *OldPipe, CdPipeMgrItem *NewPipe,
		SIZE64 TotalSize)
	{
		if (!NewPipe || !IsRandomAccess(*NewPipe)) return 1;
		if (OldPipe && !IsRandomAccess(*OldPipe)) return 1;
		// e.g., "LZMA_RA.ultra:4M", or "ZIP_RA" with the default block size
		const string s = NewPipe->CoderParam();
		// each thread would need more than 5GB
		if (s.find("ultra") != string::npos) return 1;
		SIZE64 BlockSize = 256*1024;
		const size_t p = s.find(':');
		if (p != string::npos)
		{
			BlockSize = atoi(s.c_str() + p + 1);
			BlockSize *= (s[s.size()-1] == 'M') ? 1024*1024 : 1024;
		}
		// a segment has several compressed blocks, since the last one is short
		SIZE64 MinSize = 4*1024*1024;
		if (MinSize < 16*BlockSize) MinSize = 16*BlockSize;
		const SIZE64 n = TotalSize / MinSize;
		return (n > 64) ? 64 : ((n > 1) ? n : 1);
	}

private:
	/// a compressed segment in the temporary file of a thread
	struct TSegment
	{
		int Thread;
		SIZE64 Start;
	};
	/// the temporary files, which are removed in the destructor
	struct TTempFile
	{
		vector<CdTempStream*> List;
		~TTempFile()
			{ for (size_t i=0; i < List.size(); i++) List[i]->Release(); }
	};

	CdStream &fSource;
	SIZE64 fSourceSize;
	CdPipeMgrItem *fOldPipe, &fNewPipe;
	SIZE64 fTotalSize;  ///< the size of uncompressed data
	SIZE64 fSegSize;    ///< the size of a segment, except the last one
	vector<TSegment> fSegment;
	TTempFile fTemp;    ///< a temporary file for each thread
	unique_ptr<TRecodeProgress> fProgress;
	size_t fNext;       ///< the next segment
	SIZE64 fDone;       ///< the size of data which have been compressed
	CdThreadMutex fMutex;        ///< for fNext, fDone and fProgress
	CdThreadMutex fSourceMutex;  ///< for reading fSource

	/// the uncompressed size of the i-th segment
	SIZE64 SegLength(size_t i) const
	{
		return (i+1 < fSegment.size()) ? fSegSize : (fTotalSize - fSegSize*i);
	}

	/// whether the compressed blocks are independent
	static bool IsRandomAccess(const CdPipeMgrItem &Pipe)
	{
		const string s = Pipe.Coder();
		return (s.size() > 3) && (s.compare(s.size()-3, 3, "_ra") == 0);
	}

	/// compress the segments until there is no more
	void Run(int Thread)
	{
		TdAutoRef<CdBufStream> Input(new CdBufStream(
			new CdSharedStream(fSource, fSourceSize, fSourceMutex)));
		if (fOldPipe) fOldPipe->PushReadPipe(*Input);
		CdTempStream *Temp = fTemp.List[Thread];
		vector<C_UInt8> Buffer(COREARRAY_STREAM_BUFFER);
		while (true)
		{
			size_t i;
			{
				TdAutoMutex Auto(&fMutex);
				if (fNext >= fSegment.size()) break;
				i = fNext ++;
			}
			fSegment[i].Thread = Thread;
			fSegment[i].Start = Temp->GetSize();
			Temp->SetPosition(fSegment[i].Start);

			unique_ptr<CdPipeMgrItem> Pipe(fNewPipe.New());
			TdAutoRef<CdBufStream> Output(new CdBufStream(Temp));
			Pipe->PushWritePipe(*Output);
			Input->SetPosition(fSegSize * i);
			for (SIZE64 Count=SegLength(i); Count > 0; )
			{
				const ssize_t N = (Count >= (SIZE64)Buffer.size()) ?
					(ssize_t)Buffer.size() : (ssize_t)Count;
				Input->ReadData(&Buffer[0], N);
				Output->WriteData(&Buffer[0], N);
				Count -= N;
				TdAutoMutex Auto(&fMutex);
				fDone += N;
				fProgress->Update(fDone, fTotalSize);
			}
			Output->FlushWrite();
			Pipe->ClosePipe(*Output);
		}
	}

	static void ThreadProc(CdThread *, int Index, void *Param)
	{
		CdParRecode &Obj = *(CdParRecode*)Param;
		try {
			Obj.Run(Index);
		}
		catch (...) {
			// the other threads stop after the current segments
			TdAutoMutex Auto(&Obj.fMutex);
			Obj.fNext = Obj.fSegment.size();
			throw;
		}
	}

	// not copyable
	CdParRecode(const CdParRecode &);
	CdParRecode &operator= (const CdParRecode &);
};

void CdAllocArray::SetPackedMode(const char *Mode)
{
	SetPackedMode(Mode, 1);
}

void CdAllocArray::SetPackedMode(const char *Mode, int nThread)
{
	_CheckWritable();

	if (fPipeInfo ? (!fPipeInfo->Equal(Mode)) : true)
	{
		// the current method is replaced after the data are converted, so the
		// node is not changed if there is an error
		CdPipeMgrItem *NewPipe = dStreamPipeMgr.Match(*this, Mode);
		if ((NewPipe==NULL) && (strcmp(Mode, "")!=0))
			throw ErrArray(ERR_PACKED_MODE, Mode);
		unique_ptr<CdPipeMgrItem> NewPipeOwner(NewPipe);

		if ((fTotalCount>0) && (vAllocStream!=NULL) && (fGDSStream!=NULL))
		{
			// finish writing the compressed data, otherwise not readable
			if (fPipeInfo) CloseWriter();
			Synchronize();
			// Synchronize() may have nothing to update, but the data still in
			// the buffer have to be written now: 'fAllocator' is replaced
			// below, which would write them over the new data
			if (fAllocator.BufStream()) fAllocator.BufStream()->FlushWrite();

			const SIZE64 TotalSize = AllocSize(fTotalCount);

			// the GDS file name and the full node name go into the progress
			// file too, so that the user can tell which array is being
			// recompressed; CdGDSObj::Name() throws when the object is not in
			// a folder, hence the guard
			string GDSName, NodeName;
			try {
				CdGDSFile *File = GDSFile();
				if (File) GDSName = File->FileName();
				NodeName = FullName();
			} catch (...) {
				// no name available, the progress lines stay empty
			}

			const int nSegment = (nThread > 1) ?
				CdParRecode::NumSegment(fPipeInfo, NewPipe, TotalSize) : 1;
			if (nSegment > 1)
			{
				CdParRecode Recode(*vAllocStream, fPipeInfo, *NewPipe,
					TotalSize, nSegment, nThread, GDSName, NodeName);
				Recode.Compress();
				// copy
				vAllocStream->SetPosition(0);
				vAllocStream->SetSizeOnly(0);
				Recode.Save(*vAllocStream);
			} else {
				// automatically release the temporary stream
				CdTempStream *TmpStream = new CdTempStream;
				TdAutoRef<CdBufStream> Output(new CdBufStream(TmpStream));
				if (NewPipe)
					NewPipe->PushWritePipe(*Output);

				// Copy the data through the (de)compression pipe. Instead of a
				// single CdAllocator::CopyTo() call, the copy is done chunk by
				// chunk here so that the progress (percentage, bytes and an
				// estimated time to completion) can be written to a text file
				// (the temporary file name + ".progress.txt") next to the
				// temporary file, letting the user monitor how much is left.
				{
					TRecodeProgress Progress(TmpStream->FileName() +
						".progress.txt", GDSName, NodeName);

					C_UInt8 Buffer[COREARRAY_STREAM_BUFFER];
					SIZE64 Done = 0, Count = TotalSize;
					fAllocator.SetPosition(0);
					Progress.Update(0, TotalSize);
					while (Count > 0)
					{
						ssize_t N = (Count >= (SIZE64)sizeof(Buffer)) ?
							(ssize_t)sizeof(Buffer) : (ssize_t)Count;
						fAllocator.ReadData(Buffer, N);
						Output->WriteData(Buffer, N);
						Count -= N; Done += N;
						Progress.Update(Done, TotalSize);
					}
					// the 'Progress' destructor removes the progress file here
				}

				Output.get()->FlushWrite();
				if (NewPipe)
				{
					NewPipe->ClosePipe(*Output);
					NewPipe->GetStreamInfo(Output.get());
				}

				// copy
				vAllocStream->SetPosition(0);
				vAllocStream->SetSizeOnly(0);
				vAllocStream->CopyFrom(*TmpStream, 0, -1);
			}

			if (fPipeInfo) delete fPipeInfo;
			fPipeInfo = NewPipeOwner.release();

			vAllocStream->SetPosition(0);
			if (fPipeInfo)
			{
				// compressed, no writing
				fAllocator.Initialize(*vAllocStream, true, false);
				fPipeInfo->PushReadPipe(*fAllocator.BufStream());
			} else {
				// raw data, allow writing
				fAllocator.Initialize(*vAllocStream, true, true);
			}

			// save, since PipeInfo has been changed.
			SaveToBlockStream();
		} else {
			if (fPipeInfo || NewPipe)
			{
				fSyncCount = -1;
				if (fHasTail) { TrimTail(); fHasTail = false; }
				// no element is stored, but the stream may still hold the
				// header of the previous method: start it afresh; the
				// allocator is released while the previous pipe still
				// exists, since closing its encoder uses the pipe
				if (vAllocStream != NULL)
				{
					vAllocStream->AddRef();
					fAllocator.Free();
					vAllocStream->SetSize(0);
					vAllocStream->SetPosition(0);
				}
				if (fPipeInfo) delete fPipeInfo;
				fPipeInfo = NewPipeOwner.release();
				if (vAllocStream != NULL)
				{
					if (fPipeInfo)
					{
						fAllocator.Initialize(*vAllocStream, false, true);
						fPipeInfo->PushWritePipe(*fAllocator.BufStream());
					} else
						fAllocator.Initialize(*vAllocStream, true, true);
					vAllocStream->Release();
				}
				// the node header names the method used to read the data
				if (fGDSStream) SaveToBlockStream();
			}
		}
	}
}

const void *CdAllocArray::Append(const void *Buffer, ssize_t Cnt, C_SVType InSV)
{
	if (Cnt <= 0) return Buffer;
	if (!COREARRAY_SV_VALID(InSV)) throw ErrArray(ERR_APPEND_SV);
	_CheckAppend(Cnt);

	// writing
	_SetLargeBuffer();
	fAllocator.SetPosition(fTotalCount*fElmSize);

	size_t size = Cnt*fElmSize;
	fAllocator.WriteData(Buffer, Cnt*fElmSize);
	Buffer = (const char*)Buffer + size;
	
	// check
	TDimItem &R = fDimension.front();
	fTotalCount += Cnt;
	if (fTotalCount >= R.DimElmCnt*(R.DimLen+1))
	{
		R.DimLen = fTotalCount / R.DimElmCnt;
		_SetFlushEvent();
		fNeedUpdate = true;
	}
	return Buffer;
}

void CdAllocArray::AppendIter(CdIterator &I, C_Int64 Count)
{
	_CheckAppend(Count);
	if (Count >= 65536)
	{
		// a container cannot be both ends of a stream copy
		if ((typeid(*this) == typeid(*I.Handler)) && this->IsPrimitive() &&
			(I.Handler != this))
		{
			if (fAllocator.BufStream())
			{
				CdAllocArray *Src = (CdAllocArray *)I.Handler;
				Src->fAllocator.BufStream()->FlushWrite();
				// append at the end, wherever a read has left the position
				fAllocator.SetPosition(fTotalCount*fElmSize);
				fAllocator.BufStream()->CopyFrom(
					*(Src->fAllocator.BufStream()->Stream()),
					I.Ptr, Count*fElmSize);

				// check
				TDimItem &R = fDimension.front();
				fTotalCount += Count;
				if (fTotalCount >= R.DimElmCnt*(R.DimLen+1))
				{
					R.DimLen = fTotalCount / R.DimElmCnt;
					fNeedUpdate = true;
				}

				return;
			}
		}
	}
	CdAbstractArray::AppendIter(I, Count);
}

void CdAllocArray::Caching()
{
	if (vAllocStream)
	{
		C_UInt8 Buffer[STREAM_BUFFER_SIZE];

		SIZE64 SavePos = vAllocStream->Position();
		vAllocStream->SetPosition(0);
		SIZE64 p=0, size=vAllocStream->GetSize();

		while (p < size)
		{
			SIZE64 L = size - p;
			if (L > STREAM_BUFFER_SIZE)
				L = STREAM_BUFFER_SIZE;
			vAllocStream->ReadData(Buffer, L);
			p += L;
		}

		vAllocStream->SetPosition(SavePos);
	}

	if (Allocator().BufStream())
	{
		CdStream *s = Allocator().BufStream()->Stream();
		if (dynamic_cast<CdZDecoder_RA*>(s))
		{
			dynamic_cast<CdZDecoder_RA*>(s)->GetUpdated();
	#ifndef COREARRAY_NO_LZ4
		} else if (dynamic_cast<CdLZ4Decoder_RA*>(s))
		{
			dynamic_cast<CdLZ4Decoder_RA*>(s)->GetUpdated();
	#endif
	#ifndef COREARRAY_NO_LZMA
		} else if (dynamic_cast<CdXZDecoder_RA*>(s))
		{
			dynamic_cast<CdXZDecoder_RA*>(s)->GetUpdated();
	#endif
		}
	}
}

SIZE64 CdAllocArray::GDSStreamSize()
{
	vector<CdStream*> ss;
	GetOwnBlockStream(ss);
	SIZE64 rv;
	if (!ss.empty())
	{
		rv = 0;
		for (size_t i=0; i < ss.size(); i++)
			rv += ss[i]->GetSize();
	} else {
		rv = -1;
	}
	return rv;
}

void CdAllocArray::GetOwnBlockStream(vector<const CdBlockStream*> &Out) const
{
	Out.clear();
	if (vAllocStream) Out.push_back(vAllocStream);
}

void CdAllocArray::GetOwnBlockStream(vector<CdStream*> &Out)
{
	Out.clear();
	if (vAllocStream) Out.push_back(vAllocStream);
}

void CdAllocArray::_CheckRange(const C_Int32 DimI[])
{
	vector<TDimItem>::iterator it;
	for (it=fDimension.begin(); it != fDimension.end(); it++, DimI++)
	{
		if ((DimI[0] < 0) || (DimI[0] > it->DimLen))
			throw ErrArray(ERR_DIM_INDEX);
	}
}

void CdAllocArray::_CheckRect(const C_Int32 *Start, const C_Int32 *Length)
{
	if ((Start==NULL) || (Length==NULL))
		throw ErrArray(ERR_INV_DIM_RECT);
	vector<TDimItem>::iterator it;
	for (it=fDimension.begin(); it != fDimension.end(); it++)
	{
		if ((Start[0]<0) || (Length[0]<0) || (Start[0]+Length[0] > it->DimLen))
			throw ErrArray(ERR_INV_DIM_RECT);
		++Start; ++Length;
	}
}

void CdAllocArray::_CheckSetDLen(int I, C_Int32 Value)
{
	if ((I < 0) || (I >= (int)fDimension.size()))
		throw ErrArray(ERR_INV_DIM_INDEX, "CdAllocArray::SetDLen", I);
	if (Value < 0)
		throw ErrArray(ERR_DIM_INDEX_VAL, I, Value);
	if ((Value == 0) && (I > 0))
		throw ErrArray(ERR_DIM_INDEX_VAL, I, Value);
}

void CdAllocArray::_SetDLenVarLen(int I, C_Int32 Value)
{
	_CheckSetDLen(I, Value);
	if (fDimension[I].DimLen == Value) return;
	if ((I > 0) && (fTotalCount > 0))
		throw ErrArray(ERR_SETDLEN_VARLEN);
	TArrayDim D;
	GetDim(D);
	D[I] = Value;
	ResetDim(D, DimCnt());
}

void CdAllocArray::_CheckAppendLen(C_Int64 Cnt) const
{
	// the length of each dimension is a 32-bit integer in memory and in file
	const C_Int32 MaxLen = TdTraits<C_Int32>::Max();
	const SIZE64 n = fDimension.front().DimElmCnt;
	if ((n > 0) && ((fTotalCount + Cnt) / n > MaxLen))
		throw ErrArray(ERR_APPEND_LEN, (int)MaxLen);
}

void CdAllocArray::_PrepareAppend()
{
	// the length of the growing dimension would be undefined
	if (fDimension.front().DimElmCnt <= 0)
		throw ErrArray(ERR_APPEND_DIM);
	// compressed data cannot be changed
	if (fPipeInfo && fAllocator.BufStream() &&
			!fPipeInfo->WriteMode(*fAllocator.BufStream()))
		throw ErrAllocWrite();
	if (fHasTail) _RemoveTail();
}

void CdAllocArray::_RemoveTail()
{
	// only raw data can be cut
	if (fPipeInfo || fGDSStream->ReadOnly()) return;
	const SIZE64 n = TrimTail();
	fHasTail = false;
	if (fAllocator.GetSize() > n) fAllocator.SetSize(n);
}

SIZE64 CdAllocArray::_IndexPtr(const C_Int32 DimI[])
{
	vector<TDimItem>::const_iterator it;
	SIZE64 rv = 0;
	for (it=fDimension.begin(); it != fDimension.end(); it++)
	{
		rv += DimI[0] * (it->DimElmSize);
		DimI ++;
	}
	return rv;
}

void CdAllocArray::_ResetDim(const C_Int32 DimLen[], int DCnt)
{
	fDimension.resize(DCnt);
	// Accumulate the total element count with overflow detection; a
	// crafted .gds file can otherwise advertise dims whose product wraps
	// C_Int64 and leaves `fTotalCount` misrepresenting the real size.
	C_Int64 TotCnt = 1;
	for (int i=DCnt-1; i >= 0; i--)
	{
		TDimItem &D = fDimension[i];
		D.DimLen = DimLen[i];
		D.DimElmSize = TotCnt * fElmSize;
		D.DimElmCnt = TotCnt;
		TotCnt = CheckedMulDim(TotCnt, D.DimLen, "CdAllocArray::_ResetDim", i);
	}
	fTotalCount = TotCnt;
}

void CdAllocArray::Loading(CdReader &Reader, TdVersion Version)
{
	CdAbstractArray::Loading(Reader, Version);

	// dimension
	C_UInt16 DCnt = 0;
	Reader[VAR_DCNT] >> DCnt;
	TArrayDim DimBuf;
	Reader[VAR_DIM].GetAutoArray(DimBuf, DCnt);
	_ResetDim(DimBuf, DCnt);

	if (fGDSStream ? fGDSStream->ReadOnly() : true)
		vCnt_Ptr = 0;
	else if (DCnt > 0)
		vCnt_Ptr = Reader.PropPosition(VAR_DIM);
	else
		vCnt_Ptr = 0;

	// load the content
	if (fGDSStream)
	{
		Reader[VAR_DATA] >> vAllocID;
		vAlloc_Ptr = Reader.PropPosition(VAR_DATA);
		vAllocStream = fGDSStream->Collection()[vAllocID];
		vAllocStream->SetPosition(0);
		// compressed data can only be read through the decoder
		fAllocator.Initialize(*vAllocStream, true,
			!fGDSStream->ReadOnly() && !fPipeInfo);
		if (fPipeInfo)
		{
			// if the data cannot be decoded, the node is still loaded, and
			// reading the data gives the error
			try {
				fPipeInfo->PushReadPipe(*fAllocator.BufStream());
			} catch (exception &E) {
				fAllocator.BufStream()->PushPipe(new CdErrorStreamPipe(E.what()));
			}
		}
	}

	fChanged = fNeedUpdate = false;
}

void CdAllocArray::Saving(CdWriter &Writer)
{
	CdAbstractArray::Saving(Writer);

	// save dimension
	TArrayDim DBuf;
	C_UInt16 D = fDimension.size();
	Writer[VAR_DCNT] << D;
	_GetHeaderDim(DBuf);
	Writer[VAR_DIM].NewAutoArray(DBuf, D);
	vCnt_Ptr = Writer.PropPosition(VAR_DIM);

	// save data
	if (fGDSStream != NULL)
	{
		if (vAllocStream == NULL)
		{
			vAllocStream = fGDSStream->Collection().NewBlockStream();
			fAllocator.Initialize(*vAllocStream, true, true);
			if (fPipeInfo)
				fPipeInfo->PushWritePipe(*fAllocator.BufStream());
		}
		TdGDSBlockID Entry = vAllocStream->ID();
		Writer[VAR_DATA] << Entry;
		vAlloc_Ptr = Writer.PropPosition(VAR_DATA);
	}
}

void CdAllocArray::GetPipeInfo()
{
	// the header keeps the sizes of the data saved by SyncWriter()
	if (fAllocator.BufStream() && (fSyncCount < 0))
	{
		if (_GetStreamPipeInfo(fAllocator.BufStream(), false))
			fNeedUpdate = true;
	}
}

void CdAllocArray::_GetHeaderDim(C_Int32 DimLen[]) const
{
	GetDim(DimLen);
	if ((fSyncCount >= 0) && (fDimension[0].DimElmCnt > 0))
		DimLen[0] = fSyncCount / fDimension[0].DimElmCnt;
}

void CdAllocArray::UpdateInfo(CdBufStream *Sender)
{
	// after SyncWriter(), the header is not changed until it is called again or
	// the writing ends; otherwise it would describe data not readable yet
	if (fNeedUpdate && (fSyncCount < 0))
	{
		// update pipe information
		if (fPipeInfo)
		{
			if (_GetStreamPipeInfo(fAllocator.BufStream(), false))
				_UpdateStreamPipeInfo(*fGDSStream);
        }
		// update dimension
		_UpdateHeaderDim();
		// call external function
		UpdateInfoExt(Sender);

		fNeedUpdate = false;
	}

	// clear the event, because
	//   fAllocator.BufStream()->OnFlush.Set(this, &CdAllocArray::UpdateInfo)
	if (fAllocator.BufStream())
		fAllocator.BufStream()->OnFlush.Clear();
}

void CdAllocArray::_UpdateHeaderDim()
{
	if (vCnt_Ptr != 0)
	{
		TArrayDim DBuf;
		_GetHeaderDim(DBuf);
		BYTE_LE<CdStream> W(fGDSStream);
		W.SetPosition(vCnt_Ptr);
		W.W(DBuf, fDimension.size());
	}
}

void CdAllocArray::UpdateInfoExt(CdBufStream *Sender)
{ }

void CdAllocArray::SetElmSize(ssize_t NewSize)
{
	if (NewSize <= 0)
		throw ErrArray(ERR_SETELMSIZE);

	if (fElmSize != NewSize)
	{
		if (fTotalCount > 0)
		{
			SIZE64 pS, pD;
			if (NewSize > fElmSize)
			{
				pS = fElmSize * fTotalCount;
				pD = NewSize * fTotalCount;
				fAllocator.SetSize(pD);
				ssize_t Lx = NewSize - fElmSize;
				for (C_Int64 n=fTotalCount; n > 0; n--)
				{
					pS -= fElmSize; pD -= NewSize;

					fAllocator.Move(pS, pD, fElmSize);

					fAllocator.SetPosition(pD+fElmSize);
					fAllocator.ZeroFill(Lx);
				}
			} else {
				pS = pD = 0;
				for (C_Int64 n=fTotalCount; n > 0; n--)
				{
					pS += fElmSize; pD += NewSize;
					fAllocator.Move(pS, pD, NewSize);
				}
			}
		}
		fElmSize = NewSize;

		SIZE64 TotCnt = 1;
		for (int i=fDimension.size()-1; i >= 0; i--)
		{
			TDimItem &D = fDimension[i];
			D.DimElmSize = TotCnt * fElmSize;
			D.DimElmCnt = TotCnt;
			TotCnt *= D.DimLen;
		}

		fNeedUpdate = true;
	}
}

void CdAllocArray::_SetDimAuto(int DimIndex)
{
	vector<TDimItem>::iterator it = fDimension.begin() + DimIndex;
	SIZE64 LSize = it->DimElmSize;
	C_Int64 LCnt = it->DimElmCnt;
	for (; DimIndex >= 1; DimIndex--)
	{
		LSize = LSize * it->DimLen;
		LCnt = CheckedMulDim(LCnt, it->DimLen, "CdAllocArray::_SetDimAuto", DimIndex);
		it--;
		it->DimElmSize = LSize;
		it->DimElmCnt = LCnt;
	}
	fTotalCount = CheckedMulDim(LCnt, it->DimLen, "CdAllocArray::_SetDimAuto", 0);
	fNeedUpdate = true;
}

void CdAllocArray::_SetSmallBuffer()
{
	if (fAllocator.BufStream())
	{
		if (fAllocator.BufStream()->BufSize() != STREAM_BUFFER_SMALL_SIZE)
		{
			fAllocator.BufStream()->SetBufSize(STREAM_BUFFER_SMALL_SIZE);
		}
	}
}

void CdAllocArray::_SetLargeBuffer()
{
	if (fAllocator.BufStream())
	{
		if (fAllocator.BufStream()->BufSize() != STREAM_BUFFER_LARGE_SIZE)
		{
			fAllocator.BufStream()->SetBufSize(STREAM_BUFFER_LARGE_SIZE);
		}
	}
}

void CdAllocArray::_SetFlushEvent()
{
	fAllocator.BufStream()->OnFlush.Set(this, &CdAllocArray::UpdateInfo);
}




// ===========================================================
// Apply functions
// ===========================================================

// the size of memory buffer for reading dataset marginally
C_Int64 CoreArray::ARRAY_READ_MEM_BUFFER_SIZE = 1024*1024*1024;


// read an array-oriented object margin by margin

CdArrayRead::CdArrayRead()
{
	fObject = NULL;
	fMargin = 0;
	fSVType = svCustom;
	fElmSize = 0;
	fIndex = fCount = fMarginIndex = 0;
	fMarginCount = 0;
	fMarginIndex = _MarginStart = _MarginEnd = 0;
	_Margin_Buf_IncCnt = 0;
	_Margin_Buf_Cnt = 0;
	_Have_Selection = false;
	_Call_rData = _Margin_Call_rData = true;
	_Margin_Buf_Need = false;
}

CdArrayRead::~CdArrayRead()
{ }
		
void CdArrayRead::Init(CdAbstractArray &vObj, int vMargin, C_SVType vSVType,
	const C_BOOL *const vSelection[], bool buf_if_need)
{
	// set object
	fObject = &vObj;

	// check
	int DCnt = vObj.DimCnt();
	fMargin = vMargin;
	if ((vMargin < 0) || (vMargin >= DCnt))
		throw ErrArray("Error margin %d: reading dataset marginally.", vMargin);

	// initialize ...
	CdAbstractArray::TArrayDim DimLen;
	vObj.GetDim(DimLen);

	// determine the size of element
	fSVType = vSVType;
	switch (vSVType)
	{
		case svInt8:         // Signed integer of 8 bits
		case svUInt8:        // Unsigned integer of 8 bits
			fElmSize = 1; break;
		case svInt16:        // Signed integer of 16 bits
		case svUInt16:       // Unsigned integer of 16 bits
			fElmSize = 2; break;
		case svInt32:        // Signed integer of 32 bits
		case svUInt32:       // Unsigned integer of 32 bits
			fElmSize = 4; break;
		case svInt64:        // Signed integer of 64 bits
		case svUInt64:       // Unsigned integer of 64 bits
			fElmSize = 8; break;
		case svFloat32:      // Float number of single precision (32 bits)
			fElmSize = 4; break;
		case svFloat64:      // Float number of double precision (64 bits)
			fElmSize = 8; break;
		case svStrUTF8:      // UTF-8 string
			fElmSize = sizeof(UTF8String);
			break;
		case svStrUTF16:     // UTF-16 string
			fElmSize = sizeof(UTF16String);
			break;
		default:
			if (dynamic_cast<CdAllocArray*>(&vObj))
			{
				fElmSize = dynamic_cast<CdAllocArray*>(&vObj)->ElmSize();
			} else {
				fElmSize = ((vObj.BitOf() & 0x7) > 0) ?
					(vObj.BitOf()/8 + 1) : (vObj.BitOf()/8);
			}
			if (fElmSize <= 0) fElmSize = 1;
			break;
	};

	// true for calling ReadData, false for calling ReadDataEx
	_Call_rData = true;
	_Margin_Call_rData = true;

	// selection determination
	_sel_array.clear();
	_Have_Selection = (vSelection != NULL);
	if (_Have_Selection)
	{
		// with selection
		_sel_array.resize(DCnt);
		// for - loop
		for (int i=0; i < DCnt; i++)
		{
			bool v = fill_selection(DimLen[i], vSelection[i],
				_DStart[i], _DCount[i], _DCntValid[i]);
			if (i != vMargin)
			{
				if (!v) _Call_rData = false;
			} else {
				if (!v) _Margin_Call_rData = false;
			}
			_sel_array[i].assign(vSelection[i] + _DStart[i],
				vSelection[i] + _DStart[i] + _DCount[i]);
			_Selection[i] = &(_sel_array[i][0]);
		}
		_Margin_Call_rData = _Margin_Call_rData && _Call_rData;
	} else {
		// no selection, using all data
		for (int i=0; i < DCnt; i++)
		{
			_DStart[i] = 0;
			_DCount[i] = DimLen[i];
			_DCntValid[i] = DimLen[i];
		}
	}

	// total number
	C_Int64 TotalCount = 1;
	for (int i=0; i < DCnt; i++)
		TotalCount *= _DCntValid[i];

	fIndex = 0; fCount = _DCntValid[vMargin];
	fMarginCount = (fCount > 0) ? (TotalCount / fCount) : 0;

	_MarginStart = _DStart[vMargin];
	fMarginIndex = _MarginStart;
	_MarginEnd = _DStart[vMargin] + _DCount[vMargin];


	// make a margin buffer
	if (vMargin > 0)
	{
		_Margin_Buf_Cnt = 0;

		_Margin_Buf_MajorCnt = 1;
		for (int i=0; i < vMargin; i++)
			_Margin_Buf_MajorCnt *= _DCntValid[i];

		_Margin_Buf_MinorSize = fElmSize;
		for (int i=vMargin+1; i < DCnt; i++)
			_Margin_Buf_MinorSize *= _DCntValid[i];

		// determine buffer (no need if nothing is selected)
		if (buf_if_need && (fMarginCount > 0))
		{
			// need a memory buffer to speed up
			_Margin_Buf_IncCnt = ARRAY_READ_MEM_BUFFER_SIZE /
				(fElmSize * fMarginCount);

			if (_Margin_Buf_IncCnt > 1)
			{
				if (_Margin_Buf_IncCnt > fCount)
					_Margin_Buf_IncCnt = fCount;
				switch (fSVType)
				{
				case svStrUTF8:      // UTF-8 string
					_Margin_Buffer_UTF8.resize(
						_Margin_Buf_IncCnt * fMarginCount);
					_Margin_Buffer_Ptr = &_Margin_Buffer_UTF8[0];
					break;
				case svStrUTF16:     // UTF-16 string
					_Margin_Buffer_UTF16.resize(
						_Margin_Buf_IncCnt * fMarginCount);
					_Margin_Buffer_Ptr = &_Margin_Buffer_UTF16[0];
					break;
				default:
					_Margin_Buffer.resize(
						fElmSize * _Margin_Buf_IncCnt * fMarginCount);
					_Margin_Buffer_Ptr = &_Margin_Buffer[0];
				}
			} else {
				_Margin_Buf_IncCnt = 1;
				_Margin_Buffer.clear();
				_Margin_Buffer_UTF8.clear();
				_Margin_Buffer_UTF16.clear();
				_Margin_Buffer_Ptr = NULL;
			}
		} else {
			_Margin_Buf_IncCnt = 1;
			_Margin_Buffer.clear();
			_Margin_Buffer_UTF8.clear();
			_Margin_Buffer_UTF16.clear();
			_Margin_Buffer_Ptr = NULL;
		}
	} else {
		_Margin_Buf_IncCnt = 1;
		_Margin_Buffer.clear();
		_Margin_Buffer_UTF8.clear();
		_Margin_Buffer_UTF16.clear();
		_Margin_Buffer_Ptr = NULL;
	}
}

void CdArrayRead::AllocBuffer(C_Int64 buffer_size)
{
	if (fIndex >= fCount)
	{
		throw ErrArray("call CdArrayRead::Init first.");
	}

	if ((fMargin > 0) && (fMarginCount > 0))
	{
		if (buffer_size < 0)
			buffer_size = ARRAY_READ_MEM_BUFFER_SIZE;

		// need a memory buffer to speed up
		_Margin_Buf_IncCnt = buffer_size / (fElmSize * fMarginCount);

		if (_Margin_Buf_IncCnt > 1)
		{
			if (_Margin_Buf_IncCnt > fCount)
				_Margin_Buf_IncCnt = fCount;
			switch (fSVType)
			{
				case svStrUTF8:      // UTF-8 string
					_Margin_Buffer_UTF8.resize(
						_Margin_Buf_IncCnt * fMarginCount);
					_Margin_Buffer_Ptr = &_Margin_Buffer_UTF8[0];
					break;
				case svStrUTF16:     // UTF-16 string
					_Margin_Buffer_UTF16.resize(
						_Margin_Buf_IncCnt * fMarginCount);
					_Margin_Buffer_Ptr = &_Margin_Buffer_UTF16[0];
					break;
				default:
					_Margin_Buffer.resize(
						fElmSize * _Margin_Buf_IncCnt * fMarginCount);
					_Margin_Buffer_Ptr = &_Margin_Buffer[0];
			}
		} else {
			_Margin_Buf_IncCnt = 1;
			_Margin_Buffer.clear();
			_Margin_Buffer_UTF8.clear();
			_Margin_Buffer_UTF16.clear();
			_Margin_Buffer_Ptr = NULL;
		}
	} else {
		_Margin_Buf_IncCnt = 1;
		_Margin_Buffer.clear();
		_Margin_Buffer_UTF8.clear();
		_Margin_Buffer_UTF16.clear();
		_Margin_Buffer_Ptr = NULL;
	}
}

void CdArrayRead::Read(void *Buffer)
{
	if (fIndex < fCount)
	{
		// whether it is the major dimension
		if (fMargin == 0)
		{
			// init
			_DStart[0] = fMarginIndex;
			_DCount[0] = 1;

			// read sub data
			if (_Call_rData)
			{
				fObject->ReadData(_DStart, _DCount, Buffer, fSVType);
			} else {
				_Selection[0] = &(_sel_array[0][fMarginIndex - _MarginStart]);
				fObject->ReadDataEx(_DStart, _DCount, _Selection, Buffer, fSVType);
			}

			// next ``Index'', ``MarginIndex''
			fIndex ++;
			fMarginIndex ++;
			if (_Have_Selection)
			{
				// skip unselected layout
				while ((fMarginIndex < _MarginEnd) &&
					!_sel_array[0][fMarginIndex - _MarginStart])
				{
					fMarginIndex ++;
				}
			}
		} else {

			// determine buffer size
			if (_Margin_Buf_Cnt <= 0)
			{
				// determine '_Margin_Buf_Cnt' first
				if (_Margin_Buf_IncCnt > 1)
				{
					if (_Have_Selection)
					{
						_DCount[fMargin] = 0;
						_Margin_Buf_Cnt = 0;

						C_Int32 Cnt = _Margin_Buf_IncCnt;
						for (C_Int32 k=fMarginIndex; (k < _MarginEnd) && (Cnt > 0); k++)
						{
							_DCount[fMargin] ++;
							if (_Selection[fMargin][k - _MarginStart])
							{
								_Margin_Buf_Cnt ++;
								Cnt --;
							}
						}
					} else {
						C_Int32 I = fMarginIndex + _Margin_Buf_IncCnt;
						if (I > _MarginEnd) I = _MarginEnd;
						_Margin_Buf_Cnt = I - fMarginIndex;
						_DCount[fMargin] = _Margin_Buf_Cnt;
					}
				} else {
					// no margin buffer, read one by one
					_Margin_Buf_Cnt = 1;
					_DCount[fMargin] = 1;
				}

				// read sub data to margin buffer
				_Margin_Buf_Need = (_Margin_Buf_Cnt > 1);
				_DStart[fMargin] = fMarginIndex;

				if (_Margin_Buf_Need)
				{
					if (_Margin_Call_rData)
					{
						fObject->ReadData(_DStart, _DCount, _Margin_Buffer_Ptr,
							fSVType);
					} else {
						// call reading with a selection
						_Selection[fMargin] =
							&(_sel_array[fMargin][fMarginIndex - _MarginStart]);
						fObject->ReadDataEx(_DStart, _DCount, _Selection,
							_Margin_Buffer_Ptr, fSVType);
					}
				} else {
					if (_Call_rData)
					{
						fObject->ReadData(_DStart, _DCount, Buffer, fSVType);
					} else {
						// call reading with a selection
						_Selection[fMargin] =
							&(_sel_array[fMargin][fMarginIndex - _MarginStart]);
						fObject->ReadDataEx(_DStart, _DCount, _Selection,
							Buffer, fSVType);
					}
				}

				if (_Margin_Buf_Need)
				{
					_Margin_Buf_MinorSize2 =
						_Margin_Buf_MinorSize * _Margin_Buf_Cnt;
				}

				_Margin_Buf_Old_Index = fIndex;
			}

			if (_Margin_Buf_Need)
			{
				C_UInt8 *s = ((C_UInt8*)_Margin_Buffer_Ptr) +
					_Margin_Buf_MinorSize * (fIndex - _Margin_Buf_Old_Index);
				C_UInt8 *p = (C_UInt8*)Buffer;

				switch (fSVType)
				{
				case svStrUTF8:      // UTF-8 string
					for (C_Int64 n=_Margin_Buf_MajorCnt; n > 0; n--)
					{
						{
							UTF8String *pl = (UTF8String*)p;
							UTF8String *sl = (UTF8String*)s;
							for (C_Int64 L=_Margin_Buf_MinorSize; L > 0;)
							{
								*pl = *sl; pl ++; sl ++;
								L -= fElmSize;
							}
						}
						p += _Margin_Buf_MinorSize;
						s += _Margin_Buf_MinorSize2;
					}
					break;
				case svStrUTF16:     // UTF-16 string
					for (C_Int64 n=_Margin_Buf_MajorCnt; n > 0; n--)
					{
						{
							UTF16String *pl = (UTF16String*)p;
							UTF16String *sl = (UTF16String*)s;
							for (C_Int64 L=_Margin_Buf_MinorSize; L > 0;)
							{
								*pl = *sl; pl ++; sl ++;
								L -= fElmSize;
							}
						}
						p += _Margin_Buf_MinorSize;
						s += _Margin_Buf_MinorSize2;
					}
					break;
				default:
					for (C_Int64 n=_Margin_Buf_MajorCnt; n > 0; n--)
					{
						memcpy(p, s, _Margin_Buf_MinorSize);
						p += _Margin_Buf_MinorSize;
						s += _Margin_Buf_MinorSize2;
					}
				}
			}

			_Margin_Buf_Cnt	--;

			// next ``Index'', ``MarginIndex''
			fIndex ++;
			fMarginIndex ++;
			if (_Have_Selection)
			{
				// skip unselected layout
				while ((fMarginIndex < _MarginEnd) &&
					!_sel_array[fMargin][fMarginIndex - _MarginStart])
				{
					fMarginIndex ++;
				}
			}
		}
	} else {
		static const char *ERR_READ = "Invalid CdArrayRead::Read.";
		throw ErrArray(ERR_READ);
	}
}

bool CdArrayRead::Eof()
{
	return (fIndex >= fCount);
}



void CoreArray::Balance_ArrayRead_Buffer(CdArrayRead *array[], int n,
	C_Int64 buffer_size)
{
	if (n <= 0)
	{
		static const char *ERR_READ_BUF = "CoreArray::Balance_ArrayRead_Buffer !";
		throw ErrArray(ERR_READ_BUF);
	}

	if (buffer_size < 0)
		buffer_size = ARRAY_READ_MEM_BUFFER_SIZE;

	// calculate memory sizes
	vector<double> Mem(n);
	for (int i=0; i < n; i++)
	{
		Mem[i] = (array[i]->Margin() > 0) ?
			(double)array[i]->MarginSize() : 0.0;
	}

	// compute ratio
	double sum = 0;
	for (int i=0; i < n; i++) sum += Mem[i];
	if (sum > 0)
	{
		sum = 1.0 / sum;
		for (int i=0; i < n; i++) Mem[i] *= sum;
	} else {
		for (int i=0; i < n; i++) Mem[i] = 0;
	}

	// reallocate buffer
	for (int i=0; i < n; i++)
	{
		if (Mem[i] > 0)
		{
			C_Int64 size = (C_Int64)(buffer_size * Mem[i]);
			array[i]->AllocBuffer(size);
		}
	}
}

void CoreArray::Balance_ArrayRead_Buffer(CdArrayRead array[], int n,
	C_Int64 buffer_size)
{
	vector<CdArrayRead*> list(n);
	for (int i=0; i < n; i++)
		list[i] = &array[i];
	Balance_ArrayRead_Buffer(&list[0], n, buffer_size);
}
