// ===========================================================
//     _/_/_/   _/_/_/  _/_/_/_/    _/_/_/_/  _/_/_/   _/_/_/
//      _/    _/       _/             _/    _/    _/   _/   _/
//     _/    _/       _/_/_/_/       _/    _/    _/   _/_/_/
//    _/    _/       _/             _/    _/    _/   _/
// _/_/_/   _/_/_/  _/_/_/_/_/     _/     _/_/_/   _/_/
// ===========================================================
//
// dBase.cpp: Fundamental classes for CoreArray library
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

#include "dBase.h"
#include "dSerial.h"

// to include vsnprintf in Solaris
#include <stdio.h>
#include <stdarg.h>
#include <string.h>


#include <algorithm>


using namespace std;
using namespace CoreArray;


#ifdef COREARRAY_CC_MSC
#define snprintf sprintf_s
#endif


// =====================================================================
// CdRef
// =====================================================================

ssize_t CoreArray::_INTERNAL::DirectAddRef(CdRef &Obj)
{
	Obj.fReference ++;
	return Obj.fReference;
}

ssize_t CoreArray::_INTERNAL::DirectDecRef(CdRef &Obj)
{
	Obj.fReference --;
	return Obj.fReference;
}

CdRef::CdRef()
{
	fReference = 0;
}

CdRef::~CdRef() {}

ssize_t CdRef::AddRef()
{
	fReference ++;
	return fReference;
}

ssize_t CdRef::Release()
{
	fReference --;
	ssize_t rv = fReference;
	if (fReference <= 0) delete this;
	return rv;
}


void CoreArray::_INTERNAL::CdObject_LoadStruct(CdObject &Obj, CdReader &Reader,
	TdVersion Version)
{
	Obj.LoadStruct(Reader, Version);
}

void CoreArray::_INTERNAL::CdObject_SaveStruct(CdObject &Obj, CdWriter &Writer,
	bool IncludeName)
{
    Obj.SaveStruct(Writer, IncludeName);
}



// =====================================================================
// CdObject
// =====================================================================

const char *CdObject::dName() { return ""; }

const char *CdObject::dTraitName() { return ""; }

TdVersion CdObject::dVersion() { return COREARRAY_CLASS_VERSION; }

TdVersion CdObject::SaveVersion() { return dVersion(); }

void CdObject::LoadStruct(CdReader &Reader, TdVersion Version)
{
	// call the 'loading' function
	Loading(Reader, Version);
#ifdef COREARRAY_CODE_USING_LOG
	Reader.Log().Add(CdLogRecord::LOG_INFO, "==> %s [%s]",
		LogValue().c_str(), dName());
#endif
}

void CdObject::SaveStruct(CdWriter &Writer, bool IncludeName)
{
	Writer.BeginNameSpace();
	if (IncludeName)
	{
		TdVersion Version = SaveVersion();
		Writer.Storage() << C_UInt16(Version);
		Writer.WriteClassName(dName());
	}
	Saving(Writer);
	Writer.EndStruct();
}

void CdObject::Loading(CdReader &Reader, TdVersion Version)
{ }

void CdObject::Saving(CdWriter &Writer)
{ }

#ifdef COREARRAY_CODE_USING_LOG
string CdObject::LogValue()
{
	return string();
}
#endif

// A broadcast object

void TdOnBroadcast::Notify(CdObjMsg *Sender, C_Int32 MsgCode, void *Param)
{
	if (Event)
		(Obj->*Event)(Sender, MsgCode, Param);
}


// CdObjMsg

CdObjMsg::CdObjMsg(): CdObjRef()
{
	vMsgRef = 0;
	vMsgFlag = false;
}

CdObjMsg::~CdObjMsg()
{
	fMsgList.clear();
}

void CdObjMsg::AddMsg(const TdOnBroadcast &MsgObj)
{
	vector<TdOnBroadcast>::iterator rv;
	rv = find(fMsgList.begin(), fMsgList.end(), MsgObj);
	if (MsgObj && (rv == fMsgList.end()))
		fMsgList.push_back(MsgObj);
}

void CdObjMsg::RemoveMsg(const TdOnBroadcast &MsgObj)
{
	vector<TdOnBroadcast>::iterator rv;
	rv = find(fMsgList.begin(), fMsgList.end(), MsgObj);
	if (rv != fMsgList.end())
    	fMsgList.erase(rv);
}

