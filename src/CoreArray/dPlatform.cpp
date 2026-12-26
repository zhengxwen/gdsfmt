// ===========================================================
//     _/_/_/   _/_/_/  _/_/_/_/    _/_/_/_/  _/_/_/   _/_/_/
//      _/    _/       _/             _/    _/    _/   _/   _/
//     _/    _/       _/_/_/_/       _/    _/    _/   _/_/_/
//    _/    _/       _/             _/    _/    _/   _/
// _/_/_/   _/_/_/  _/_/_/_/_/     _/     _/_/_/   _/_/
// ===========================================================
//
// dPlatform.cpp: Functions for independent platforms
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

#include "CoreDEF.h"
#include "dPlatform.h"

#include <cfloat>
#include <cmath>
#include <cerrno>
#include <ctime>

// to include vsnprintf in Solaris
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#if defined(COREARRAY_PLATFORM_WINDOWS)
#   include <wchar.h>   // _wremove, _wrename
#endif


#include <sys/stat.h>

#if defined(COREARRAY_CC_GNU_MINGW32)
#   include <process.h>
#endif

#ifdef COREARRAY_PLATFORM_UNIX

	#include <fcntl.h>
	#include <unistd.h>
	#include <sys/types.h>

	#if defined(COREARRAY_PLATFORM_BSD) || defined(COREARRAY_PLATFORM_MACOS)
	#  include <sys/sysctl.h>
	#endif

	#if !defined(COREARRAY_PLATFORM_CYGWIN) && !defined(COREARRAY_PLATFORM_MACOS)
	#  include <sys/sysinfo.h>
	#endif

#endif


using namespace std;
using namespace CoreArray;
using namespace CoreArray::_INTERNAL;


// Math Operation

#ifdef USING_R
	const double CoreArray::NaN = R_NaN;
	const double CoreArray::Infinity = R_PosInf;
	const double CoreArray::NegInfinity = R_NegInf;
#else
	const double CoreArray::NaN =
		std::numeric_limits<double>::quiet_NaN();
	const double CoreArray::Infinity =
		std::numeric_limits<double>::infinity();
	const double CoreArray::NegInfinity =
		-std::numeric_limits<double>::infinity();
#endif


//

#if defined(COREARRAY_PLATFORM_WINDOWS)
	const char *const CoreArray::sLineBreak = "\r\n";
	const char *const CoreArray::sFileSep = "\\";
#else
	const char *const CoreArray::sLineBreak = "\n";
	const char *const CoreArray::sFileSep = "/";
#endif

#if defined(COREARRAY_PLATFORM_WINDOWS)
	const TSysHandle CoreArray::NullSysHandle = NULL;
#else
	const TSysHandle CoreArray::NullSysHandle = 0;
#endif



TFPClass CoreArray::FloatClassify(const float val)
{
#if defined(COREARRAY_USING_R)
	return FloatClassify((double)val);
#else
	#if defined(COREARRAY_CC_GNU) && defined(COREARRAY_CC_GNU_MINGW32)
		switch (fpclass(val))
		{
			case _FPCLASS_PINF: return fpPosInf;
			case _FPCLASS_NINF: return fpNegInf;
		#ifdef _FPCLASS_UNSUP
			case _FPCLASS_UNSUP:
		#endif
			case _FPCLASS_SNAN: case _FPCLASS_QNAN: return fpNaN;
			default: return fpFinite;
		}
	#elif defined(COREARRAY_CC_SUNPRO)
		switch (fpclass(val))
		{
			case FP_SNAN:
			case FP_QNAN: return fpNaN;
			case FP_NINF: return fpNegInf;
			case FP_PINF: return fpPosInf;
			default: return fpFinite;
		}
	#elif defined(COREARRAY_CC_BORLAND) || defined(COREARRAY_CC_MSC)
		switch (_fpclass(val))
		{
			case _FPCLASS_PINF: return fpPosInf;
			case _FPCLASS_NINF: return fpNegInf;
		#ifdef _FPCLASS_UNSUP
			case _FPCLASS_UNSUP:
		#endif
			case _FPCLASS_SNAN: case _FPCLASS_QNAN:
				return fpNaN;
			default: return fpFinite;
		}
	#else
		// defined(COREARRAY_CC_GNU)
		switch (fpclassify(val))
		{
			case FP_INFINITE: return signbit(val) ? fpNegInf : fpPosInf;
			case FP_NAN: return fpNaN;
			default: return fpFinite;
		}
	#endif
#endif
}

TFPClass CoreArray::FloatClassify(const double val)
{
#if defined(COREARRAY_USING_R)
	if (R_FINITE(val))
		return fpFinite;
	else if (ISNAN(val))
		return fpNaN;
	else if (val == R_PosInf)
		return fpPosInf;
	else if (val == R_NegInf)
		return fpNegInf;
	else
		return fpNaN;  // should not happen
#else
	#if defined(COREARRAY_CC_GNU) && defined(COREARRAY_CC_GNU_MINGW32)
		switch (fpclass(val))
		{
			case _FPCLASS_PINF: return fpPosInf;
			case _FPCLASS_NINF: return fpNegInf;
		#ifdef _FPCLASS_UNSUP
			case _FPCLASS_UNSUP:
		#endif
			case _FPCLASS_SNAN: case _FPCLASS_QNAN: return fpNaN;
			default: return fpFinite;
		}
	#elif defined(COREARRAY_CC_SUNPRO)
		switch (fpclass(val))
		{
			case FP_SNAN:
			case FP_QNAN: return fpNaN;
			case FP_NINF: return fpNegInf;
			case FP_PINF: return fpPosInf;
			default: return fpFinite;
		}
	#elif defined(COREARRAY_CC_BORLAND) || defined(COREARRAY_CC_MSC)
		switch (_fpclass(val))
		{
			case _FPCLASS_PINF: return fpPosInf;
			case _FPCLASS_NINF: return fpNegInf;
		#ifdef _FPCLASS_UNSUP
			case _FPCLASS_UNSUP:
		#endif
			case _FPCLASS_SNAN: case _FPCLASS_QNAN:
				return fpNaN;
			default: return fpFinite;
		}
	#else
		// defined(COREARRAY_CC_GNU)
		switch (fpclassify(val))
		{
			case FP_INFINITE: return signbit(val) ? fpNegInf : fpPosInf;
			case FP_NAN: return fpNaN;
			default: return fpFinite;
		}
	#endif
#endif
}

TFPClass CoreArray::FloatClassify(const long double val)
{
#if defined(COREARRAY_USING_R)
	return FloatClassify((double)val);
#else
	#if defined(COREARRAY_CC_GNU) && defined(COREARRAY_CC_GNU_MINGW32)
		switch (fpclass(val))
		{
			case _FPCLASS_PINF: return fpPosInf;
			case _FPCLASS_NINF: return fpNegInf;
		#ifdef _FPCLASS_UNSUP
			case _FPCLASS_UNSUP:
		#endif
			case _FPCLASS_SNAN: case _FPCLASS_QNAN: return fpNaN;
			default: return fpFinite;
		}
	#elif defined(COREARRAY_CC_SUNPRO)
		switch (fpclass(val))
		{
			case FP_SNAN:
			case FP_QNAN: return fpNaN;
			case FP_NINF: return fpNegInf;
			case FP_PINF: return fpPosInf;
			default: return fpFinite;
		}
	#elif defined(COREARRAY_CC_BORLAND) || defined(COREARRAY_CC_MSC)
		switch (_fpclass(val))
		{
			case _FPCLASS_PINF: return fpPosInf;
			case _FPCLASS_NINF: return fpNegInf;
		#ifdef _FPCLASS_UNSUP
			case _FPCLASS_UNSUP:
		#endif
			case _FPCLASS_SNAN: case _FPCLASS_QNAN:
				return fpNaN;
			default: return fpFinite;
		}
	#else
		// defined(COREARRAY_CC_GNU)
		switch (fpclassify(val))
		{
			case FP_INFINITE: return signbit(val) ? fpNegInf : fpPosInf;
			case FP_NAN: return fpNaN;
			default: return fpFinite;
		}
	#endif
#endif
}

bool CoreArray::IsFinite(const float val)
{
#if defined(COREARRAY_USING_R)
	return (R_FINITE(val) != 0);
#else
	#if defined(COREARRAY_CC_SUNPRO)
		return (finite(val) != 0);
	#elif defined(COREARRAY_CC_BORLAND) || defined(COREARRAY_CC_MSC)
		return _finite(val);
	#else
		// defined(COREARRAY_CC_GNU)
		return isfinite(val);
	#endif
#endif
}

bool CoreArray::IsFinite(const double val)
{
#if defined(COREARRAY_USING_R)
	return (R_FINITE(val) != 0);
#else
	#if defined(COREARRAY_CC_SUNPRO)
		return (finite(val) != 0);
	#elif defined(COREARRAY_CC_BORLAND) || defined(COREARRAY_CC_MSC)
		return _finite(val);
	#else
		// defined(COREARRAY_CC_GNU)
		return isfinite(val);
	#endif
#endif
}

