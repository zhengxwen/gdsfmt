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
 *
 *  A sparse array leaves out its zeros. There are two formats of the data
 *  stream; the values are stored as they are, in little endian.
 *
 *  dSpInt8, ..., dSpReal16U (CdSpvArray), used for new nodes: the stream is
 *  a sequence of records of one kind,
 *
 *    n, v        n zeros followed by the value v, i.e., n + 1 elements
 *
 *  n is a variable-length integer: every byte holds 7 bits, the lowest ones
 *  first, and 0x80 says that another byte follows. It is at most 8 bytes long
 *  (n < 2^56). v is zero only if there is no non-zero value to follow the
 *  zeros, e.g., at the end of the array, or if there are more zeros than one
 *  record can hold.
 *
 *  dSparseInt8, ..., dSparseReal64 (CdSpArray), the format of gdsfmt before
 *  v1.50.4: a record starts with an unsigned 16-bit integer n,
 *
 *    n = 0             the value v follows, standing for one element
 *    0 < n < 0xFFFF    n zeros
 *    n = 0xFFFF        the number of zeros follows, in 6 bytes
 *
 *  In both formats a checkpoint table in a separate block stream lists, in
 *  increasing order, the first element (8 bytes) and the byte offset
 *  (6 bytes) of some records, so that random access starts at the closest
 *  one before the element it wants. The writer keeps one every 65536 records.
**/

#ifndef _HEADER_COREARRAY_SPARSE_GDS_
#define _HEADER_COREARRAY_SPARSE_GDS_

#include "dStruct.h"
#include "dRealGDS.h"
#include <vector>
#include <math.h>
#include <typeinfo>


namespace CoreArray
{
	using namespace std;

	/// Sparse value type, with 16-bit numbers of zeros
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

	/// Sparse value type, with variable-length numbers of zeros
	/** \tparam TYPE  data type, C_Int8, ..., C_Float64, or TReal8, TReal8u,
	 *                TReal16 and TReal16u for packed real numbers
	**/
	template<typename TYPE> struct COREARRAY_DLL_DEFAULT TSpv
	{
		typedef TYPE TType;
	};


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


	/// Traits of the values with variable-length numbers of zeros
	#define COREARRAY_SPV_TRAITS(TYPE, NAME)    \
		template<> struct COREARRAY_DLL_DEFAULT TdTraits< TSpv<TYPE> >: \
			public TdTraits< TSpVal<TYPE> > \
		{ \
			static const char *StreamName() { return "d" NAME; } \
			static const char *TraitName() { return NAME; } \
		};

	COREARRAY_SPV_TRAITS(C_Int8,    "SpInt8")
	COREARRAY_SPV_TRAITS(C_UInt8,   "SpUInt8")
	COREARRAY_SPV_TRAITS(C_Int16,   "SpInt16")
	COREARRAY_SPV_TRAITS(C_UInt16,  "SpUInt16")
	COREARRAY_SPV_TRAITS(C_Int32,   "SpInt32")
	COREARRAY_SPV_TRAITS(C_UInt32,  "SpUInt32")
	COREARRAY_SPV_TRAITS(C_Int64,   "SpInt64")
	COREARRAY_SPV_TRAITS(C_UInt64,  "SpUInt64")
	COREARRAY_SPV_TRAITS(C_Float32, "SpReal32")
	COREARRAY_SPV_TRAITS(C_Float64, "SpReal64")

	#undef COREARRAY_SPV_TRAITS


	/// Traits of 8-bit sparse packed real number (signed int)
	/** A record stores an 8-bit integer i for the value i*Scale, where
	 *  i = -128 stands for NaN.
	**/
	template<> struct COREARRAY_DLL_DEFAULT TdTraits< TSpv<TReal8> >
	{
		typedef C_Float64 TType;
		typedef C_Int8 ElmType;

		static const int trVal = COREARRAY_TR_SPARSE_REAL;
		static const unsigned BitOf = 8u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svCustomFloat;

		static const char *StreamName() { return "dSpReal8"; }
		static const char *TraitName() { return StreamName()+1; }

		COREARRAY_INLINE static C_Float64 Min() { return DBL_MIN; }
		COREARRAY_INLINE static C_Float64 Max() { return DBL_MAX; }

		static C_Float64 InitialScale() { return 0.01; }
		static const C_Int8 MissingValue = (C_Int8)0x80;
		/// the range of stored integers, MissingValue is left out
		COREARRAY_INLINE static C_Float64 IntMin() { return -127; }
		COREARRAY_INLINE static C_Float64 IntMax() { return 127; }
	};


	/// Traits of 8-bit sparse packed real number (unsigned int)
	/** A record stores an 8-bit integer i for the value i*Scale, where
	 *  i = 255 stands for NaN.
	**/
	template<> struct COREARRAY_DLL_DEFAULT TdTraits< TSpv<TReal8u> >
	{
		typedef C_Float64 TType;
		typedef C_UInt8 ElmType;

		static const int trVal = COREARRAY_TR_SPARSE_REAL;
		static const unsigned BitOf = 8u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svCustomFloat;

		static const char *StreamName() { return "dSpReal8U"; }
		static const char *TraitName() { return StreamName()+1; }

		COREARRAY_INLINE static C_Float64 Min() { return DBL_MIN; }
		COREARRAY_INLINE static C_Float64 Max() { return DBL_MAX; }

		static C_Float64 InitialScale() { return 0.01; }
		static const C_UInt8 MissingValue = 0xFF;
		/// the range of stored integers, MissingValue is left out
		COREARRAY_INLINE static C_Float64 IntMin() { return 0; }
		COREARRAY_INLINE static C_Float64 IntMax() { return 254; }
	};