void CdObjMsg::Notify(C_Int32 MsgCode, void *Param)
{
	if (((MsgCode<0) || (vMsgRef<=0)) && MsgFilter(MsgCode, Param))
	{
		vector<TdOnBroadcast>::iterator p;
		for (p = fMsgList.begin(); p!=fMsgList.end(); p++)
			p->Notify(this, MsgCode, Param);
	} else
		vMsgFlag = true;
}

void CdObjMsg::BeginMsg()
{
	vMsgRef++;
}

void CdObjMsg::EndMsg()
{
	if (((--vMsgRef) <= 0) && vMsgFlag)
	{
		Notify(0, NULL);
		vMsgFlag = false;
	}
}

bool CdObjMsg::MsgFilter(C_Int32 MsgCode, void *Param)
{
	return true;
}



// =====================================================================
// CdLogRecord
// =====================================================================

static const char *VAR_LOGSIZE = "LOGSIZE";
static const char *VAR_LOGDATA = "LOGDATA";

CdLogRecord::CdLogRecord(): CdObjRef() {}

const char *CdLogRecord::TdItem::TypeStr() const
{
	switch (Type)
	{
		case LOG_INFO:  return "INFO";
		case LOG_ERROR: return "ERROR";
		case LOG_WARN:  return "WARN";
		case LOG_HINT:  return "HINT";
	}
	return "";
}

void CdLogRecord::Add(const char *const str, int vType)
{
	TdItem I;
	I.Msg = UTF8Text(str); I.Type = vType;
	fList.push_back(I);
}

void CdLogRecord::Add(std::string &str, int vType)
{
	TdItem I;
	I.Msg = UTF8Text(str); I.Type = vType;
	fList.push_back(I);
}

void CdLogRecord::Add(C_Int32 vType, const char *fmt, ...)
{
	va_list args;
	char buf[4096];
	va_start(args, fmt);
	vsnprintf(buf, sizeof(buf), fmt, args);
	va_end(args);
	Add(buf, vType);
}

void CdLogRecord::Loading(CdReader &Reader, TdVersion Version)
{
	fList.clear();
	C_UInt32 Cnt = 0;
	Reader[VAR_LOGSIZE] >> Cnt;
	if (Cnt > 0)
	{
		Reader[VAR_LOGDATA].BeginStruct();
		for (C_UInt32 i=0; i < Cnt; i++)
		{
			UTF8String s = Reader.Storage().RpUTF8();
			C_Int32 type;
			Reader.Storage() >> type;
			TdItem I;
			I.Msg = s; I.Type = type;
			fList.push_back(I);
        }
		Reader.EndStruct();
	}
}

void CdLogRecord::Saving(CdWriter &Writer)
{
	vector<TdItem>::const_iterator it;
	C_UInt32 Cnt = fList.size();

	Writer[VAR_LOGSIZE] << Cnt;
	if (Cnt > 0)
	{
		Writer[VAR_LOGDATA].NewStruct();
		for (it=fList.begin(); it != fList.end(); it++)
		{
			Writer.Storage().WpUTF8(it->Msg.c_str());
			Writer.Storage() << C_Int32(it->Type);
		}
		Writer.EndStruct();
	}
}



// =====================================================================
// Memory Object
// =====================================================================

CdMemory::CdMemory(void *Ptr)
{
	_Base = _CurPtr = Ptr;
}

void CdMemory::ReadData(void *Buffer, ssize_t Count)
{
	if (Count > 0)
	{
		memcpy(Buffer, _CurPtr, Count);
		_CurPtr = ((C_UInt8*)_CurPtr) + Count;
	}
}

C_UInt8 CdMemory::R8b()
{
	C_UInt8 rv = *((C_UInt8*)_CurPtr);
	_CurPtr = ((C_UInt8*)_CurPtr) + 1;
	return rv;
}

void CdMemory::WriteData(const void *Buffer, ssize_t Count)
{
	if (Count > 0)
	{
		memcpy(_CurPtr, Buffer, Count);
		_CurPtr = ((C_UInt8*)_CurPtr) + Count;
	}
}

void CdMemory::W8b(C_UInt8 val)
{
	*((C_UInt8*)_CurPtr) = val;
	_CurPtr = ((C_UInt8*)_CurPtr) + 1;
}