bool CoreArray::IsFinite(const long double val)
{
#if defined(COREARRAY_USING_R)
	return (R_FINITE(val) != 0);
#else
	#if defined(COREARRAY_CC_SUNPRO)
		return (finite(val) != 0);
	#elif defined(COREARRAY_CC_BORLAND) || defined(COREARRAY_CC_MSC)
		return _finite(val);
	#else
		// defined(COREARRAY_CC_GNU)
		return isfinite(val);
	#endif
#endif
}

bool CoreArray::IsNaN(const float val)
{
#if defined(COREARRAY_USING_R)
	return (ISNAN(val) != 0);
#else
	#if defined(COREARRAY_CC_SUNPRO)
		return (isnanf(val) != 0);
	#elif defined(COREARRAY_CC_BORLAND)
		return _isnan(val);
	#elif defined(COREARRAY_CC_MSC)
		return _isnan(val);
	#else
		// defined(COREARRAY_CC_GNU)
		return isnan(val);
	#endif
#endif
}

bool CoreArray::IsNaN(const double val)
{
#if defined(COREARRAY_USING_R)
	return (ISNAN(val) != 0);
#else
	#if defined(COREARRAY_CC_SUNPRO)
		return (isnan(val) != 0);
	#elif defined(COREARRAY_CC_BORLAND)
		return _isnan(val);
	#elif defined(COREARRAY_CC_MSC)
		return _isnan(val);
	#else
		// defined(COREARRAY_CC_GNU)
		return isnan(val);
	#endif
#endif
}

bool CoreArray::IsNaN(const long double val)
{
#if defined(COREARRAY_USING_R)
	return (ISNAN(val) != 0);
#else
	#if defined(COREARRAY_CC_SUNPRO)
		return (isnan(val) != 0);
	#elif defined(COREARRAY_CC_BORLAND)
		return _isnan(val);
	#elif defined(COREARRAY_CC_MSC)
		return _isnan(val);
	#else
		// defined(COREARRAY_CC_GNU)
		return isnan(val);
	#endif
#endif
}

bool CoreArray::IsInf(const float val)
{
	return (FloatClassify(val) == fpPosInf);
}

bool CoreArray::IsInf(const double val)
{
	return (FloatClassify(val) == fpPosInf);
}

bool CoreArray::IsInf(const long double val)
{
	return (FloatClassify(val) == fpPosInf);
}

bool CoreArray::IsNegInf(const float val)
{
	return (FloatClassify(val) == fpNegInf);
}

bool CoreArray::IsNegInf(const double val)
{
	return (FloatClassify(val) == fpNegInf);
}

bool CoreArray::IsNegInf(const long double val)
{
	return (FloatClassify(val) == fpNegInf);
}

bool CoreArray::EqualFloat(const float v1, const float v2)
{
	if (!IsNaN(v1))
	{
		if (!IsNaN(v2))
			return (v1 == v2);
		else
			return false;
	} else
		return IsNaN(v2);
}

bool CoreArray::EqualFloat(const double v1, const double v2)
{
	if (!IsNaN(v1))
	{
		if (!IsNaN(v2))
			return (v1 == v2);
		else
			return false;
	} else
		return IsNaN(v2);
}

bool CoreArray::EqualFloat(const long double v1, const long double v2)
{
	if (!IsNaN(v1))
	{
		if (!IsNaN(v2))
			return (v1 == v2);
		else
			return false;
	} else
		return IsNaN(v2);
}


// =========================================================================
// Format a string
// =========================================================================

static const char *ERR_FORMAT       = "Invalid parameter 'fmt' of Format.";
static const char *ERR_STR_TO_INT   = "Unable to convert string to integer.";
static const char *ERR_STR_TO_FLOAT = "Unable to convert string to double.";

string CoreArray::Format(const char *fmt, ...)
{
	char buf[1024];
	va_list args; va_start(args, fmt);
	int L = vsnprintf(buf, sizeof(buf), fmt, args);
	va_end(args);
	if (L < 0)
		throw ErrConvert(ERR_FORMAT);
	if ((size_t)L < sizeof(buf))
		return string(buf, L);
	// output was truncated, allocate exact size
	string result(L, '\0');
	va_start(args, fmt);
	vsnprintf(&result[0], L + 1, fmt, args);
	va_end(args);
	return result;
}

void CoreArray::FmtText(char buf[], size_t size, const char *fmt, ...)
{
	va_list args; va_start(args, fmt);
	int L = vsnprintf(buf, size, fmt, args);
	va_end(args);
	if (L < 0) throw ErrConvert(ERR_FORMAT);
}

string CoreArray::_FmtNum(const char *fmt, ...)
{
	// Used only for short numeric formats ("%.7g", "%.15g", "%.17g"); the
	// largest possible output (~25 chars for long double) fits comfortably.
	char buf[64];
	va_list args; va_start(args, fmt);
	int L = vsnprintf(buf, sizeof(buf), fmt, args);
	va_end(args);
	if (L < 0)
		throw ErrConvert(ERR_FORMAT);
	// Pass the known length so std::string skips an extra strlen scan.
	if ((size_t)L >= sizeof(buf)) L = (int)sizeof(buf) - 1;
	return string(buf, (size_t)L);
}


// =========================================================================
// Floating number <--> string
// =========================================================================

static const string STRING_INF("Inf");
static const string STRING_POS_INF("+Inf");
static const string STRING_NEG_INF("-Inf");
static const string STRING_NAN("NaN");

string CoreArray::FloatToStr(const float val)
{
	// Fast path: finite values skip the classify+switch entirely.
	if (IsFinite(val))
		return _FmtNum("%.7g", val);
	switch (FloatClassify(val))
	{
		case fpPosInf: return STRING_POS_INF;
		case fpNegInf: return STRING_NEG_INF;
		default: return STRING_NAN;
	}
}

string CoreArray::FloatToStr(const double val)
{
	if (IsFinite(val))
		return _FmtNum("%.15g", val);
	switch (FloatClassify(val))
	{
		case fpPosInf: return STRING_POS_INF;
		case fpNegInf: return STRING_NEG_INF;
		default: return STRING_NAN;
	}
}

string CoreArray::FloatToStr(const long double val)
{
	if (IsFinite(val))
		return _FmtNum("%.17Lg", val);
	switch (FloatClassify(val))
	{
		case fpPosInf: return STRING_POS_INF;
		case fpNegInf: return STRING_NEG_INF;
		default: return STRING_NAN;
	}
}

double CoreArray::StrToFloat(char const* str)
{
	if (!str)
		throw ErrConvert(ERR_STR_TO_FLOAT);
	if ((STRING_POS_INF==str) || (STRING_INF==str))
		return Infinity;
	else if (STRING_NEG_INF == str)
		return NegInfinity;
	else {
		char *p;
		double rv = strtod(str, &p);
		while (*p==' ' || *p=='\t') ++p;
		if (*p)
			throw ErrConvert(ERR_STR_TO_FLOAT);
		else
			return rv;
    }
}

bool CoreArray::StrToFloat(char const* str, double *rv)
{
	if (!str)
		throw ErrConvert(ERR_STR_TO_FLOAT);
	if (STRING_POS_INF == str)
	{
    	*rv = Infinity;
		return true;
	} else if (STRING_NEG_INF == str)
	{
    	*rv = NegInfinity;
		return true;
	} else {
		char *p;
		double r = strtod(str, &p);
		while (*p==' ' || *p=='\t') ++p;
		if (*p) {
			*rv = NaN; return false;
		} else {
			if (rv) *rv = r;
			return true;
		}
	}
}

double CoreArray::StrToFloatDef(char const* str, const double Default)
{
	if (!str)
		throw ErrConvert(ERR_STR_TO_FLOAT);
	if (STRING_POS_INF == str)
		return Infinity;
	else if (STRING_NEG_INF == str)
		return NegInfinity;
	else {
		char *p;
		double r = strtod(str, &p);
		while (*p==' ' || *p=='\t') ++p;
		if (*p)
			return Default;
		else
			return r;
    }
}


// =========================================================================
// Integer <--> string
// =========================================================================

// Two-digit lookup table: "00", "01", ..., "99" concatenated (200 bytes).
// Each pair digits_lut[2*i] and digits_lut[2*i+1] gives the decimal
// representation of i for 0 <= i <= 99.
static const char digits_lut[200] = {
	'0','0','0','1','0','2','0','3','0','4','0','5','0','6','0','7','0','8','0','9',
	'1','0','1','1','1','2','1','3','1','4','1','5','1','6','1','7','1','8','1','9',
	'2','0','2','1','2','2','2','3','2','4','2','5','2','6','2','7','2','8','2','9',
	'3','0','3','1','3','2','3','3','3','4','3','5','3','6','3','7','3','8','3','9',
	'4','0','4','1','4','2','4','3','4','4','4','5','4','6','4','7','4','8','4','9',
	'5','0','5','1','5','2','5','3','5','4','5','5','5','6','5','7','5','8','5','9',
	'6','0','6','1','6','2','6','3','6','4','6','5','6','6','6','7','6','8','6','9',
	'7','0','7','1','7','2','7','3','7','4','7','5','7','6','7','7','7','8','7','9',
	'8','0','8','1','8','2','8','3','8','4','8','5','8','6','8','7','8','8','8','9',
	'9','0','9','1','9','2','9','3','9','4','9','5','9','6','9','7','9','8','9','9'
};