	/// Traits of 16-bit sparse packed real number (signed int)
	/** A record stores a 16-bit integer i for the value i*Scale, where
	 *  i = -32768 stands for NaN.
	**/
	template<> struct COREARRAY_DLL_DEFAULT TdTraits< TSpv<TReal16> >
	{
		typedef C_Float64 TType;
		typedef C_Int16 ElmType;

		static const int trVal = COREARRAY_TR_SPARSE_REAL;
		static const unsigned BitOf = 16u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svCustomFloat;

		static const char *StreamName() { return "dSpReal16"; }
		static const char *TraitName() { return StreamName()+1; }

		COREARRAY_INLINE static C_Float64 Min() { return DBL_MIN; }
		COREARRAY_INLINE static C_Float64 Max() { return DBL_MAX; }

		static C_Float64 InitialScale() { return 0.0001; }
		static const C_Int16 MissingValue = (C_Int16)0x8000;
		/// the range of stored integers, MissingValue is left out
		COREARRAY_INLINE static C_Float64 IntMin() { return -32767; }
		COREARRAY_INLINE static C_Float64 IntMax() { return 32767; }
	};


	/// Traits of 16-bit sparse packed real number (unsigned int)
	/** A record stores a 16-bit integer i for the value i*Scale, where
	 *  i = 65535 stands for NaN.
	**/
	template<> struct COREARRAY_DLL_DEFAULT TdTraits< TSpv<TReal16u> >
	{
		typedef C_Float64 TType;
		typedef C_UInt16 ElmType;

		static const int trVal = COREARRAY_TR_SPARSE_REAL;
		static const unsigned BitOf = 16u;
		static const bool IsPrimitive = true;
		static const C_SVType SVType = svCustomFloat;

		static const char *StreamName() { return "dSpReal16U"; }
		static const char *TraitName() { return StreamName()+1; }

		COREARRAY_INLINE static C_Float64 Min() { return DBL_MIN; }
		COREARRAY_INLINE static C_Float64 Max() { return DBL_MAX; }

		static C_Float64 InitialScale() { return 0.0001; }
		static const C_UInt16 MissingValue = 0xFFFF;
		/// the range of stored integers, MissingValue is left out
		COREARRAY_INLINE static C_Float64 IntMin() { return 0; }
		COREARRAY_INLINE static C_Float64 IntMax() { return 65534; }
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


	template<typename SP_TYPE> class CdSpvArray;
	template<typename SP_TYPE> class CdSpvPackedReal;

	namespace _INTERNAL
	{
		/// the largest size of a variable-length number of zeros in bytes
		const int SPV_MAX_SIZE = 8;
		/// the largest number of zeros in a record
		const C_Int64 SPV_MAX_ZERO = (C_Int64(1) << (7*SPV_MAX_SIZE)) - 1;

		/// read the number of zeros in front of the value of a record
		inline static C_Int64 SPV_ReadZero(BYTE_LE<CdAllocator> &SS, int &sz)
		{
			C_UInt8 b; SS >> b;
			C_Int64 v = b & 0x7F;
			sz = 1;
			for (; b & 0x80; sz++)
			{
				if (sz >= SPV_MAX_SIZE)
					throw ErrArray("Invalid number of zeros in a sparse array.");
				SS >> b;
				v |= C_Int64(b & 0x7F) << (7*sz);
			}
			return v;
		}

		/// store the number of zeros to a buffer, and return its size
		inline static int SPV_StoreZero(C_UInt8 *p, C_Int64 n)
		{
			int sz = 0;
			for (; n > 0x7F; n >>= 7) p[sz++] = C_UInt8(n & 0x7F) | 0x80;
			p[sz++] = C_UInt8(n);
			return sz;
		}


		/// Coding of the values of a sparse array in its record stream
		/** A record holds one value of TdTraits<SP_TYPE>::ElmType. Load turns
		 *  it into the value in memory, Store turns a value in memory into it.
		**/
		template<typename SP_TYPE> struct COREARRAY_DLL_DEFAULT SPV_CODEC
		{
			typedef typename TdTraits<SP_TYPE>::ElmType TStore;

			/// what the container contributes, fetched once before a run of values
			struct TParam
			{
				TParam(CdSpvArray<SP_TYPE> *) { }
			};

			/// the value in memory
			template<typename MEM_TYPE>
				static COREARRAY_INLINE MEM_TYPE Load(const TParam &, TStore v)
			{
				return VAL_CONVERT(MEM_TYPE, TStore, v);
			}

			/// the value in a record; false if v is a zero, which is counted
			/// instead of written
			template<typename MEM_TYPE>
				static COREARRAY_INLINE bool Store(const TParam &, MEM_TYPE v,
					TStore &out)
			{
				if (IS_ZERO(v)) return false;
				out = VAL_CONVERT(TStore, MEM_TYPE, v);
				return !IS_ZERO(out);
			}
		};


		/// Coding of a packed real number: a stored integer i is the value i*Scale
		/** The offset is zero, so that an element the sparse structure leaves
		 *  out and a value that rounds to the integer 0 both read as 0.
		**/
		template<typename SP_TYPE> struct COREARRAY_DLL_DEFAULT SPV_PACKED_CODEC
		{
			typedef TdTraits<SP_TYPE> Traits;
			typedef typename Traits::ElmType TStore;

			struct TParam
			{
				C_Float64 Scale, InvScale;
				TParam(CdSpvArray<SP_TYPE> *p)
				{
					CdSpvPackedReal<SP_TYPE> *h =
						static_cast<CdSpvPackedReal<SP_TYPE>*>(p);
					Scale = h->Scale();
					InvScale = h->InvScale();
				}
			};

			template<typename MEM_TYPE>
				static COREARRAY_INLINE MEM_TYPE Load(const TParam &prm, TStore v)
			{
				return VAL_CONV_FROM_F64(MEM_TYPE,
					(v != Traits::MissingValue) ? (v * prm.Scale) : NaN);
			}

			template<typename MEM_TYPE>
				static COREARRAY_INLINE bool Store(const TParam &prm, MEM_TYPE v,
					TStore &out)
			{
				double d = round(VAL_CONV_TO_F64(MEM_TYPE, v) * prm.InvScale);
				if (IsFinite(d) && (Traits::IntMin() <= d) && (d <= Traits::IntMax()))
				{
					if (d == 0) return false;
					out = (TStore)d;
				} else
					out = Traits::MissingValue;
				return true;
			}
		};

		template<> struct COREARRAY_DLL_DEFAULT SPV_CODEC< TSpv<TReal8> >:
			public SPV_PACKED_CODEC< TSpv<TReal8> > { };
		template<> struct COREARRAY_DLL_DEFAULT SPV_CODEC< TSpv<TReal8u> >:
			public SPV_PACKED_CODEC< TSpv<TReal8u> > { };
		template<> struct COREARRAY_DLL_DEFAULT SPV_CODEC< TSpv<TReal16> >:
			public SPV_PACKED_CODEC< TSpv<TReal16> > { };
		template<> struct COREARRAY_DLL_DEFAULT SPV_CODEC< TSpv<TReal16u> >:
			public SPV_PACKED_CODEC< TSpv<TReal16u> > { };
	}


	// =====================================================================
	// Sparse integer/real number classes of GDS format
	// =====================================================================

	/// Selection of successive elements in a sparse array
	/** It is prepared once for all runs of elements having the same selection,
	 *  e.g., the columns of a matrix, so that only the elements stored in the
	 *  file have to be looked up when a run is read.
	**/
	class COREARRAY_DLL_DEFAULT CdSpSelection
	{
	public:
		/// constructor
		/** \param sel    the selection of n elements, or NULL for all **/
		CdSpSelection(const C_BOOL *sel, int n);

		/// the first selected element
		inline int Start() const { return fStart; }
		/// the number of elements from the first to the last selected one
		inline int Length() const { return fLength; }
		/// the number of selected elements
		inline int Count() const { return fCount; }

		/// the index of element i among the selected ones, or -1 if not selected
		/** i should be between the first and the last selected element. **/
		inline int Index(int i) const
		{
			if (fBlock.empty()) return i - fStart;
			i -= fStart;
			const TBlock &B = fBlock[i >> 6];
			const C_UInt64 bit = C_UInt64(1) << (i & 0x3F);
			return (B.Bits & bit) ? B.Count + NumBit(B.Bits & (bit - 1)) : -1;
		}

	private:
		/// 64 elements
		struct TBlock
		{
			C_UInt64 Bits;  ///< bit i is set if the i-th element is selected
			int Count;      ///< the number of selected elements before the block
		};
		int fStart, fLength, fCount;
		vector<TBlock> fBlock;  ///< empty if all of fLength elements are selected

		/// the number of bits set
		inline static int NumBit(C_UInt64 v)
		{
			v -= (v >> 1) & 0x5555555555555555ULL;
			v = (v & 0x3333333333333333ULL) + ((v >> 2) & 0x3333333333333333ULL);
			v = (v + (v >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
			return int((v * 0x0101010101010101ULL) >> 56);
		}
	};


	/// Extended sparse structure
	class COREARRAY_DLL_DEFAULT CdSpExStruct
	{
	public:
		/// constructor
		CdSpExStruct(int sz);
		/// destructor
		virtual ~CdSpExStruct() { }

		/// read a matrix in a form of compressed sparse structure (nrow=cnt2, ncol=cnt1)
		virtual void SpRead(int st1, int st2, int cnt1, int cnt2,
			const C_BOOL *sel1, const C_BOOL *sel2,
			vector<int> &out_i, vector<int> &out_p, vector<double> &out_x,
			int &out_ncol, int &out_nrow) = 0;

		/// read the non-zero values of successive elements starting from st
		/** \param sel    the selection of the elements
		 *  \param out_i  the indices of the values among the selected elements
		 *  \param out_x  the values; a stored integer of more than 32 bits
		 *                might be converted to zero
		**/
		virtual void SpReadRun(C_Int64 st, const CdSpSelection &sel,
			vector<int> &out_i, vector<C_Int32> &out_x) = 0;
		/// read the non-zero values of successive elements starting from st
		virtual void SpReadRun(C_Int64 st, const CdSpSelection &sel,
			vector<int> &out_i, vector<double> &out_x) = 0;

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
		virtual void SpWriteZero(CdAllocator &Allocator) = 0;
		/// set stream position according to the index
		/** The cursor is at the beginning of the record holding element idx. **/
		virtual void SpSetPos(C_Int64 idx, CdAllocator &Allocator,
			C_Int64 TotalCount) = 0;
		/// SpWriteZero() of the format with 16-bit numbers of zeros
		void Sp16WriteZero(CdAllocator &Allocator);
		/// SpSetPos() of the format with 16-bit numbers of zeros
		void Sp16SetPos(C_Int64 idx, CdAllocator &Allocator, C_Int64 TotalCount);
		/// SpWriteZero() of the format with variable-length numbers of zeros
		void SpvWriteZero(CdAllocator &Allocator);
		/// SpSetPos() of the format with variable-length numbers of zeros
		void SpvSetPos(C_Int64 idx, CdAllocator &Allocator, C_Int64 TotalCount);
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
		/// the largest possible number of records from the last checkpoint to Pos
		C_Int64 SpMaxNumRecord(SIZE64 Pos, int MinSize);
		/// keep the first Num of TotalCount elements, Num < TotalCount
		void SpTruncate(C_Int64 Num, CdAllocator &Allocator,
			C_Int64 TotalCount);
		/// remove what the stream holds after TotalCount elements
		void SpTrimTail(CdAllocator &Allocator, C_Int64 TotalCount);
		/// keep the first Num checkpoints
		void SpResizeIndex(C_Int64 Num);

	private:
		/// move forward to the last checkpoint not after element idx, if any
		inline void SpFindIndex(C_Int64 idx);
		/// load array indices for random access
		inline void LoadArrayIndex();
	};


	/// Container of sparse integer/real number, whatever the format is
	/** \tparam SP_TYPE    should be TSpVal<TYPE> or TSpv<TYPE>
	**/
	template<typename SP_TYPE>
		class COREARRAY_DLL_DEFAULT CdSpArrayBase:
			public CdArray<SP_TYPE>, public CdSpExStruct
	{
	public:
		typedef SP_TYPE ElmType;
		/// the type of the value held in a record
		typedef typename TdTraits<ElmType>::ElmType ElmTypeEx;

		/// constructor
		CdSpArrayBase(): CdArray<SP_TYPE>(1), CdSpExStruct(sizeof(ElmTypeEx)) { }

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
					const CdSpSelection sel(sel1, cnt1);
					CdIterator I = this->IterBegin();
					I.Ptr = st1;
					read_sp(I, sel, out_i, out_x);
					// single column: its CSC pointer ends at the total number of
					// non-zeros (was hard-coded to 1, dropping all but the first).
					out_p.push_back((int)out_x.size());
					out_ncol = 1;
					out_nrow = sel.Count();
					break;
				}
			case 2:
				{
					SpWriteZero(this->fAllocator);
					out_i.clear(); out_p.clear(); out_x.clear();
					out_p.push_back(0);
					const CdSpSelection sel(sel2, cnt2);
					CdIterator I = this->IterBegin();
					for (int i1=0; i1 < cnt1; i1++)
					{
						if (!sel1 || sel1[i1])
						{
							I.Ptr = C_Int64(this->fDimension[1].DimLen) *
								(st1 + i1) + st2;
							read_sp(I, sel, out_i, out_x);
							out_p.push_back(out_x.size());
						}
					}
					out_ncol = out_p.size() - 1;
					out_nrow = sel.Count();
					break;
				}
			default:
				throw ErrContainer(
					"CdSpArray<SP_TYPE> should be a vector or matrix.");
			}
		}

		/// read the non-zero values of successive elements starting from st
		virtual void SpReadRun(C_Int64 st, const CdSpSelection &sel,
			vector<int> &out_i, vector<C_Int32> &out_x)
		{
			read_run(st, sel, out_i, out_x);
		}
		/// read the non-zero values of successive elements starting from st
		virtual void SpReadRun(C_Int64 st, const CdSpSelection &sel,
			vector<int> &out_i, vector<double> &out_x)
		{
			read_run(st, sel, out_i, out_x);
		}

		/// set the length of the specified dimension
		virtual void SetDLen(int I, C_Int32 Value)
		{
			this->_SetDLenVarLen(I, Value);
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

		/// read data in a form of sparse structure, the selection starts at I
		virtual void read_sp(CdIterator &I, const CdSpSelection &sel,
			vector<int> &out_i, vector<double> &out_x) = 0;
		/// read data in a form of sparse structure, the selection starts at I
		virtual void read_sp(CdIterator &I, const CdSpSelection &sel,
			vector<int> &out_i, vector<C_Int32> &out_x) = 0;

	private:
		/// SpReadRun() for each type in memory
		template<typename MEM_TYPE>
			void read_run(C_Int64 st, const CdSpSelection &sel,
				vector<int> &out_i, vector<MEM_TYPE> &out_x)
		{
			if (st<0 || sel.Start()+sel.Length()>this->fTotalCount-st)
				throw ErrContainer("Invalid input in SpReadRun()");
			SpWriteZero(this->fAllocator);
			out_i.clear(); out_x.clear();
			CdIterator I = this->IterBegin();
			I.Ptr = st;
			read_sp(I, sel, out_i, out_x);
		}
	};


	/// Container of sparse integer/real number with 16-bit numbers of zeros
	/** It is for the nodes created by gdsfmt before v1.50.4.
	 *  \tparam SP_TYPE    should be TSpInt8, ..., TSpUInt64, TSpReal32, TSpReal64
	**/
	template<typename SP_TYPE>
		class COREARRAY_DLL_DEFAULT CdSpArray: public CdSpArrayBase<SP_TYPE>
	{
	public:
		template<typename ALLOC_TYPE, typename MEM_TYPE> friend struct ALLOC_FUNC;

		typedef typename CdSpArrayBase<SP_TYPE>::ElmTypeEx ElmTypeEx;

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
		/// write if the number of zero > 0
		virtual void SpWriteZero(CdAllocator &Allocator)
		{
			this->Sp16WriteZero(Allocator);
		}

		/// set stream position according to the index
		virtual void SpSetPos(C_Int64 idx, CdAllocator &Allocator,
			C_Int64 TotalCount)
		{
			this->Sp16SetPos(idx, Allocator, TotalCount);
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
			const SIZE64 Delta = this->fTotalStreamSize - P1;

			// going through the allocators keeps the copy in the coordinates
			// that P1 and P2 are expressed in
			Src.fAllocator.SetPosition(P1);
			this->fAllocator.SetPosition(this->fTotalStreamSize);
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
			this->fTotalStreamSize += P2 - P1;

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
					pos += sz + this->SpElmSize; idx ++;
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
		virtual void read_sp(CdIterator &I, const CdSpSelection &sel,
			vector<int> &out_i, vector<double> &out_x)
		{
			read_sp_val(I, sel, out_i, out_x);
		}
		/// read data in a form of sparse structure
		virtual void read_sp(CdIterator &I, const CdSpSelection &sel,
			vector<int> &out_i, vector<C_Int32> &out_x)
		{
			read_sp_val(I, sel, out_i, out_x);
		}

	private:
		/// read_sp() for each type in memory
		template<typename MEM_TYPE>
			void read_sp_val(CdIterator &I, const CdSpSelection &sel,
				vector<int> &out_i, vector<MEM_TYPE> &out_x)
		{
			if (sel.Length() <= 0) return;
			const C_Int64 Base = I.Ptr;
			I.Ptr += sel.Start();
			const C_Int64 End = I.Ptr + sel.Length();
			typename CdSpExStruct::TReadGuard Guard(*this);
			this->SetStreamPos(I.Ptr);
			BYTE_LE<CdAllocator> SS(this->fAllocator);
			while (I.Ptr < End)
			{
				int sz;
				const C_Int64 nzero = _INTERNAL::read_nzero(SS, sz);
				if (nzero == 0)
				{
					// fCurIndex should be = I.Ptr
					ElmTypeEx Val; SS >> Val;
					const int i = sel.Index(I.Ptr - Base);
					if (i >= 0)
					{
						out_i.push_back(i);
						out_x.push_back(VAL_CONVERT(MEM_TYPE, ElmTypeEx, Val));
					}
					this->fCurStreamPosition += sz + sizeof(Val);
					this->fCurIndex = ++I.Ptr;
				} else {
					// the zeros might start before I.Ptr
					const C_Int64 k = this->fCurIndex + nzero;
					if (k > End) break;
					I.Ptr = this->fCurIndex = k;
					this->fCurStreamPosition += sz;
				}
			}
			I.Ptr = End;
			Guard.Finished = true;
		}
	};


	/// Container of sparse integer/real number with variable-length numbers of zeros
	/** \tparam SP_TYPE    should be TSpv<C_Int8>, ..., TSpv<C_Float64>
	**/
	template<typename SP_TYPE>
		class COREARRAY_DLL_DEFAULT CdSpvArray: public CdSpArrayBase<SP_TYPE>
	{
	public:
		template<typename ALLOC_TYPE, typename MEM_TYPE> friend struct ALLOC_FUNC;

		typedef typename CdSpArrayBase<SP_TYPE>::ElmTypeEx ElmTypeEx;
		typedef _INTERNAL::SPV_CODEC<SP_TYPE> Codec;

		/// destructor
		virtual ~CdSpvArray()
		{
			// see ~CdSpArray()
			try { SpWriteZero(this->fAllocator); } catch (...) { }
		}

		/// create a new CdSpvArray<SP_TYPE> object
		virtual CdGDSObj *NewObject()
		{
			return (new CdSpvArray<SP_TYPE>())->AssignPipe(*this);
		}

		/// append new data from an iterator
		/** Two containers of the same type encode a value the same way, so the
		 *  records can be moved across as they stand, leaving only the ones at
		 *  both ends of the range and the checkpoints to deal with.
		**/
		virtual void AppendIter(CdIterator &I, C_Int64 Count)
		{
			this->_CheckAppend(Count);
			// reading and writing share one stream position, so a container
			// cannot be both ends of the copy
			if ((Count >= 65536) && (typeid(*this) == typeid(*I.Handler)) &&
				(I.Handler != this) && this->fAllocator.BufStream())
			{
				CdSpvArray<SP_TYPE> *Src =
					static_cast<CdSpvArray<SP_TYPE>*>(I.Handler);
				if (Src->fAllocator.BufStream() && SameCoding(*Src))
				{
					AppendRecords(*Src, I.Ptr, Count);
					return;
				}
			}
			// decode to values and encode them again one by one
			CdAbstractArray::AppendIter(I, Count);
		}

	protected:
		/// write if the number of zero > 0
		virtual void SpWriteZero(CdAllocator &Allocator)
		{
			this->SpvWriteZero(Allocator);
		}

		/// set stream position according to the index
		virtual void SpSetPos(C_Int64 idx, CdAllocator &Allocator,
			C_Int64 TotalCount)
		{
			this->SpvSetPos(idx, Allocator, TotalCount);
		}

		/// whether the value in a record means the same in Src
		virtual bool SameCoding(const CdSpvArray<SP_TYPE> &Src) const
		{
			return true;
		}

		/// write the zeros in memory and a non-zero value at the current position
		COREARRAY_INLINE void WriteRecord(ElmTypeEx Val)
		{
			if (this->fNumZero > _INTERNAL::SPV_MAX_ZERO)
				SpWriteZero(this->fAllocator);
			C_UInt8 Buf[_INTERNAL::SPV_MAX_SIZE];
			const int sz = _INTERNAL::SPV_StoreZero(Buf, this->fNumZero);
			if (sz == 1)
				this->fAllocator.W8b(Buf[0]);
			else
				this->fAllocator.WriteData(Buf, sz);
			BYTE_LE<CdAllocator>(this->fAllocator) << Val;
			this->fTotalStreamSize += sz + sizeof(Val);
			this->fNumZero = 0;
		}

		/// append the elements of Src[Start, Start+Count) by copying the records
		void AppendRecords(CdSpvArray<SP_TYPE> &Src, C_Int64 Start,
			C_Int64 Count)
		{
			const C_Int64 End = Start + Count;
			// zeros wait in memory until they are flushed, and a byte offset
			// only describes what has reached the stream
			Src.SpWriteZero(Src.fAllocator);
			Src.fAllocator.BufStream()->FlushWrite();

			// a record of Src can be copied only if the zeros in front of its
			// value remain the same, so read the records up to the first
			// non-zero value, if Start is not the beginning of a record or
			// there are zeros waiting here
			typename CdSpExStruct::TReadGuard Guard(Src);
			Src.SetStreamPos(Start);
			BYTE_LE<CdAllocator> SS(Src.fAllocator);
			C_Int64 Idx = Start, NZero = this->fNumZero;
			ElmTypeEx Val = 0;
			bool HasVal = false;
			while ((Idx < End) && !HasVal &&
				((NZero > 0) || (Src.fCurIndex < Idx)))
			{
				int sz;
				const C_Int64 k = Src.fCurIndex + _INTERNAL::SPV_ReadZero(SS, sz);
				if (k >= End)
				{
					NZero += End - Idx; Idx = End;
					break;
				}
				SS >> Val;
				Src.fCurIndex = k + 1;
				Src.fCurStreamPosition += sz + sizeof(Val);
				NZero += k - Idx; Idx = k + 1;
				HasVal = !_INTERNAL::IS_ZERO(Val);
				if (!HasVal) NZero ++;
			}

			// the records in [P1, P2) are copied, and then Rest zeros follow
			const SIZE64 P1 = Src.fCurStreamPosition;
			SIZE64 P2 = P1;
			C_Int64 Rest = 0;
			if (Idx < End)
			{
				Src.SetStreamPos(End);
				P2 = Src.fCurStreamPosition;
				Rest = End - Src.fCurIndex;
			} else if (!HasVal)
				Rest = NZero;

			// the headers of the records are read before anything is changed,
			// since there is an error if they are damaged; the checkpoints are
			// at the end of some of the records
			const int MinSize = sizeof(ElmTypeEx) + 1;
			C_Int64 NRec = this->fNumRecord;
			if (NRec < 0)
				NRec = this->SpMaxNumRecord(this->fTotalStreamSize, MinSize);
			bool FirstCk = false;
			if (HasVal && (++NRec >= 65536)) { FirstCk = true; NRec = 0; }
			vector<C_Int64> CkIdx;
			vector<SIZE64> CkPos;
			C_Int64 i = Idx;
			SIZE64 p = P1;
			for (SS.SetPosition(P1); p < P2; SS.SetPosition(p))
			{
				int sz;
				i += _INTERNAL::SPV_ReadZero(SS, sz) + 1;
				p += sz + sizeof(ElmTypeEx);
				if (++NRec >= 65536)
				{
					CkIdx.push_back(i); CkPos.push_back(p);
					NRec = 0;
				}
			}
			if ((p != P2) || ((P1 < P2) && (i != End - Rest)))
				throw ErrArray("Invalid number of zeros in a sparse array.");

			const SIZE64 OldSize = this->fTotalStreamSize;
			const C_Int64 OldZero = this->fNumZero, OldNumIndex = this->fNumIndex;
			try {
				this->fAllocator.SetPosition(this->fTotalStreamSize);
				if (HasVal)
				{
					this->fNumZero = NZero;
					WriteRecord(Val);
				}
				// going through the allocators keeps the copy in the coordinates
				// that P1 and P2 are expressed in
				Src.fAllocator.SetPosition(P1);
				C_UInt8 Buf[COREARRAY_STREAM_BUFFER];
				for (SIZE64 n = P2 - P1; n > 0; )
				{
					ssize_t m = (n <= (SIZE64)sizeof(Buf)) ? n : sizeof(Buf);
					Src.fAllocator.ReadData(Buf, m);
					this->fAllocator.WriteData(Buf, m);
					n -= m;
				}
				// checkpoints go in only once the bytes they point at are there
				const C_Int64 DIdx = this->fTotalCount - Start;
				const SIZE64 DPos = this->fTotalStreamSize - P1;
				if (FirstCk)
					this->SpStoreIndex(Idx + DIdx, this->fTotalStreamSize);
				for (size_t k=0; k < CkIdx.size(); k++)
					this->SpStoreIndex(CkIdx[k] + DIdx, CkPos[k] + DPos);
			}
			catch (...) {
				// nothing is appended
				this->fTotalStreamSize = OldSize;
				this->fNumZero = OldZero;
				this->SpResizeIndex(OldNumIndex);
				throw;
			}
			this->fNumRecord = NRec;
			this->fTotalStreamSize += P2 - P1;
			this->fNumZero = Rest;
			Guard.Finished = true;

			// check
			CdAllocArray::TDimItem &R = this->fDimension.front();
			this->fTotalCount += Count;
			if (this->fTotalCount >= R.DimElmCnt*(R.DimLen+1))
				R.DimLen = this->fTotalCount / R.DimElmCnt;
			this->fNeedUpdate = true;
		}

		/// read data in a form of sparse structure
		virtual void read_sp(CdIterator &I, const CdSpSelection &sel,
			vector<int> &out_i, vector<double> &out_x)
		{
			read_sp_val(I, sel, out_i, out_x);
		}
		/// read data in a form of sparse structure
		virtual void read_sp(CdIterator &I, const CdSpSelection &sel,
			vector<int> &out_i, vector<C_Int32> &out_x)
		{
			read_sp_val(I, sel, out_i, out_x);
		}

	private:
		/// read_sp() for each type in memory
		template<typename MEM_TYPE>
			void read_sp_val(CdIterator &I, const CdSpSelection &sel,
				vector<int> &out_i, vector<MEM_TYPE> &out_x)
		{
			if (sel.Length() <= 0) return;
			const C_Int64 Base = I.Ptr;
			I.Ptr += sel.Start();
			const C_Int64 End = I.Ptr + sel.Length();
			typename CdSpExStruct::TReadGuard Guard(*this);
			this->SetStreamPos(I.Ptr);
			const typename Codec::TParam prm(this);
			BYTE_LE<CdAllocator> SS(this->fAllocator);
			while (I.Ptr < End)
			{
				int sz;
				// the index of the value in this record
				const C_Int64 k = this->fCurIndex + _INTERNAL::SPV_ReadZero(SS, sz);
				if (k >= End) break;
				ElmTypeEx Val; SS >> Val;
				if (!_INTERNAL::IS_ZERO(Val))
				{
					const int i = sel.Index(k - Base);
					if (i >= 0)
					{
						out_i.push_back(i);
						out_x.push_back(Codec::template Load<MEM_TYPE>(prm, Val));
					}
				}
				I.Ptr = this->fCurIndex = k + 1;
				this->fCurStreamPosition += sz + sizeof(Val);
			}
			I.Ptr = End;
			Guard.Finished = true;
		}
	};


	/// Container of sparse packed real number
	/** \tparam SP_TYPE    should be TSpv<TReal8>, TSpv<TReal8u>, TSpv<TReal16>
	 *                     or TSpv<TReal16u>
	 *
	 *  A record stores an integer i for the value i*Scale(). The offset is
	 *  always zero, since an element left out by the sparse structure is zero.
	**/
	template<typename SP_TYPE>
		class COREARRAY_DLL_DEFAULT CdSpvPackedReal:
			public CdSpvArray<SP_TYPE>, public CdBasePackedReal
	{
	public:
		/// constructor
		CdSpvPackedReal(): CdSpvArray<SP_TYPE>(), CdBasePackedReal()
		{
			fOffset = 0;
			fScale = TdTraits<SP_TYPE>::InitialScale();
			fInvScale = 1.0 / fScale;
		}

		/// create a new CdSpvPackedReal<SP_TYPE> object
		virtual CdGDSObj *NewObject()
		{
			// the new object has the same scale
			CdSpvPackedReal<SP_TYPE> *obj = new CdSpvPackedReal<SP_TYPE>();
			obj->fScale = fScale; obj->fInvScale = fInvScale;
			return obj->AssignPipe(*this);
		}

		/// the offset is fixed at zero
		virtual void SetOffset(C_Float64 val)
		{
			if (val != 0)
			{
				throw ErrArray(
					"The offset of a sparse packed real number should be zero.");
			}
		}

		/// set the scale
		virtual void SetScale(C_Float64 val)
		{
			if (val != fScale)
			{
				fScale = val; fInvScale = 1.0 / fScale;
				this->fChanged = true;
			}
		}

	protected:
		/// an integer names the same value only under the same scale
		virtual bool SameCoding(const CdSpvArray<SP_TYPE> &Src) const
		{
			return static_cast<const CdSpvPackedReal<SP_TYPE>&>(Src).fScale == fScale;
		}

		/// loading function for serialization
		virtual void Loading(CdReader &Reader, TdVersion Version)
		{
			CdSpvArray<SP_TYPE>::Loading(Reader, Version);
			Reader["SCALE"] >> fScale;
			fInvScale = 1.0 / fScale;
		}

		/// saving function for serialization
		virtual void Saving(CdWriter &Writer)
		{
			CdSpvArray<SP_TYPE>::Saving(Writer);
			Writer["SCALE"] << fScale;
		}
	};


	// =====================================================================
	// Template for Allocator for sparse array
	// =====================================================================

	/// Template functions for allocator of sparse array, with 16-bit numbers of zeros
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


	/// Template functions for allocator of sparse array, with variable-length numbers of zeros
	template<typename TYPE, typename MEM_TYPE>
		struct COREARRAY_DLL_DEFAULT ALLOC_FUNC<TSpv<TYPE>, MEM_TYPE>
	{
		typedef TSpv<TYPE> SP_TYPE;
		typedef _INTERNAL::SPV_CODEC<SP_TYPE> Codec;
		/// the type of the value held in a record
		typedef typename Codec::TStore TStore;

		/// read an array from CdAllocator
		static MEM_TYPE *Read(CdIterator &I, MEM_TYPE *p, ssize_t n)
		{
			if (n <= 0) return p;
			CdSpvArray<SP_TYPE> *IT = static_cast<CdSpvArray<SP_TYPE>*>(I.Handler);
			IT->SpWriteZero(IT->fAllocator);
			typename CdSpvArray<SP_TYPE>::TReadGuard Guard(*IT);
			IT->SetStreamPos(I.Ptr);
			const typename Codec::TParam prm(IT);
			BYTE_LE<CdAllocator> SS(I.Allocator);
			while (n > 0)
			{
				int sz;
				// the zeros from I.Ptr to the value in this record
				const C_Int64 m = IT->fCurIndex - I.Ptr +
					_INTERNAL::SPV_ReadZero(SS, sz);
				if (m >= n)
				{
					// the value is not needed, stay at this record
					_INTERNAL::SET_ZERO(p, n);
					p += n; I.Ptr += n;
					break;
				}
				if (m > 0)
				{
					_INTERNAL::SET_ZERO(p, m);
					p += m;
				}
				TStore Val; SS >> Val;
				*p++ = Codec::template Load<MEM_TYPE>(prm, Val);
				I.Ptr += m + 1; n -= m + 1;
				IT->fCurIndex = I.Ptr;
				IT->fCurStreamPosition += sz + sizeof(Val);
			}
			Guard.Finished = true;
			return p;
		}

		/// read an array from CdAllocator with selection
		static MEM_TYPE *ReadEx(CdIterator &I, MEM_TYPE *p, ssize_t n,
			const C_BOOL sel[])
		{
			if (n <= 0) return p;
			const C_Int64 Last = I.Ptr + n;
			// leave out both ends which are not selected
			for (; n>0 && !*sel; n--, sel++) I.Ptr++;
			for (; n>0 && !sel[n-1]; ) n--;
			if (n > 0)
			{
				CdSpvArray<SP_TYPE> *IT = static_cast<CdSpvArray<SP_TYPE>*>(I.Handler);
				IT->SpWriteZero(IT->fAllocator);
				typename CdSpvArray<SP_TYPE>::TReadGuard Guard(*IT);
				IT->SetStreamPos(I.Ptr);
				const typename Codec::TParam prm(IT);
				BYTE_LE<CdAllocator> SS(I.Allocator);
				ssize_t n_zero = 0;  // zeros selected but not in p yet
				while (n > 0)
				{
					int sz;
					// the zeros from I.Ptr to the value in this record
					C_Int64 m = IT->fCurIndex - I.Ptr +
						_INTERNAL::SPV_ReadZero(SS, sz);
					if (m >= n)
					{
						// the value is not needed, stay at this record
						for (; n > 0; n--)
							if (*sel++) n_zero ++;
						break;
					}
					I.Ptr += m + 1; n -= m + 1;
					for (; m > 0; m--)
						if (*sel++) n_zero ++;
					TStore Val; SS >> Val;
					if (*sel++)
					{
						if (n_zero > 0)
						{
							_INTERNAL::SET_ZERO(p, n_zero);
							p += n_zero; n_zero = 0;
						}
						*p++ = Codec::template Load<MEM_TYPE>(prm, Val);
					}
					IT->fCurIndex = I.Ptr;
					IT->fCurStreamPosition += sz + sizeof(Val);
				}
				if (n_zero > 0)
				{
					_INTERNAL::SET_ZERO(p, n_zero);
					p += n_zero;
				}
				Guard.Finished = true;
			}
			I.Ptr = Last;
			return p;
		}

		/// write an array to CdAllocator
		static const MEM_TYPE *Write(CdIterator &I, const MEM_TYPE *p,
			ssize_t n)
		{
			if (n <= 0) return p;
			CdSpvArray<SP_TYPE> *IT = static_cast<CdSpvArray<SP_TYPE>*>(I.Handler);
			if (I.Ptr < IT->fTotalCount)
				throw ErrArray("Insert integers wrong, only append integers.");
			else if (I.Ptr > IT->fTotalCount)
				throw ErrArray("Invalid position for writing data.");
			// append
			I.Allocator->SetPosition(IT->fTotalStreamSize);
			const typename Codec::TParam prm(IT);
			for (; n > 0; n--, p++)
			{
				I.Ptr ++;
				TStore Val;
				if (Codec::template Store<MEM_TYPE>(prm, *p, Val))
				{
					IT->WriteRecord(Val);
					IT->SpCountRecord(I.Ptr, IT->fTotalStreamSize,
						sizeof(TStore) + 1);
				} else
					IT->fNumZero ++;
			}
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

	typedef CdSpvArray< TSpv<C_Int8> >       CdSpInt8;
	typedef CdSpvArray< TSpv<C_UInt8> >      CdSpUInt8;
	typedef CdSpvArray< TSpv<C_Int16> >      CdSpInt16;
	typedef CdSpvArray< TSpv<C_UInt16> >     CdSpUInt16;
	typedef CdSpvArray< TSpv<C_Int32> >      CdSpInt32;
	typedef CdSpvArray< TSpv<C_UInt32> >     CdSpUInt32;
	typedef CdSpvArray< TSpv<C_Int64> >      CdSpInt64;
	typedef CdSpvArray< TSpv<C_UInt64> >     CdSpUInt64;
	typedef CdSpvArray< TSpv<C_Float32> >    CdSpReal32;
	typedef CdSpvArray< TSpv<C_Float64> >    CdSpReal64;
	typedef CdSpvPackedReal< TSpv<TReal8> >    CdSpReal8;
	typedef CdSpvPackedReal< TSpv<TReal8u> >   CdSpReal8u;
	typedef CdSpvPackedReal< TSpv<TReal16> >   CdSpReal16;
	typedef CdSpvPackedReal< TSpv<TReal16u> >  CdSpReal16u;


	/// get whether it is a sparse array or not
	bool IsSparseArray(CdGDSObj *Obj);

}

#endif /* _HEADER_COREARRAY_SPARSE_GDS_ */