SIZE64 CdMemory::Position()
{
	return ((C_UInt8*)_CurPtr) - ((C_UInt8*)_Base);
}

void CdMemory::SetPosition(const SIZE64 pos)
{
	_CurPtr = ((C_UInt8*)_Base) + pos;
}



// =====================================================================
// CdStream
// =====================================================================

// Error messages in CdStream
static const char *ERR_STREAM_READ =
	"Stream Read Error, need %lld byte(s) but receive %lld";
static const char *ERR_STREAM_WRITE =
	"Stream Write Error";

#define THROW_READ_ERROR(need_n, rec_n)    \
	throw ErrStream(ERR_STREAM_READ, (C_Int64)need_n, (C_Int64)rec_n)

CdStream::CdStream(): CdRef() {}

CdStream::~CdStream() {}

SIZE64 CdStream::GetSize()
{
	SIZE64 pos, rv;
	pos = Seek(0, soCurrent);
	rv = Seek(0, soEnd);
	Seek(pos, soBeginning);
	return rv;
}

SIZE64 CdStream::Position()
{
	return Seek(0, soCurrent);
}

void CdStream::SetPosition(const SIZE64 pos)
{
	Seek(pos, soBeginning);
}

void CdStream::ReadData(void *Buffer, ssize_t Count)
{
	if (Count > 0)
	{
		ssize_t n = Read(Buffer, Count);
		if (n != Count) THROW_READ_ERROR(Count, n);
	}
}

C_UInt8 CdStream::R8b()
{
	C_UInt8 rv;
	ssize_t n = Read(&rv, sizeof(rv));
	if (n != (ssize_t)sizeof(rv)) THROW_READ_ERROR(sizeof(rv), n);
	return rv;
}

C_UInt16 CdStream::R16b()
{
	C_UInt16 rv;
	ssize_t n = Read(&rv, sizeof(rv));
	if (n != (ssize_t)sizeof(rv)) THROW_READ_ERROR(sizeof(rv), n);
	return rv;
}

C_UInt32 CdStream::R32b()
{
	C_UInt32 rv;
	ssize_t n = Read(&rv, sizeof(rv));
	if (n != (ssize_t)sizeof(rv)) THROW_READ_ERROR(sizeof(rv), n);
	return rv;
}

C_UInt64 CdStream::R64b()
{
	C_UInt64 rv;
	ssize_t n = Read(&rv, sizeof(rv));
	if (n != (ssize_t)sizeof(rv)) THROW_READ_ERROR(sizeof(rv), n);
	return rv;
}

void CdStream::WriteData(const void *Buffer, ssize_t Count)
{
	if ((Count > 0) && (Write(Buffer, Count) != Count))
		throw ErrStream(ERR_STREAM_WRITE);
}

void CdStream::W8b(C_UInt8 val)
{
	if (Write(&val, sizeof(val)) != (ssize_t)sizeof(val))
		throw ErrStream(ERR_STREAM_WRITE);
}

void CdStream::W16b(C_UInt16 val)
{
	if (Write(&val, sizeof(val)) != (ssize_t)sizeof(val))
		throw ErrStream(ERR_STREAM_WRITE);
}

void CdStream::W32b(C_UInt32 val)
{
	if (Write(&val, sizeof(val)) != (ssize_t)sizeof(val))
		throw ErrStream(ERR_STREAM_WRITE);
}

void CdStream::W64b(C_UInt64 val)
{
	if (Write(&val, sizeof(val)) != (ssize_t)sizeof(val))
		throw ErrStream(ERR_STREAM_WRITE);
}

// NOTE: CdStream's copy constructor and copy-assignment operator are now
// explicitly deleted (see dBase.h). The previous no-op definitions here
// have been removed to match.

void CdStream::CopyFrom(CdStream &Source, SIZE64 Pos, SIZE64 Count)
{
	Source.SetPosition(Pos);
	if (Count < 0)
		Count = Source.GetSize() - Source.Position();

	if (Count >= 8388608)  // 8M
	{
		vector<C_UInt8> Buffer(COREARRAY_LARGE_STREAM_BUFFER);
		void *pBuffer = &Buffer[0];
		for (; Count > 0; )
		{
			ssize_t N = (Count <= (ssize_t)COREARRAY_LARGE_STREAM_BUFFER) ?
				Count : COREARRAY_LARGE_STREAM_BUFFER;
			Source.ReadData(pBuffer, N);
			WriteData(pBuffer, N);
			Count -= N;
		}
	} else {
		C_UInt8 Buffer[COREARRAY_STREAM_BUFFER];
		for (; Count > 0; )
		{
			ssize_t N = (Count <= (ssize_t)sizeof(Buffer)) ? Count : sizeof(Buffer);
			Source.ReadData(Buffer, N);
			WriteData((void*)Buffer, N);
			Count -= N;
		}
	}
}