// ---- Magic-number division helpers (multiply-and-shift) ----
// These avoid hardware DIV instructions regardless of compiler optimization
// level. The constants are derived from "Division by Invariant Integers using
// Multiplication" (Granlund & Montgomery, 1994).

// v / 10 for v in [0, 2^32)
static inline C_UInt32 div10_u32(C_UInt32 v)
{
	return (C_UInt32)(((C_UInt64)v * 0xCCCCCCCDULL) >> 35);
}

// v / 100 for v in [0, 2^32)
static inline C_UInt32 div100_u32(C_UInt32 v)
{
	return (C_UInt32)(((C_UInt64)v * 0x51EB851FULL) >> 37);
}

#if defined(__SIZEOF_INT128__)
// '__extension__' avoids the warning that it is not a type of ISO C++
__extension__ typedef unsigned __int128 TUInt128;
#endif

// v / 10 for v in [0, 2^64)
__attribute__((unused))
static inline C_UInt64 div10_u64(C_UInt64 v)
{
#if defined(__SIZEOF_INT128__)
	return (C_UInt64)(((TUInt128)v * 0xCCCCCCCCCCCCCCCDULL) >> 67);
#else
	// Hacker's Delight shift-add approximation for /10
	C_UInt64 q = (v >> 1) + (v >> 2);
	q += (q >> 4);
	q += (q >> 8);
	q += (q >> 16);
	q += (q >> 32);
	q >>= 3;
	// correction: if remainder >= 10 we under-estimated by 1
	if (v - q * 10 >= 10) q++;
	return q;
#endif
}

// v / 100 for v in [0, 2^64)
static inline C_UInt64 div100_u64(C_UInt64 v)
{
#if defined(__SIZEOF_INT128__)
	return (C_UInt64)(((TUInt128)v * 0x28F5C28F5C28F5C3ULL) >> 66);
#else
	// Use two applications of div10
	return div10_u64(div10_u64(v));
#endif
}

string CoreArray::IntToStr(C_Int8 val)
{
	// Range: -128..127 → max 4 chars ("-128")
	char buf[5];
	char *p = buf + sizeof(buf);
	C_UInt8 v = (val >= 0) ? (C_UInt8)val : (C_UInt8)(-(int)val);

	if (v >= 100)
	{
		// v is 100..128 → quotient is 1, remainder is v-100
		C_UInt8 r = v - 100;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
		*(--p) = '1';
	} else if (v >= 10)
	{
		C_UInt32 q = div10_u32((C_UInt32)v);
		C_UInt32 r = (C_UInt32)v - q * 10;
		*(--p) = (char)('0' + r);
		*(--p) = (char)('0' + q);
	} else {
		*(--p) = (char)('0' + v);
	}
	if (val < 0) *(--p) = '-';
	return string(p, (buf + sizeof(buf)) - p);
}

string CoreArray::IntToStr(C_UInt8 val)
{
	// Range: 0..255 → max 3 chars ("255")
	char buf[4];
	char *p = buf + sizeof(buf);

	if (val >= 100)
	{
		// val is 100..255 → quotient is 1 or 2
		C_UInt32 q = div100_u32((C_UInt32)val);
		C_UInt32 r = (C_UInt32)val - q * 100;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
		*(--p) = (char)('0' + q);
	} else if (val >= 10)
	{
		C_UInt32 q = div10_u32((C_UInt32)val);
		C_UInt32 r = (C_UInt32)val - q * 10;
		*(--p) = (char)('0' + r);
		*(--p) = (char)('0' + q);
	} else {
		*(--p) = (char)('0' + val);
	}
	return string(p, (buf + sizeof(buf)) - p);
}

string CoreArray::IntToStr(C_Int16 val)
{
	// Range: -32768..32767 → max 6 chars ("-32768")
	char buf[7];
	char *p = buf + sizeof(buf);
	C_UInt32 v = (val >= 0) ? (C_UInt32)(C_UInt16)val : (C_UInt32)(C_UInt16)(-(int)val);

	if (v >= 10000)
	{
		// v is 10000..32768
		C_UInt32 q = div100_u32(v);        // q = v/100 (100..327)
		C_UInt32 r = v - q * 100;          // last 2 digits
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
		// q is 100..327 → do one more /100
		C_UInt32 q2 = div100_u32(q);       // q2 = 1..3
		C_UInt32 r2 = q - q2 * 100;        // middle 2 digits
		*(--p) = digits_lut[r2 * 2 + 1];
		*(--p) = digits_lut[r2 * 2];
		*(--p) = (char)('0' + q2);
	} else if (v >= 100)
	{
		// v is 100..9999
		C_UInt32 q = div100_u32(v);
		C_UInt32 r = v - q * 100;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
		if (q >= 10)
		{
			C_UInt32 q2 = div10_u32(q);
			C_UInt32 r2 = q - q2 * 10;
			*(--p) = (char)('0' + r2);
			*(--p) = (char)('0' + q2);
		} else {
			*(--p) = (char)('0' + q);
		}
	} else if (v >= 10)
	{
		C_UInt32 q = div10_u32(v);
		C_UInt32 r = v - q * 10;
		*(--p) = (char)('0' + r);
		*(--p) = (char)('0' + q);
	} else {
		*(--p) = (char)('0' + v);
	}
	if (val < 0) *(--p) = '-';
	return string(p, (buf + sizeof(buf)) - p);
}

string CoreArray::IntToStr(C_UInt16 val)
{
	// Range: 0..65535 → max 5 chars ("65535")
	char buf[6];
	char *p = buf + sizeof(buf);
	C_UInt32 v = (C_UInt32)val;

	if (v >= 10000)
	{
		// v is 10000..65535
		C_UInt32 q = div100_u32(v);        // q = v/100 (100..655)
		C_UInt32 r = v - q * 100;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
		// q is 100..655
		C_UInt32 q2 = div100_u32(q);       // q2 = 1..6
		C_UInt32 r2 = q - q2 * 100;
		*(--p) = digits_lut[r2 * 2 + 1];
		*(--p) = digits_lut[r2 * 2];
		*(--p) = (char)('0' + q2);
	} else if (v >= 100)
	{
		// v is 100..9999
		C_UInt32 q = div100_u32(v);
		C_UInt32 r = v - q * 100;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
		if (q >= 10)
		{
			C_UInt32 q2 = div10_u32(q);
			C_UInt32 r2 = q - q2 * 10;
			*(--p) = (char)('0' + r2);
			*(--p) = (char)('0' + q2);
		} else {
			*(--p) = (char)('0' + q);
		}
	} else if (v >= 10)
	{
		C_UInt32 q = div10_u32(v);
		C_UInt32 r = v - q * 10;
		*(--p) = (char)('0' + r);
		*(--p) = (char)('0' + q);
	} else {
		*(--p) = (char)('0' + v);
	}
	return string(p, (buf + sizeof(buf)) - p);
}

string CoreArray::IntToStr(C_Int32 val)
{
	char buf[12];  // "-2147483648" = 11 chars + room
	char *p = buf + sizeof(buf);
	C_UInt32 v = (val >= 0) ? (C_UInt32)val : (C_UInt32)(-(C_Int64)val);

	while (v >= 100)
	{
		C_UInt32 q = div100_u32(v);
		C_UInt32 r = v - q * 100;
		v = q;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
	}
	if (v >= 10)
	{
		C_UInt32 q = div10_u32(v);
		C_UInt32 r = v - q * 10;
		*(--p) = (char)('0' + r);
		*(--p) = (char)('0' + q);
	} else {
		*(--p) = (char)('0' + v);
	}
	if (val < 0) *(--p) = '-';
	return string(p, (buf + sizeof(buf)) - p);
}

string CoreArray::IntToStr(C_UInt32 val)
{
	char buf[12];  // "4294967295" = 10 chars + room
	char *p = buf + sizeof(buf);

	while (val >= 100)
	{
		C_UInt32 q = div100_u32(val);
		C_UInt32 r = val - q * 100;
		val = q;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
	}
	if (val >= 10)
	{
		C_UInt32 q = div10_u32(val);
		C_UInt32 r = val - q * 10;
		*(--p) = (char)('0' + r);
		*(--p) = (char)('0' + q);
	} else {
		*(--p) = (char)('0' + val);
	}
	return string(p, (buf + sizeof(buf)) - p);
}