void CdStream::CopyFromBuf(CdBufStream &Source, SIZE64 Pos, SIZE64 Count)
{
	C_UInt8 Buffer[COREARRAY_STREAM_BUFFER];
	Source.SetPosition(Pos);
	if (Count < 0)
		Count = Source.GetSize() - Source.Position();
	for (; Count > 0; )
	{
		ssize_t N = (Count <= (ssize_t)sizeof(Buffer)) ? Count : sizeof(Buffer);
		Source.ReadData(Buffer, N);
		WriteData((void*)Buffer, N);
		Count -= N;
	}
}



// =====================================================================
// Stream Buffer Object
// =====================================================================

CdBufStream::CdBufStream(CdStream *vStream, ssize_t vBufSize): CdRef()
{
	_Buffer = NULL;
	_Position = _BufStart = _BufEnd = 0;
	_BufWriteFlag = false;

	_Stream = _BaseStream = vStream;
	if (vStream)
		vStream->AddRef();

	_BufSize = 0; SetBufSize(vBufSize);
}

CdBufStream::~CdBufStream()
{
	// no exception from a destructor, which would terminate the program; call
	// FlushWrite() before to get the error
	while (!_PipeItems.empty())
	{
		try { PopPipe(); } catch (...) { }
	}
	try { FlushWrite(); } catch (...) { }
	if (_Stream) { _Stream->Release(); _Stream = NULL; }
	if (_Buffer) { free((void*)_Buffer); _Buffer = NULL; }
}

void CdBufStream::FlushBuffer()
{
	if (_BufWriteFlag)
	{
		_BufWriteFlag = false;
		if (_BufEnd > _BufStart)
		{
			_Stream->SetPosition(_BufStart);
			_Stream->WriteData(_Buffer, _BufEnd - _BufStart);
		}
		OnFlush.Notify(this);
	}
}

void CdBufStream::FlushWrite()
{
	if (_BufWriteFlag)
	{
		_BufWriteFlag = false;
		if (_BufEnd > _BufStart)
		{
			_Stream->SetPosition(_BufStart);
			_Stream->WriteData(_Buffer, _BufEnd - _BufStart);
		}
		_BufStart = _BufEnd;
		OnFlush.Notify(this);
	}
}

void CdBufStream::ReadData(void *Buf, ssize_t Count)
{
	ssize_t ori_cnt = Count;
	if (Count > 0)
	{
		// check in range
		if ((_Position<_BufStart) || (_Position>=_BufEnd))
		{
			// save to buffer
			FlushBuffer();
			// make it in range, the buffer is empty if the reading below fails
			_BufEnd = _BufStart = (_Position >> BufStreamAlign) << BufStreamAlign;
			_Stream->SetPosition(_BufStart);
			_BufEnd = _BufStart + _Stream->Read(_Buffer, _BufSize);
		}
		// loop copy data
		C_UInt8 *p = (C_UInt8*)Buf;
		do {
			ssize_t L = _BufEnd - _Position;
			if (L <= 0)
				THROW_READ_ERROR(ori_cnt, (ori_cnt-Count));
			if (L > Count) L = Count;
			memcpy(p, _Buffer + ssize_t(_Position - _BufStart), L);
			_Position += L; p += L; Count -= L;
			if (Count > 0)
			{
				FlushBuffer();
				_BufStart = _BufEnd;
				_Stream->SetPosition(_BufStart);
				_BufEnd = _BufStart + _Stream->Read(_Buffer, _BufSize);
			}
		} while (Count > 0);
	}
}

C_UInt8 CdBufStream::R8b()
{
	// Check in Range
	if ((_Position < _BufStart) || (_Position >= _BufEnd))
	{
		// save to Buffer
		FlushBuffer();
		// make it in range, the buffer is empty if the reading below fails
		_BufEnd = _BufStart = (_Position >> BufStreamAlign) << BufStreamAlign;
		_Stream->SetPosition(_BufStart);
		_BufEnd = _BufStart + _Stream->Read(_Buffer, _BufSize);
		// check
		if (_Position >= _BufEnd) THROW_READ_ERROR(1, 0);
	}

	C_UInt8 rv = _Buffer[_Position - _BufStart];
	_Position ++;
	return rv;
}