string CoreArray::IntToStr(C_Int64 val)
{
	char buf[21];  // "-9223372036854775808" = 20 chars + room
	char *p = buf + sizeof(buf);
	// Negate in unsigned arithmetic; -val on signed INT64_MIN would be UB.
	C_UInt64 v = (val >= 0) ? (C_UInt64)val : (C_UInt64)0 - (C_UInt64)val;

	// 64-bit path while value exceeds 32-bit range
	while (v >= (C_UInt64)100000000UL)
	{
		C_UInt64 q = div100_u64(v);
		C_UInt32 r = (C_UInt32)(v - q * 100);
		v = q;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
	}
	// Now v < 10^8, fits in 32 bits — use cheaper 32-bit math
	C_UInt32 v32 = (C_UInt32)v;
	while (v32 >= 100)
	{
		C_UInt32 q = div100_u32(v32);
		C_UInt32 r = v32 - q * 100;
		v32 = q;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
	}
	if (v32 >= 10)
	{
		C_UInt32 q = div10_u32(v32);
		C_UInt32 r = v32 - q * 10;
		*(--p) = (char)('0' + r);
		*(--p) = (char)('0' + q);
	} else {
		*(--p) = (char)('0' + v32);
	}
	if (val < 0) *(--p) = '-';
	return string(p, (buf + sizeof(buf)) - p);
}

string CoreArray::IntToStr(C_UInt64 val)
{
	char buf[21];  // "18446744073709551615" = 20 chars + room
	char *p = buf + sizeof(buf);

	// 64-bit path while value exceeds 32-bit range
	while (val >= (C_UInt64)100000000UL)
	{
		C_UInt64 q = div100_u64(val);
		C_UInt32 r = (C_UInt32)(val - q * 100);
		val = q;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
	}
	// Now val < 10^8, fits in 32 bits
	C_UInt32 v32 = (C_UInt32)val;
	while (v32 >= 100)
	{
		C_UInt32 q = div100_u32(v32);
		C_UInt32 r = v32 - q * 100;
		v32 = q;
		*(--p) = digits_lut[r * 2 + 1];
		*(--p) = digits_lut[r * 2];
	}
	if (v32 >= 10)
	{
		C_UInt32 q = div10_u32(v32);
		C_UInt32 r = v32 - q * 10;
		*(--p) = (char)('0' + r);
		*(--p) = (char)('0' + q);
	} else {
		*(--p) = (char)('0' + v32);
	}
	return string(p, (buf + sizeof(buf)) - p);
}

long CoreArray::StrToInt(char const* str)
{
	char *p;
	long rv = strtol(str, &p, 10);
	while (*p==' ' || *p=='\t') ++p;
	if (*p)
		throw ErrConvert(ERR_STR_TO_INT);
	else
		return rv;
}

bool CoreArray::StrToInt(char const* str, long *rv)
{
	char *p;
	long r = strtol(str, &p, 10);
	while (*p==' ' || *p=='\t') ++p;
	if (*p) {
    	*rv = -1; return false;
	} else {
		if (rv) *rv = r;
		return true;
    }
}

long CoreArray::StrToIntDef(char const* str, const long Default)
{
	char *p;
	long rv = strtol(str, &p, 10);
	while (*p==' ' || *p=='\t') ++p;
	if (*p)
    	return Default;
	else
		return rv;
}


// =========================================================================
// UTF string conversion
// =========================================================================

namespace CoreArray  
{  
	// UTF-32 to UTF-8
	COREARRAY_INLINE static size_t utf(C_UInt32 src, C_UInt8* des)  
	{  
		if (src == 0) return 0;

		static const C_UInt8 PREFIX[] = { 0x00, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };
		static const C_UInt32 CODE_UP[] =
		{
			0x80,           // U+00000000 - U+0000007F
			0x800,          // U+00000080 - U+000007FF
			0x10000,        // U+00000800 - U+0000FFFF
			0x200000,       // U+00010000 - U+001FFFFF
			0x4000000,      // U+00200000 - U+03FFFFFF
			0x80000000      // U+04000000 - U+7FFFFFFF
		};

		size_t i, len = sizeof(CODE_UP) / sizeof(C_UInt32);
		for(i = 0; i < len; ++i)
			if (src < CODE_UP[i]) break;
		if (i == len) return 0; // the src is invalid

		len = i + 1;
		if (des)
		{
			for(; i > 0; i--)
			{
				des[i] = (C_UInt8)((src & 0x3F) | 0x80);
				src >>= 6;
			}
			des[0] = (C_UInt8)(src | PREFIX[len - 1]);
		}

		return len;  
	}
   
	// UTF-8 to UTF-32 
	COREARRAY_INLINE static size_t utf(const C_UInt8* src, C_UInt32& des)  
	{
		if (!src || (*src) == 0) return 0;

		C_UInt8 b = *(src++);
		if (b < 0x80)  
		{
			des = b; return 1;
		}
		if ((b < 0xC0) || (b > 0xFD)) return 0; // the src is invalid

		size_t len;
		if (b < 0xE0)
		{
			des = b & 0x1F; len = 2;
		} else if (b < 0xF0)
		{
			des = b & 0x0F; len = 3;
		} else if (b < 0xF8)
		{  
			des = b & 0x07; len = 4;  
		} else if (b < 0xFC)
		{  
			des = b & 0x03; len = 5;
		} else
		{  
			des = b & 0x01; len = 6;  
		}  

		for (size_t i=1; i < len; i++)
		{
			b = *(src++);
			if (b < 0x80 || b > 0xBF) return 0; // the src is invalid
			des = (des << 6) + (b & 0x3F);
		}
		return len;
	}  
   
	// UTF-32 to UTF-16 
	COREARRAY_INLINE static size_t utf(C_UInt32 src, C_UInt16* des)
	{
		if (src == 0) return 0;

		if (src <= 0xFFFF)
		{
			if (des) (*des) = (C_UInt16)src;
			return 1;  
		} else if (src <= 0xEFFFF)
		{  
			if (des)  
			{  
				// high
				des[0] = (C_UInt16)(0xD800 + (src >> 10) - 0x40);
				// low
				des[1] = (C_UInt16)(0xDC00 + (src & 0x03FF));
			}  
			return 2;  
		}  
		return 0;  
	}  
   
	// UTF-16 to UTF-32 
	COREARRAY_INLINE static size_t utf(const C_UInt16* src, C_UInt32& des)  
	{  
		if (!src || (*src) == 0) return 0;

		C_UInt16 w1 = src[0];
		if (w1 >= 0xD800 && w1 <= 0xDFFF)
		{
			if (w1 < 0xDC00)
			{
				C_UInt16 w2 = src[1];
				if (w2 >= 0xDC00 && w2 <= 0xDFFF)
				{
					des = (w2 & 0x03FF) + (((w1 & 0x03FF) + 0x40) << 10);
					return 2;
				}
			}
			return 0; // the src is invalid
		} else {
			des = w1;  
			return 1;  
		}  
	}  

/*
	// UTF-16 to UTF-8
	COREARRAY_INLINE static size_t utf(C_UInt16 src, C_UInt8* des)
	{
		// make utf-16 to utf-32
		C_UInt32 tmp;
		if (utf(&src, tmp) != 1) return 0;
		// make utf-32 to utf-8
		return utf(tmp, des);
	}
   
	// UTF-8 to UTF-16
	COREARRAY_INLINE static size_t utf(const C_UInt8* src, C_UInt16& des)
	{
		// make utf-8 to utf-32
		C_UInt32 tmp;
		size_t len = utf(src, tmp);
		if (len == 0) return 0;
		// make utf-32 to utf-16
		if (utf(tmp, &des) != 1) return 0;
		return len;
	}  
*/

	// UTF-X: string to string

	template <typename T>
	size_t utf(const C_UInt32* src, T* des)   // UTF-32 to UTF-X(8/16)
	{
		if (!src || (*src) == 0) return 0;
		size_t num = 0;
		for(; *src; ++src)
		{
			size_t len = utf(*src, des);
			if (len == 0) break;
			if (des) des += len;
			num += len;
		}
		if (des) (*des) = 0;
		return num;
	}  

	template <typename T>
	size_t utf(const T* src, C_UInt32* des)   // UTF-X(8/16) to UTF-32
	{
		if (!src || (*src) == 0) return 0;
		size_t num = 0;
		while (*src)
		{
			C_UInt32 tmp;
			size_t len = utf(src, tmp);
			if (len == 0) break;
			if (des)
			{
				(*des) = tmp;
				++des;
			}
			src += len;
			num += 1;
		}
		if (des) (*des) = 0;
		return num;
	}

	template <typename T, typename U>
	size_t utf(const T* src, U* des)    // UTF-X(8/16) to UTF-Y(16/8)
	{  
		if (!src || (*src) == 0) return 0;
		size_t num = 0;
		while (*src)
		{  
			// make utf-x to ucs4
			C_UInt32 tmp;
			size_t len = utf(src, tmp);
			if (len == 0) break;
			src += len;
			// make ucs4 to utf-y
			len = utf(tmp, des);
			if (len == 0) break;
			if (des) des += len;
			num += len;
		}
		if (des) (*des) = 0;
		return num;
	}  
}


UTF16String CoreArray::UTF8ToUTF16(const UTF8String &s)
{
	const C_UInt8 *p = (C_UInt8*)(s.c_str());
	UTF16String rv;
	rv.resize(utf(p, (C_UInt16*)0));
	utf(p, (C_UInt16*)(&rv[0]));
	return rv;
}