C_UInt16 CdBufStream::R16b()
{
	C_UInt16 rv;
	ReadData(&rv, sizeof(rv));
	return rv;
}

C_UInt32 CdBufStream::R32b()
{
	C_UInt32 rv;
	ReadData(&rv, sizeof(rv));
	return rv;
}

C_UInt64 CdBufStream::R64b()
{
	C_UInt64 rv;
	ReadData(&rv, sizeof(rv));
	return rv;
}

void CdBufStream::WriteData(const void *Buf, ssize_t Count)
{
	if (Count > 0)
	{
		// Check in Range
		if ((_Position<_BufStart) || (_Position>_BufEnd))
		{
			// Save to Buffer
			FlushBuffer();
			_BufEnd = _BufStart = _Position;
		}

		// Loop Copy
		const C_UInt8 *p = (const C_UInt8 *)Buf;
		do {
			_BufWriteFlag = true;
			ssize_t L = _BufStart + _BufSize - _Position;
			if (L > Count) L = Count;
			memcpy(_Buffer + ssize_t(_Position - _BufStart), p, L);
			_Position += L;
			if (_Position > _BufEnd) _BufEnd = _Position;
			p += L; Count -= L;
			if (Count > 0)
			{
				FlushBuffer();
				_BufStart = _BufEnd;
            }
		} while (Count > 0);
	}
}

void CdBufStream::W8b(C_UInt8 val)
{
	WriteData(&val, sizeof(val));
}

void CdBufStream::W16b(C_UInt16 val)
{
	WriteData(&val, sizeof(val));
}

void CdBufStream::W32b(C_UInt32 val)
{
	WriteData(&val, sizeof(val));
}

void CdBufStream::W64b(C_UInt64 val)
{
	WriteData(&val, sizeof(val));
}

void CdBufStream::CopyFrom(CdStream &Source, SIZE64 Pos, SIZE64 Count)
{
	Source.SetPosition(Pos);
	if (Count < 0)
		Count = Source.GetSize() - Pos;
	FlushWrite();
	// a read may have left the underlying stream elsewhere
	_Stream->SetPosition(_Position);
	_Stream->CopyFrom(Source, Pos, Count);
	_Position += Count;
}

void CdBufStream::CopyFromBuf(CdBufStream &Source, SIZE64 Pos, SIZE64 Count)
{
	C_UInt8 Buffer[COREARRAY_STREAM_BUFFER];
	Source.SetPosition(Pos);
	if (Count < 0)
		Count = Source.GetSize() - Source.Position();
	for (; Count > 0; )
	{
		ssize_t N = (Count <= (ssize_t)sizeof(Buffer)) ? Count : sizeof(Buffer);
		Source.ReadData(Buffer, N);
		WriteData((void*)Buffer, N);
		Count -= N;
	}
}

void CdBufStream::Truncate()
{
    FlushWrite();
	_Stream->SetSize(_Position);
	_BufEnd = _BufStart = _Position = 0;
}

void CdBufStream::SetStream(CdStream *Value)
{
	if (_Stream != Value)
	{
		if (_Stream)
		{
			FlushWrite();
			_Stream->Release();
		}
		_Stream = Value;
		if (!_BaseStream)
			_BaseStream = Value;
		if (_Stream)
		{
			_Stream->AddRef();
			_BufEnd = _BufStart = _Position = 0;
		}
	}
}

void CdBufStream::SetBufSize(const ssize_t NewBufSize)
{
	if ((_BufSize!=NewBufSize) && (NewBufSize>=(1 << BufStreamAlign)))
	{
		FlushWrite();
		ssize_t newSize = (NewBufSize >> BufStreamAlign) << BufStreamAlign;
		C_UInt8 *tmp = (C_UInt8*)realloc((void*)_Buffer, newSize);
		COREARRAY_ALLOCCHECK(tmp);
		_Buffer = tmp;
		_BufSize = newSize;
    }
}

SIZE64 CdBufStream::GetSize()
{
	FlushBuffer();
	return _Stream->GetSize();
}