UTF32String CoreArray::UTF8ToUTF32(const UTF8String &s)
{
	const C_UInt8 *p = (C_UInt8*)(s.c_str());
	UTF32String rv;
	rv.resize(utf(p, (C_UInt32*)0));
	utf(p, (C_UInt32*)(&rv[0]));
	return rv;
}

UTF8String CoreArray::UTF16ToUTF8(const UTF16String &s)
{
	const C_UInt16 *p = (C_UInt16*)(s.c_str());
	UTF8String rv;
	rv.resize(utf(p, (C_UInt8*)0));
	utf(p, (C_UInt8*)(&rv[0]));
	return rv;
}

UTF32String CoreArray::UTF16ToUTF32(const UTF16String &s)
{
	const C_UInt16 *p = (C_UInt16*)(s.c_str());
	UTF32String rv;
	rv.resize(utf(p, (C_UInt32*)0));
	utf(p, (C_UInt32*)(&rv[0]));
	return rv;
}

UTF8String CoreArray::UTF32ToUTF8(const UTF32String &s)
{
	const C_UInt32 *p = (C_UInt32*)(s.c_str());
	UTF8String rv;
	rv.resize(utf(p, (C_UInt8*)0));
	utf(p, (C_UInt8*)(&rv[0]));
	return rv;
}

UTF16String CoreArray::UTF32ToUTF16(const UTF32String &s)
{
	const C_UInt32 *p = (C_UInt32*)(s.c_str());
	UTF16String rv;
	rv.resize(utf(p, (C_UInt16*)0));
	utf(p, (C_UInt16*)(&rv[0]));
	return rv;
}

RawString CoreArray::RawText(const string &s)
{
	return s;
}

// RawString CoreArray::RawText(const UTF8String &s)
//{
//	return RawString(s.begin(), s.end());
//}

RawString CoreArray::RawText(const UTF16String &s)
{
	UTF8String ss = UTF16ToUTF8(s);
	return RawString(ss.begin(), ss.end());
}

RawString CoreArray::RawText(const UTF32String &s)
{
	UTF8String ss = UTF32ToUTF8(s);
	return RawString(ss.begin(), ss.end());
}

UTF8String CoreArray::UTF8Text(const char *s)
{
	return UTF8String(s, s+strlen(s));
}

UTF8String CoreArray::UTF8Text(const string &s)
{
	return UTF8String(s.begin(), s.end());
}

// UTF8String CoreArray::UTF8Text(const UTF8String &s)
// {
//	return s;
// }

UTF8String CoreArray::UTF8Text(const UTF16String &s)
{
	return UTF16ToUTF8(s);
}

UTF8String CoreArray::UTF8Text(const UTF32String &s)
{
	return UTF32ToUTF8(s);
}

UTF16String CoreArray::UTF16Text(const char *s)
{
	return UTF8ToUTF16(UTF8String(s, s+strlen(s)));
}

UTF16String CoreArray::UTF16Text(const string &s)
{
	return UTF8ToUTF16(UTF8String(s.begin(), s.end()));
}

// UTF16String CoreArray::UTF16Text(const UTF8String &s)
// {
//	return UTF8ToUTF16(s);
// }

UTF16String CoreArray::UTF16Text(const UTF16String &s)
{
	return s;
}

UTF16String CoreArray::UTF16Text(const UTF32String &s)
{
	return UTF32ToUTF16(s);
}

UTF32String CoreArray::UTF32Text(const char *s)
{
	return UTF8ToUTF32(UTF8String(s, s+strlen(s)));
}

UTF32String CoreArray::UTF32Text(const string &s)
{
	return UTF8ToUTF32(UTF8String(s.begin(), s.end()));
}

// UTF32String CoreArray::UTF32Text(const UTF8String &s)
// {
//	return UTF8ToUTF32(s);
// }

UTF32String CoreArray::UTF32Text(const UTF16String &s)
{
	return UTF16ToUTF32(s);
}

UTF32String CoreArray::UTF32Text(const UTF32String &s)
{
	return s;
}




// =========================================================================
// Time Date --> String
// =========================================================================

string CoreArray::NowDateToStr()
{
	time_t tm;
	time(&tm);
#if defined(COREARRAY_PLATFORM_WINDOWS)
	char buf[26];
	ctime_s(buf, sizeof(buf), &tm);
	string rv(buf);
#else
	char buf[26];
	ctime_r(&tm, buf);
	string rv(buf);
#endif
	if (!rv.empty() && rv[rv.size()-1] == '\n')
		rv.erase(rv.size()-1, 1);
	return rv;
}


// =========================================================================
// File Functions
// =========================================================================