void CdBufStream::SetSize(SIZE64 Value)
{
	FlushWrite();
	_Stream->SetSize(Value);
	_BufEnd = _BufStart = _Position = 0;
}

void CdBufStream::ClearPipe()
{
	for (int i=_PipeItems.size(); i > 0; i--)
		PopPipe();
}

void CdBufStream::PushPipe(CdStreamPipe *APipe)
{
	FlushWrite();
	_BufEnd = _BufStart = _Position = 0;
	CdStream *s;
	try {
		s = APipe->InitPipe(this);
	} catch (...) {
		delete APipe;
		throw;
	}
	_Stream = s;
	_Stream->AddRef();
	_PipeItems.push_back(APipe);
}

void CdBufStream::PopPipe()
{
	int L = _PipeItems.size();
	if (L > 0)
	{
	#ifdef COREARRAY_CPP_V11
		unique_ptr<CdStreamPipe> FC(_PipeItems[L-1]); // C++11
	#else
		auto_ptr<CdStreamPipe> FC(_PipeItems[L-1]);
	#endif
		_PipeItems.pop_back();
		try {
			FlushBuffer();
		} catch (...) {
			_Stream = FC->FreePipe();
			_BufEnd = _BufStart = _Position = 0;
			throw;
		}
		_Stream = FC->FreePipe();
		_BufEnd = _BufStart = _Position = 0;
	}
}



// =====================================================================
// Indexing object for random access
// =====================================================================

CdStreamIndex::CdStreamIndex()
{
	fCount = 0;
	fScale = fInvScale = 0;
	fCurIndex = fNextHit = 0;
	fNextHitIndex = 0;
	fHasInit = true;
}

void CdStreamIndex::Reset(C_Int64 count)
{
	if (count < 0) count = 0;
	fCount = count;
	fHasInit = false;
}

void CdStreamIndex::Initialize()
{
	if (!fHasInit) _Init();
}

void CdStreamIndex::_Init()
{
	fList.clear();
	fCurIndex = 0;
	if (fCount > 0)
	{
		int n = IndexSize;
		if (n > fCount) n = fCount;
		fScale = (double)n / fCount;
		fInvScale = (double)fCount / n;
		fNextHit = (C_Int64)fInvScale;
		fNextHitIndex = 1;
		fList.resize(n, TPair(-1, 0));
		fList[0] = TPair(0, 0);
	} else {
		fScale = fInvScale = 1;
		fNextHit = 0;
		fNextHitIndex = 0;
	}
	fHasInit = true;
}

void CdStreamIndex::_Hit(SIZE64 stream_pos)
{
	if (fNextHitIndex < fList.size())
	{
		TPair &p = fList[fNextHitIndex++];
		p.Index = fCurIndex;
		p.StreamPos = stream_pos;
		fNextHit = (C_Int64)(fInvScale * fNextHitIndex);
	} else {
		fNextHit ++;
	}
}

void CdStreamIndex::Set(C_Int64 index, C_Int64 &close_index, SIZE64 &stream_pos)
{
	static const char *ERR_SETINDEX =
		"CdStreamIndex::Set(): index is out of range.";

	if (!fHasInit) _Init();
	if ((0 <= index) && (index < fCount))
	{
		ssize_t i = (ssize_t)(fScale * index);
		for (; i > 0; i--)
		{
			C_Int64 p = fList[i].Index;
			if ((p >= 0) && (p <= index)) break;
		}

		TPair &p = fList[i];
		if (!((p.Index < close_index) && (close_index < index)))
		{
			fCurIndex = close_index = p.Index;
			stream_pos = p.StreamPos;
		} else {
			fCurIndex = close_index;
		}
	} else
		throw ErrObject(ERR_SETINDEX);
}

void CdStreamIndex::Reposition(C_Int64 index)
{
	if (!fHasInit) _Init();
	fCurIndex = index;
	if (fList.empty())
	{
		fNextHit = index + 1;
		return;
	}
	// aim at the first checkpoint slot at or beyond 'index'; the slots skipped
	// over keep their unset marker, which Set() already walks back past
	size_t k = (size_t)(fScale * index) + 1;
	if (k > fList.size()) k = fList.size();
	fNextHitIndex = k;
	fNextHit = (C_Int64)(fInvScale * fNextHitIndex);
	if (fNextHit <= index) fNextHit = index + 1;
}