TSysHandle CoreArray::SysCreateFile(char const* const AFileName, C_UInt32 Mode)
{
	#if defined(COREARRAY_PLATFORM_WINDOWS)
		TSysHandle H;
		H = CreateFile(AFileName, GENERIC_READ | GENERIC_WRITE, 0, NULL,
			CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
		return (H != INVALID_HANDLE_VALUE) ? H : NULL;
	#else
		TSysHandle H;
		#ifdef O_LARGEFILE
			int flag = O_LARGEFILE;
		#else
			int flag = 0;
		#endif
		H = open(AFileName, flag | O_CREAT | O_RDWR | O_TRUNC,
				S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
		return (H > 0) ? H : 0;
	#endif
}

#if defined(COREARRAY_PLATFORM_WINDOWS)
	static const DWORD AccessMode[3] =
		{ GENERIC_READ, GENERIC_WRITE, GENERIC_READ | GENERIC_WRITE };
	static const DWORD ShareMode[4] =
		{ 0, FILE_SHARE_READ, FILE_SHARE_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE};
#else
	static const int AccessMode[3] =
		{ O_RDONLY, O_WRONLY, O_RDWR };
	#ifdef O_SHARE_NONE
	static const int ShareMode[4] =
		{ O_SHARE_NONE, O_SHARE_RDONLY, O_SHARE_WRONLY, O_SHARE_RDWR };
	#else
	static const int ShareMode[4] =
		{ 0, 0, 0, 0 };
	#endif
#endif

TSysHandle CoreArray::SysOpenFile(char const* const AFileName,
	enum TSysOpenMode mode, enum TSysShareMode smode)
{
	#if defined(COREARRAY_PLATFORM_WINDOWS)
		TSysHandle H;
		H = CreateFile(AFileName, AccessMode[mode], ShareMode[smode], NULL,
				OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
		return (H != INVALID_HANDLE_VALUE) ? H : NULL;
	#else
		TSysHandle H;
		int flag = 0;
		#ifdef O_LARGEFILE
			flag |= O_LARGEFILE;
		#endif
		#ifdef O_CLOEXEC
			flag |= O_CLOEXEC;
		#endif
		H = open(AFileName, flag | AccessMode[mode] | ShareMode[smode]);
		return (H > 0) ? H : 0;
	#endif
}

bool CoreArray::SysCloseHandle(TSysHandle Handle)
{
	#if defined(COREARRAY_PLATFORM_WINDOWS)
		return CloseHandle(Handle);
	#else
		return close(Handle)==0;
	#endif
}

size_t CoreArray::SysHandleRead(TSysHandle Handle, void *Buffer, size_t Count)
{
	#if defined(COREARRAY_PLATFORM_WINDOWS)
		unsigned long rv;
		if (ReadFile(Handle, Buffer, Count, &rv, NULL))
			return rv;
		else
			return 0;
	#else
		ssize_t rv = read(Handle, Buffer, Count);
		return (rv >= 0) ? rv : 0;
	#endif
}

size_t CoreArray::SysHandleWrite(TSysHandle Handle, const void* Buffer,
	size_t Count)
{
	#if defined(COREARRAY_PLATFORM_WINDOWS)
		unsigned long rv;
		if (WriteFile(Handle, Buffer, Count, &rv, NULL))
			return rv;
		else
			return 0;
	#else
		ssize_t rv = write(Handle, Buffer, Count);
		return (rv >= 0) ? rv : 0;
	#endif
}

C_Int64 CoreArray::SysHandleSeek(TSysHandle Handle, C_Int64 Offset,
	enum TdSysSeekOrg sk)
{
	#if defined(COREARRAY_PLATFORM_WINDOWS)
		LARGE_INTEGER li;
		li.QuadPart = Offset;

		li.LowPart = SetFilePointer(Handle, li.LowPart, &li.HighPart, sk);
		if (li.LowPart==INVALID_SET_FILE_POINTER && GetLastError()!=0)
			return -1;
		else
			return li.QuadPart;
	#else
		#if defined(COREARRAY_PLATFORM_CYGWIN) || defined(COREARRAY_PLATFORM_MACOS) || defined(COREARRAY_PLATFORM_BSD) || (defined(COREARRAY_PLATFORM_LINUX) && !defined(__GLIBC__))
			// non-glibc Linux (e.g., musl) uses lseek
			return lseek(Handle, Offset, sk);
		#else
			return lseek64(Handle, Offset, sk);
		#endif
	#endif
}

bool CoreArray::SysHandleSetSize(TSysHandle Handle, C_Int64 NewSize)
{
	#if defined(COREARRAY_PLATFORM_WINDOWS)
		if (SysHandleSeek(Handle, NewSize, soBeginning)>=0)
			return SetEndOfFile(Handle);
		else
			return false;
	#else
		#if defined(COREARRAY_PLATFORM_CYGWIN) || defined(COREARRAY_PLATFORM_MACOS) || defined(COREARRAY_PLATFORM_BSD) || (defined(COREARRAY_PLATFORM_LINUX) && !defined(__GLIBC__))
			// non-glibc Linux (e.g., musl) uses ftruncate
			return ftruncate(Handle, NewSize)==0;
		#else
			return ftruncate64(Handle, NewSize)==0;
		#endif
	#endif
}

string CoreArray::TempFileName(const char *prefix, const char *tempdir)
{
#if defined(COREARRAY_USING_R)

	char *fn = R_tmpnam(prefix, tempdir);
	string s(fn);
	free(fn);
	return s;

#else

	string fn;
	if (!tempdir)
		tempdir = "";
	if (*tempdir)
	{
		fn = tempdir;
		// tempdir[strlen(tempdir)] indexes the NUL terminator; use the last
		// character instead. Only append a separator if the directory path
		// does not already end with one.
		const size_t tlen = strlen(tempdir);
		if (tlen > 0 && tempdir[tlen - 1] != sFileSep[0])
			fn.append(sFileSep);
	}
	if (prefix) fn.append(prefix);

#if defined(COREARRAY_PLATFORM_WINDOWS)
	// Checked *before* COREARRAY_PLATFORM_UNIX: on Cygwin-style builds
	// both macros may be defined, and we want the Windows-native API path
	// to win there.
	char tmpDir[MAX_PATH];
	if (!tempdir || !*tempdir)
	{
		DWORD len = GetTempPathA(MAX_PATH, tmpDir);
		if (len == 0 || len >= MAX_PATH)
			throw ErrOSError("Failed to get temporary directory.");
		tempdir = tmpDir;
	}
	char tmpFile[MAX_PATH];
	if (GetTempFileNameA(tempdir, prefix ? prefix : "tmp", 0, tmpFile) == 0)
		throw ErrOSError("No suitable temporary file name.");
	return string(tmpFile);

#else

	// mkstemp() needs six trailing uppercase X (lowercase fails on glibc)
	fn.append("XXXXXX");
	// mkstemp requires a writable char array
	vector<char> tpl(fn.begin(), fn.end());
	tpl.push_back('\0');
	int fd = mkstemp(&tpl[0]);
	if (fd == -1)
		throw ErrOSError("No suitable temporary file name.");
	close(fd);
	return string(&tpl[0]);

#endif

#endif
}

bool CoreArray::FileExists(const string &FileName)
{
	struct stat sb;
	return (stat(FileName.c_str(), &sb) == 0);
}

#if defined(COREARRAY_PLATFORM_WINDOWS)
/// get the information identifying a file, stat() gives no file ID on Windows
static bool GetFileInfo(const string &FileName, BY_HANDLE_FILE_INFORMATION &Info)
{
	// no access right is needed, so it works if the file has been opened
	HANDLE H = CreateFileA(FileName.c_str(), 0,
		FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
		OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
	if (H == INVALID_HANDLE_VALUE) return false;
	bool ok = (GetFileInformationByHandle(H, &Info) != 0);
	CloseHandle(H);
	return ok;
}
#endif

bool CoreArray::IsSameFile(const string &FileName1, const string &FileName2)
{
#if defined(COREARRAY_PLATFORM_WINDOWS)
	BY_HANDLE_FILE_INFORMATION f1, f2;
	return GetFileInfo(FileName1, f1) && GetFileInfo(FileName2, f2) &&
		(f1.dwVolumeSerialNumber == f2.dwVolumeSerialNumber) &&
		(f1.nFileIndexHigh == f2.nFileIndexHigh) &&
		(f1.nFileIndexLow == f2.nFileIndexLow);
#else
	struct stat f1, f2;
	return (stat(FileName1.c_str(), &f1) == 0) &&
		(stat(FileName2.c_str(), &f2) == 0) &&
		(f1.st_dev == f2.st_dev) && (f1.st_ino == f2.st_ino);
#endif
}

int CoreArray::FileRemove(const string &FileName)
{
#if defined(COREARRAY_PLATFORM_WINDOWS)
	// The C runtime remove() interprets bytes in the ANSI codepage, not
	// UTF-8. Convert to UTF-16 and use the wide variant for non-ASCII names.
	UTF16String w = UTF8ToUTF16(UTF8String(FileName.begin(), FileName.end()));
	if (_wremove((const wchar_t*)w.c_str()) != 0)
		return errno;
	return 0;
#else
	if (remove(FileName.c_str()) != 0)
		return errno;
	return 0;
#endif
}

int CoreArray::FileRename(const string &OldName, const string &NewName)
{
#if defined(COREARRAY_PLATFORM_WINDOWS)
	UTF16String w_old = UTF8ToUTF16(UTF8String(OldName.begin(), OldName.end()));
	UTF16String w_new = UTF8ToUTF16(UTF8String(NewName.begin(), NewName.end()));
	if (_wrename((const wchar_t*)w_old.c_str(), (const wchar_t*)w_new.c_str()) != 0)
		return errno;
	return 0;
#else
	if (rename(OldName.c_str(), NewName.c_str()) != 0)
		return errno;
	return 0;
#endif
}


// =========================================================================
// System Error information
// =========================================================================

int CoreArray::GetLastOSError()
{
	#if defined(COREARRAY_PLATFORM_WINDOWS)
		return GetLastError();
	#else
		return errno;
	#endif
}

#if !defined(COREARRAY_PLATFORM_WINDOWS) && defined(COREARRAY_PLATFORM_UNIX)
/// The XSI strerror_r() returns 0 on success and leaves the message in `buf`
__attribute__((unused))
static inline const char *strerror_r_msg(int rv, char *buf, size_t size,
	int err)
{
	if (rv != 0 && buf[0] == '\0')
		snprintf(buf, size, "errno %d", err);
	return buf;
}

/// The GNU strerror_r() returns the message, which may be a static string
__attribute__((unused))
static inline const char *strerror_r_msg(const char *rv, char *, size_t, int)
{
	return rv ? rv : "unknown error";
}
#endif

string CoreArray::SysErrMessage(int err)
{
	#if defined(COREARRAY_PLATFORM_WINDOWS)
		char buf[1024];
		memset((void*)buf, 0, sizeof(buf));
		FormatMessage(
			FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS |
			FORMAT_MESSAGE_ARGUMENT_ARRAY, NULL, err, 0,
			buf, sizeof(buf), NULL);
		return string(buf);
	#elif defined(COREARRAY_PLATFORM_UNIX)
		// strerror() is not thread-safe; worker threads calling
		// LastSysErrMsg() concurrently could otherwise see interleaved or
		// overwritten messages. Use strerror_r() with a private buffer.
		// Sized to match the Windows FormatMessage branch so that localized
		// (non-English) messages are unlikely to be truncated; POSIX does
		// not bound strerror output length and both strerror_r variants
		// are safe on overflow (XSI returns ERANGE, GNU truncates).
		// Which variant <string.h> declares depends on the C library, not
		// only on _GNU_SOURCE (g++ always defines it, but musl has no GNU
		// variant), so overload resolution on the return type picks the
		// handler instead of a preprocessor test.
		char buf[1024];
		buf[0] = '\0';
		return string(strerror_r_msg(strerror_r(err, buf, sizeof(buf)),
			buf, sizeof(buf), err));
	#endif
}

string CoreArray::LastSysErrMsg()
{
	return SysErrMessage(GetLastOSError());
}


// =========================================================================
// CPU functions
// =========================================================================

int CoreArray::Mach::GetCPU_NumOfCores()
{
#if defined(COREARRAY_PLATFORM_WINDOWS)

	SYSTEM_INFO info;
	info.dwNumberOfProcessors = 0;
	GetSystemInfo(&info);
	return info.dwNumberOfProcessors;

#elif defined(COREARRAY_PLATFORM_CYGWIN)

	const char * p = getenv("NUMBER_OF_PROCESSORS");
	if (p)
	{
		int rv = atoi(p);
		if (rv < 0) rv = 0;
		return rv;
	} else
		return 0;

#elif defined(COREARRAY_PLATFORM_UNIX)

	#ifdef _SC_NPROCESSORS_ONLN
		int n = sysconf(_SC_NPROCESSORS_ONLN);
		if (n < 0) n = 0;
		return n;
	#else
		return 0;
	#endif

#else
	return 0;
#endif
}


#if defined(COREARRAY_PLATFORM_WINDOWS)

	enum MY_LOGICAL_PROCESSOR_RELATIONSHIP {
		My_RelationProcessorCore = 0,
		My_RelationNumaNode,
		My_RelationCache,
		My_RelationProcessorPackage
	};

	enum MY_PROCESSOR_CACHE_TYPE {
		My_CacheUnified = 0,
		My_CacheInstruction,
		My_CacheData,
		My_CacheTrace
	};

	struct MY_CACHE_DESCRIPTOR {
		BYTE   Level;
		BYTE   Associativity;
		WORD   LineSize;
		DWORD  Size;
		MY_PROCESSOR_CACHE_TYPE Type;
	};

	typedef struct {
		ULONG_PTR   ProcessorMask;
		MY_LOGICAL_PROCESSOR_RELATIONSHIP Relationship;
		union {
			struct {
				BYTE  Flags;
			} ProcessorCore;
			struct {
				DWORD NodeNumber;
			} NumaNode;
			MY_CACHE_DESCRIPTOR Cache;
			ULONGLONG  Reserved[2];
		} DUMMYUNIONNAME;
	} MY_SYSTEM_LOGICAL_PROCESSOR_INFORMATION,
	*MY_PSYSTEM_LOGICAL_PROCESSOR_INFORMATION;

	typedef BOOL (WINAPI *LPFN_GLPI)(
		MY_PSYSTEM_LOGICAL_PROCESSOR_INFORMATION, PDWORD);

#endif


C_UInt64 CoreArray::Mach::GetCPU_LevelCache(int level)
{
	if (level < 0) return 0;

#if defined(COREARRAY_PLATFORM_WINDOWS)

	LPFN_GLPI glpi;
	BOOL done = FALSE;
	MY_PSYSTEM_LOGICAL_PROCESSOR_INFORMATION buffer = NULL;
	MY_PSYSTEM_LOGICAL_PROCESSOR_INFORMATION ptr = NULL;
	DWORD returnLength = 0;
	DWORD byteOffset = 0;
	DWORD rv = 0;

	glpi = (LPFN_GLPI)GetProcAddress(
		GetModuleHandle("kernel32"), "GetLogicalProcessorInformation");
	if (glpi == NULL) return 0;

	while (!done)
	{
		DWORD rc = glpi(buffer, &returnLength);
		if (rc == FALSE)
		{
			if (GetLastError() == ERROR_INSUFFICIENT_BUFFER)
			{
				if (buffer) free(buffer);
				buffer = (MY_PSYSTEM_LOGICAL_PROCESSOR_INFORMATION)malloc(returnLength);
				if (buffer == NULL) return 0;
			} else
				return 0;
		} else
			done = TRUE;
	}

	ptr = buffer;
	while (byteOffset + sizeof(MY_SYSTEM_LOGICAL_PROCESSOR_INFORMATION) <= returnLength)
	{
		if (ptr->Relationship == My_RelationCache)
		{
			// Cache data is in ptr->Cache, one CACHE_DESCRIPTOR structure for each cache.
			if (ptr->Cache.Level == level)
			{
				if ((rv == 0) || (ptr->Cache.Size < rv))
					rv = ptr->Cache.Size;
			}
		}
		byteOffset += sizeof(MY_SYSTEM_LOGICAL_PROCESSOR_INFORMATION);
		ptr++;
	}

	free(buffer);
	return rv;

#elif defined(COREARRAY_PLATFORM_BSD) || defined(COREARRAY_PLATFORM_MACOS)

	string nm;
	switch (level)
	{
		case 0:  nm = "hw.l1icachesize"; break;
		case 1:  nm = "hw.l1dcachesize"; break;
		default: nm = Format("hw.l%dcachesize", level);
	}
	uint64_t count = 0;
	size_t size = sizeof(count);
	if (sysctlbyname(nm.c_str(), &count, &size, NULL, 0) == -1)
		return 0;
	else
		return count;

#elif defined(COREARRAY_PLATFORM_LINUX)

	FILE *f = fopen(Format(
		"/sys/devices/system/cpu/cpu0/cache/index%d/size", level).c_str(), "r");
	if (!f) return 0;
	int x = 0;
	if (fscanf(f, "%d", &x) == 1)
	{
		// The sysfs entry is always of the form "<num>K" or "<num>M"
		// (e.g. "32K"). If the unit is missing or unrecognised report 0
		// rather than raw `x`, because returning raw `x` would be bytes on
		// one path and kilobytes on the other — a silent unit mismatch.
		char ch = 0;
		int got = fscanf(f, "%c", &ch);
		fclose(f);
		if (got == 1)
		{
			if (ch == 'K' || ch == 'k')
				return C_UInt64(x) * 1024;
			if (ch == 'M' || ch == 'm')
				return C_UInt64(x) * 1024 * 1024;
		}
		return 0;
	} else {
		fclose(f);
		return 0;
	}

#else

	if (level != 2) return 0;

	char line[200];
	FILE *f = fopen("/proc/cpuinfo", "r");
	if (!f) return 0;
	int rv_cache = 0;
	memset(line, 0, sizeof(line));

	// analyze
	while (fgets(line, 200, f) != NULL)
	{
		char *s, *value;
		// NOTE: the ':' is the only character we can rely on
		if (!(value = strchr(line, ':')))
			continue;
		// terminate the valuename
		s = value - 1;
		while ((s >= line) && ((*s == ' ') || (*s == '\t'))) s--;
		*(s + 1) = '\0';
		// and strip leading spaces from value
		value += 1;
		while (*value == ' ') value++;
		if ((s = strchr(value,'\n'))) *s='\0';

		if (!strcasecmp(line, "cache size"))
		{
			// cache size ...
			int x;
			if (sscanf(value, "%d", &x))
				rv_cache = x*1024;
			else
				rv_cache = 0;
			break;
		}
	}
	fclose(f);
	return rv_cache;

#endif
}


TProcessID CoreArray::GetCurrentProcessID()
{
#if defined(COREARRAY_PLATFORM_WINDOWS)
	return GetCurrentProcessId();
#else
	return getpid();
#endif
}



// =========================================================================
// CdThreadMutex
// =========================================================================

#ifdef COREARRAY_POSIX_THREAD
static const char *ERR_PTHREAD = "'%s' returns an error code (%d).";
#endif

CdThreadMutex::CdThreadMutex()
{
#if defined(COREARRAY_POSIX_THREAD)

   	int v = pthread_mutex_init(&mutex, NULL);
   	if (v != 0)
   		throw ErrOSError(ERR_PTHREAD, "pthread_mutex_init", v);

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	InitializeCriticalSection(&mutex);

#endif
}

CdThreadMutex::~CdThreadMutex()
{
#if defined(COREARRAY_POSIX_THREAD)
	pthread_mutex_destroy(&mutex);
#elif defined(COREARRAY_PLATFORM_WINDOWS)
	DeleteCriticalSection(&mutex);
#endif
}

void CdThreadMutex::Lock()
{
#if defined(COREARRAY_POSIX_THREAD)

	int v = pthread_mutex_lock(&mutex);
	if (v != 0)
		throw ErrOSError(ERR_PTHREAD, "pthread_mutex_lock", v);

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	EnterCriticalSection(&mutex);

#endif
}

void CdThreadMutex::Unlock()
{
#if defined(COREARRAY_POSIX_THREAD)

	int v = pthread_mutex_unlock(&mutex);
	if (v != 0)
		throw ErrOSError(ERR_PTHREAD, "pthread_mutex_unlock", v);

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	LeaveCriticalSection(&mutex);

#endif
}

bool CdThreadMutex::TryLock()
{
#if defined(COREARRAY_POSIX_THREAD)

	return (pthread_mutex_trylock(&mutex) == 0);

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	return (TryEnterCriticalSection(&mutex) != 0);

#endif
}



// =========================================================================
// CdThreadCondition
// =========================================================================

CdThreadCondition::CdThreadCondition()
{
#if defined(COREARRAY_POSIX_THREAD)

	int v = pthread_cond_init(&cond, NULL);
	if (v != 0)
		throw ErrOSError(ERR_PTHREAD, "pthread_cond_init", v);

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	static const char *ERR_CONDITION =
		"Internal error when initializing CdThreadCondition.";

	cond.waiter_count = 0;
	InitializeCriticalSection(&cond.waiter_count_mutex);

	// initialize the events
	cond.events[0] = CreateEvent(NULL, FALSE, FALSE, NULL);
	if (cond.events[0] == NULL)
		throw ErrOSError(ERR_CONDITION);
	cond.events[1] = CreateEvent(NULL, TRUE, FALSE, NULL);
	if (cond.events[1] == NULL)
	{
		CloseHandle(cond.events[0]);
		throw ErrOSError(ERR_CONDITION);
	}

#endif
}

CdThreadCondition::~CdThreadCondition()
{
#if defined(COREARRAY_POSIX_THREAD)

	pthread_cond_destroy(&cond);

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	if (cond.events[0] != NULL)
		CloseHandle(cond.events[0]);
	if (cond.events[1] != NULL)
		CloseHandle(cond.events[1]);
	DeleteCriticalSection(&cond.waiter_count_mutex);

#endif
}

void CdThreadCondition::Signal()
{
#if defined(COREARRAY_POSIX_THREAD)

	int v = pthread_cond_signal(&cond);
	if (v != 0)
		throw ErrOSError(ERR_PTHREAD, "pthread_cond_signal", v);

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	EnterCriticalSection(&cond.waiter_count_mutex);
	bool has_any_waiter = (cond.waiter_count > 0);
	LeaveCriticalSection(&cond.waiter_count_mutex);

	if (has_any_waiter)
	{
		if (SetEvent(cond.events[0]) == 0)
			RaiseLastOSError<ErrOSError>();
	}

#endif
}

void CdThreadCondition::Broadcast()
{
#if defined(COREARRAY_POSIX_THREAD)

	int v = pthread_cond_broadcast(&cond);
	if (v != 0)
		throw ErrOSError(ERR_PTHREAD, "pthread_cond_broadcast", v);

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	EnterCriticalSection(&cond.waiter_count_mutex);
	bool has_any_waiter = (cond.waiter_count > 0);
	LeaveCriticalSection(&cond.waiter_count_mutex);

	if (has_any_waiter)
	{
		if (SetEvent(cond.events[1]) == 0)
			RaiseLastOSError<ErrOSError>();
	}

#endif
}

void CdThreadCondition::Wait(CdThreadMutex &mutex)
{
#if defined(COREARRAY_POSIX_THREAD)

	int v = pthread_cond_wait(&cond, &mutex.mutex);
	if (v != 0)
		throw ErrOSError(ERR_PTHREAD, "pthread_cond_wait", v);

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	// increase the number of waiters
	EnterCriticalSection(&cond.waiter_count_mutex);
	cond.waiter_count ++;
	LeaveCriticalSection(&cond.waiter_count_mutex);

	// release the mutex object
	mutex.Unlock();

	// wait for either event to become signaled
	DWORD rv = WaitForMultipleObjects(2, cond.events, FALSE, INFINITE);
	if (rv == WAIT_TIMEOUT)
		throw ErrOSError("condition object wait time out.");
	else if (rv == WAIT_FAILED)
		RaiseLastOSError<ErrOSError>();

	// check if we are the last waiter
	EnterCriticalSection(&cond.waiter_count_mutex);
	cond.waiter_count --;
	bool IsLast = (rv == (WAIT_OBJECT_0 + 1)) && (cond.waiter_count == 0);
	LeaveCriticalSection(&cond.waiter_count_mutex);

	// reset the event if last waiter
	if (IsLast)
	{
		if (ResetEvent(cond.events[1]) == 0)
			RaiseLastOSError<ErrOSError>();
	}

	// Re-acquire the mutex
	mutex.Lock();

#endif
}



// =========================================================================
// CdThreadSuspending
// =========================================================================

CdThreadsSuspending::CdThreadsSuspending()
{ }

CdThreadsSuspending::~CdThreadsSuspending()
{
    WakeUp();
}

void CdThreadsSuspending::Suspend()
{
	mutex.Lock();
	threshold.Wait(mutex);
	mutex.Unlock();
}

void CdThreadsSuspending::WakeUp()
{
	mutex.Lock();
	threshold.Broadcast();
	mutex.Unlock();
}



// =========================================================================
// CdThread
// =========================================================================

#if defined(COREARRAY_POSIX_THREAD)

	extern "C" void* COREARRAY_CALL_ALIGN ThreadWrap1(void *lpParameter)
	{
		CdThread *p = (CdThread*)lpParameter;
		ssize_t rd = p->RunThreadSafe();
		return (void*)rd;
	}

	extern "C" void* COREARRAY_CALL_ALIGN ThreadWrap2(void *lpParameter)
	{
		TdThreadData *p = (TdThreadData*)lpParameter;
		int &rv = p->thread->ExitCode();
		try {
			rv = (*p->proc)(p->thread, p->Data);
		}
		catch (exception &E) {
    		p->thread->ErrorInfo() = E.what();
			rv = -1;
		}
		catch (...) {
			rv = -1;
		}
		ssize_t rd = rv;
		return (void*)rd;
	}

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	extern "C" DWORD WINAPI COREARRAY_CALL_ALIGN ThreadWrap1(LPVOID lpParameter)
	{
		CdThread *p = (CdThread*)lpParameter;
		return p->RunThreadSafe();
	}

	extern "C" DWORD WINAPI COREARRAY_CALL_ALIGN ThreadWrap2(LPVOID lpParameter)
	{
		TdThreadData *p = (TdThreadData*)lpParameter;
		int &rv = p->thread->ExitCode();
		try {
			rv = (*p->proc)(p->thread, p->Data);
		}
		catch (exception &E) {
	    	p->thread->ErrorInfo() = E.what();
			rv = -1;
		}
		catch (...) {
			rv = -1;
		}
		return rv;
	}

#endif


CdThread::CdThread()
{
	terminated = false;
	fExitCode = 0;
	vPrivate = NULL;
	memset(&thread, 0, sizeof(thread));
}

CdThread::CdThread(TdThreadProc proc, void *Data)
{
	terminated = false;
	fExitCode = 0;
	vPrivate = NULL;
	memset(&thread, 0, sizeof(thread));
	vData.thread = this; vData.proc = proc; vData.Data = Data;
	_BeginThread();
}

CdThread::~CdThread()
{
	// no exception from a destructor, which would terminate the program; call
	// EndThread() before to get the error
	try {
		Terminate();
		EndThread();
		// not deleted if the thread could not be joined, it may still use it
		if (vPrivate) delete vPrivate;
	} catch (...) { }
	Done();
}

void CdThread::Done()
{
#if defined(COREARRAY_POSIX_THREAD)

	if (thread)
	{
		pthread_detach(thread);
		thread = 0;
	}

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	if (thread.Handle != NULL)
	{
		CloseHandle(thread.Handle);
		thread.Handle = NULL;
	}

#endif
}

void CdThread::BeginThread()
{
#if defined(COREARRAY_POSIX_THREAD)

	if (!thread)
	{
		int v = pthread_create(&thread, NULL, ThreadWrap1, (void*)this);
		if (v != 0)
		{
			// the thread ID is undefined after a failure, it should not be joined
			thread = 0;
			throw ErrThread(ERR_PTHREAD, "pthread_create", v);
		}
	} else
    	throw ErrThread("BeginThread");

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	if (thread.Handle == NULL)
	{
		SECURITY_ATTRIBUTES attr;
			attr.nLength = sizeof(attr);
			attr.lpSecurityDescriptor = NULL;
			// Do not let child processes inherit worker thread handles;
			// they should be private to this process.
			attr.bInheritHandle = FALSE;
		thread.Handle = CreateThread(&attr, 0, ThreadWrap1, (void*)this,
			0, &thread.ThreadID);
		if (thread.Handle == NULL)
			RaiseLastOSError<ErrThread>();
	} else
		throw ErrThread("BeginThread");

#endif
}

void CdThread::_BeginThread()
{
#if defined(COREARRAY_POSIX_THREAD)

	if (!thread)
	{
		int v = pthread_create(&thread, NULL, ThreadWrap2, (void*)&vData);
		if (v != 0)
		{
			// the thread ID is undefined after a failure, it should not be joined
			thread = 0;
			throw ErrThread(ERR_PTHREAD, "pthread_create", v);
		}
	} else
    	throw ErrThread("_BeginThread");

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	if (thread.Handle == NULL)
	{
		SECURITY_ATTRIBUTES attr;
			attr.nLength = sizeof(attr);
			attr.lpSecurityDescriptor = NULL;
			// Do not let child processes inherit worker thread handles; they
			// should be private to this process.
			attr.bInheritHandle = FALSE;
		thread.Handle = CreateThread(&attr, 0, ThreadWrap2, (void*)&vData,
			0, &thread.ThreadID);
		if (thread.Handle == NULL)
			RaiseLastOSError<ErrThread>();
	} else
		throw ErrThread("_BeginThread");

#endif
}

int CdThread::RunThreadSafe()
{
	try {
		fExitCode = RunThread();
	}
	catch (exception &E) {
    	fErrorInfo = E.what();
		fExitCode = -1;
	}
	catch (const char *E) {
		fErrorInfo = E;
		fExitCode = -1;
	}
	catch (...) {
        fExitCode = -1;
    }
	return fExitCode;
}

int CdThread::RunThread()
{
	return 0;
}

void CdThread::Terminate()
{
	terminated = true;
}

int CdThread::EndThread()
{
#if defined(COREARRAY_POSIX_THREAD)

	if (thread)
	{
		int v = pthread_join(thread, NULL);
		if (v != 0)
			throw ErrThread(ERR_PTHREAD, "pthread_join", v);
		// the thread ID is not valid any more, it should not be detached
		thread = 0;
	}

#elif defined(COREARRAY_PLATFORM_WINDOWS)

	if (thread.Handle != NULL)
	{
		if (WaitForSingleObject(thread.Handle, INFINITE) == WAIT_FAILED)
			RaiseLastOSError<ErrThread>();
		Done();
	}

#endif
	return fExitCode;
}


// ErrCoreArray

void ErrCoreArray::Init(const char *fmt, va_list arglist)
{
	char buf[1024];
	vsnprintf(buf, sizeof(buf), fmt, arglist);
	fMessage = buf;
}
