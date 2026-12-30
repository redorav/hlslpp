#pragma once

#include "hlsl++/common.h"

//----------------//
// Integer Vector //
//----------------//

hlslpp_module_export namespace hlslpp
{
	// https://stackoverflow.com/questions/109023/how-to-count-the-number-of-set-bits-in-a-32-bit-integer
	hlslpp_inline n128i _hlslpp_countbits_epi32(n128i i)
	{
		i = _hlslpp_sub_epi32(i, _hlslpp_and_si128(_hlslpp_srli_epi32(i, 1), _hlslpp_set1_epi32((int)0x55555555)));
		i = _hlslpp_add_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0x33333333)), _hlslpp_and_si128(_hlslpp_srli_epi32(i, 2), _hlslpp_set1_epi32((int)0x33333333)));
		i = _hlslpp_srli_epi32(_hlslpp_mul_epi32(_hlslpp_and_si128(_hlslpp_add_epi32(i, _hlslpp_srli_epi32(i, 4)), _hlslpp_set1_epi32((int)0x0f0f0f0f)), _hlslpp_set1_epi32((int)0x01010101)), 24);
		return i;
	}

	hlslpp_inline n128i _hlslpp_dot2_epi32(n128i x, n128i y)
	{
		n128i multi  = _hlslpp_mul_epi32(x, y);                               // Multiply components
		n128i shuf1  = _hlslpp_perm_epi32(multi, MaskY, MaskY, MaskY, MaskY); // Move y into x
		n128i result = _hlslpp_add_epi32(shuf1, multi);                       // Contains x+y, _, _, _
		return result;
	}

	hlslpp_inline n128i _hlslpp_dot3_epi32(n128i x, n128i y)
	{
		n128i multi  = _hlslpp_mul_epi32(x, y);         // Multiply components
		n128i shuf1  = _hlslpp_perm_yyyy_epi32(multi);  // Move y into x
		n128i add1   = _hlslpp_add_epi32(shuf1, multi); // Contains x+y, _, _, _
		n128i shuf2  = _hlslpp_perm_zzzz_epi32(multi);  // Move z into x
		n128i result = _hlslpp_add_epi32(add1, shuf2);  // Contains x+y+z, _, _, _
		return result;
	}

	hlslpp_inline n128i _hlslpp_dot4_epi32(n128i x, n128i y)
	{
		n128i multi  = _hlslpp_mul_epi32(x, y);                               // Multiply components
		n128i shuf1  = _hlslpp_perm_epi32(multi, MaskY, MaskX, MaskW, MaskX); // Move y into x and w into z (ignore the rest)
		n128i add1   = _hlslpp_add_epi32(shuf1, multi);                       // Contains x+y, _, z+w, _
		n128i shuf2  = _hlslpp_perm_zzzz_epi32(add1);                         // Move z+w into x
		n128i result = _hlslpp_add_epi32(add1, shuf2);                        // Contains x+y+z+w, _, _, _
		return result;
	}

	// From the docs: https://learn.microsoft.com/en-us/windows/win32/direct3dhlsl/firstbithigh
	// Gets the location of the first set bit starting from the highest order bit and working downward
	// For a negative signed integer, firstbithigh returns the position of the first bit set to 0
	// If no matching bit is found, 0xFFFFFFFF (-1) is returned
	hlslpp_inline n128i _hlslpp_firstbithigh_epi32(const n128i i)
	{
		// For negative inputs, HLSL searches for the highest zero bit
		n128i r = _hlslpp_xor_si128(i, _hlslpp_cmplt_epi32(i, _hlslpp_setzero_epi32()));

		// Fill all bits below the highest set bit.
		r = _hlslpp_or_si128(r, _hlslpp_srli_epi32(r,  1));
		r = _hlslpp_or_si128(r, _hlslpp_srli_epi32(r,  2));
		r = _hlslpp_or_si128(r, _hlslpp_srli_epi32(r,  4));
		r = _hlslpp_or_si128(r, _hlslpp_srli_epi32(r,  8));
		r = _hlslpp_or_si128(r, _hlslpp_srli_epi32(r, 16));

		// Convert the bit count to a zero-based index. Both 0 and -1 give a count of 0.
		return _hlslpp_sub_epi32(_hlslpp_countbits_epi32(r), _hlslpp_set1_epi32(1));
	}

	// https://learn.microsoft.com/en-us/windows/win32/direct3dhlsl/firstbitlow
	// Returns the location of the first set bit starting from the lowest order bit and working upward
	// When no bit is set in the input, the return value is 0xFFFFFFFF
	hlslpp_inline n128i _hlslpp_firstbitlow_epi32(const n128i i)
	{
		// Isolate the lowest set bit. Subtracting one sets every bit below it.
		const n128i lowestBit = _hlslpp_and_si128(i, _hlslpp_sub_epi32(_hlslpp_setzero_epi32(), i));
		const n128i lowerBits = _hlslpp_sub_epi32(lowestBit, _hlslpp_set1_epi32(1));

		// Count the trailing zeros, returning -1 when no bit is set.
		return _hlslpp_or_si128(_hlslpp_countbits_epi32(lowerBits), _hlslpp_cmpeq_epi32(i, _hlslpp_setzero_epi32()));
	}

	// https://stackoverflow.com/questions/21619397/reverse-all-bits-in-an-int-and-return-the-int
	hlslpp_inline n128i _hlslpp_reversebits_epi32(n128i i)
	{
		i = _hlslpp_or_si128(
			_hlslpp_slli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0x55555555)), 1),
			_hlslpp_srli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0xaaaaaaaa)), 1));
		i = _hlslpp_or_si128(
			_hlslpp_slli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0x33333333)), 2),
			_hlslpp_srli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0xcccccccc)), 2));
		i = _hlslpp_or_si128(
			_hlslpp_slli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0x0f0f0f0f)), 4),
			_hlslpp_srli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0xf0f0f0f0)), 4));
		i = _hlslpp_or_si128(
			_hlslpp_slli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0x00ff00ff)), 8),
			_hlslpp_srli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0xff00ff00)), 8));
		i = _hlslpp_or_si128(
			_hlslpp_slli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0x0000ffff)), 16),
			_hlslpp_srli_epi32(_hlslpp_and_si128(i, _hlslpp_set1_epi32((int)0xffff0000)), 16));
		return i;
	}
}

#include "hlsl++/vector_int_type.h"

hlslpp_module_export namespace hlslpp
{
	// Operators

	hlslpp_inline_nodiscard int1 operator + (const int1& i1, const int1& i2) { return int1(_hlslpp_add_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator + (const int2& i1, const int2& i2) { return int2(_hlslpp_add_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator + (const int3& i1, const int3& i2) { return int3(_hlslpp_add_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator + (const int4& i1, const int4& i2) { return int4(_hlslpp_add_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 operator - (const int1& i1, const int1& i2) { return int1(_hlslpp_sub_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator - (const int2& i1, const int2& i2) { return int2(_hlslpp_sub_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator - (const int3& i1, const int3& i2) { return int3(_hlslpp_sub_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator - (const int4& i1, const int4& i2) { return int4(_hlslpp_sub_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 operator * (const int1& i1, const int1& i2) { return int1(_hlslpp_mul_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator * (const int2& i1, const int2& i2) { return int2(_hlslpp_mul_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator * (const int3& i1, const int3& i2) { return int3(_hlslpp_mul_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator * (const int4& i1, const int4& i2) { return int4(_hlslpp_mul_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 operator / (const int1& i1, const int1& i2) { return int1(_hlslpp_div_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator / (const int2& i1, const int2& i2) { return int2(_hlslpp_div_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator / (const int3& i1, const int3& i2) { return int3(_hlslpp_div_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator / (const int4& i1, const int4& i2) { return int4(_hlslpp_div_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 operator - (const int1& i) { return int1(_hlslpp_neg_epi32(i.vec)); }
	hlslpp_inline_nodiscard int2 operator - (const int2& i) { return int2(_hlslpp_neg_epi32(i.vec)); }
	hlslpp_inline_nodiscard int3 operator - (const int3& i) { return int3(_hlslpp_neg_epi32(i.vec)); }
	hlslpp_inline_nodiscard int4 operator - (const int4& i) { return int4(_hlslpp_neg_epi32(i.vec)); }

HLSLPP_WARNING_IMPLICIT_CONSTRUCTOR_BEGIN

	// Pre-increment

	hlslpp_inline int1& operator ++ (int1& i) { i = i + int1(_hlslpp_set1_epi32(1)); return i; }
	hlslpp_inline int2& operator ++ (int2& i) { i = i + int2(_hlslpp_set1_epi32(1)); return i; }
	hlslpp_inline int3& operator ++ (int3& i) { i = i + int3(_hlslpp_set1_epi32(1)); return i; }
	hlslpp_inline int4& operator ++ (int4& i) { i = i + int4(_hlslpp_set1_epi32(1)); return i; }

	template<int X> hlslpp_inline iswizzle1<X>& operator ++ (iswizzle1<X>& i) { i = i + int1(_hlslpp_set1_epi32(1)); return i; }
	template<int X, int Y> hlslpp_inline iswizzle2<X, Y>& operator ++ (iswizzle2<X, Y>& i) { i = i + int2(_hlslpp_set1_epi32(1)); return i; }
	template<int X, int Y, int Z> hlslpp_inline iswizzle3<X, Y, Z>& operator ++ (iswizzle3<X, Y, Z>& i) { i = i + int3(_hlslpp_set1_epi32(1)); return i; }
	template<int X, int Y, int Z, int W> hlslpp_inline iswizzle4<X, Y, Z, W>& operator ++ (iswizzle4<X, Y, Z, W>& i) { i = i + int4(_hlslpp_set1_epi32(1)); return i; }

	hlslpp_inline int1& operator -- (int1& i) { i = i - int1(_hlslpp_set1_epi32(1)); return i; }
	hlslpp_inline int2& operator -- (int2& i) { i = i - int2(_hlslpp_set1_epi32(1)); return i; }
	hlslpp_inline int3& operator -- (int3& i) { i = i - int3(_hlslpp_set1_epi32(1)); return i; }
	hlslpp_inline int4& operator -- (int4& i) { i = i - int4(_hlslpp_set1_epi32(1)); return i; }

	template<int X> hlslpp_inline iswizzle1<X>& operator -- (iswizzle1<X>& i) { i = i - int1(_hlslpp_set1_epi32(1)); return i; }
	template<int X, int Y> hlslpp_inline iswizzle2<X, Y>& operator -- (iswizzle2<X, Y>& i) { i = i - int2(_hlslpp_set1_epi32(1)); return i; }
	template<int X, int Y, int Z> hlslpp_inline iswizzle3<X, Y, Z>& operator -- (iswizzle3<X, Y, Z>& i) { i = i - int3(_hlslpp_set1_epi32(1)); return i; }
	template<int X, int Y, int Z, int W> hlslpp_inline iswizzle4<X, Y, Z, W>& operator -- (iswizzle4<X, Y, Z, W>& i) { i = i - int4(_hlslpp_set1_epi32(1)); return i; }

	// Post-increment

	hlslpp_inline int1 operator ++ (int1& i, int) { int1 tmp = i; i = i + int1(_hlslpp_set1_epi32(1)); return tmp; }
	hlslpp_inline int2 operator ++ (int2& i, int) { int2 tmp = i; i = i + int2(_hlslpp_set1_epi32(1)); return tmp; }
	hlslpp_inline int3 operator ++ (int3& i, int) { int3 tmp = i; i = i + int3(_hlslpp_set1_epi32(1)); return tmp; }
	hlslpp_inline int4 operator ++ (int4& i, int) { int4 tmp = i; i = i + int4(_hlslpp_set1_epi32(1)); return tmp; }

	template<int X>
	hlslpp_inline iswizzle1<X> operator ++ (iswizzle1<X>& i, int) { iswizzle1<X> tmp = i; i = i + int1(_hlslpp_set1_epi32(1)); return tmp; }
	template<int X, int Y>
	hlslpp_inline iswizzle2<X, Y> operator ++ (iswizzle2<X, Y>& i, int) { iswizzle2<X, Y> tmp = i; i = i + int2(_hlslpp_set1_epi32(1)); return tmp; }
	template<int X, int Y, int Z>
	hlslpp_inline iswizzle3<X, Y, Z> operator ++ (iswizzle3<X, Y, Z>& i, int) { iswizzle3<X, Y, Z> tmp = i; i = i + int3(_hlslpp_set1_epi32(1)); return tmp; }
	template<int X, int Y, int Z, int W>
	hlslpp_inline iswizzle4<X, Y, Z, W> operator ++ (iswizzle4<X, Y, Z, W>& i, int) { iswizzle4<X, Y, Z, W> tmp = i; i = i + int4(_hlslpp_set1_epi32(1)); return tmp; }

	hlslpp_inline int1 operator -- (int1& i, int) { int1 tmp = i; i = i - int1(_hlslpp_set1_epi32(1)); return tmp; }
	hlslpp_inline int2 operator -- (int2& i, int) { int2 tmp = i; i = i - int2(_hlslpp_set1_epi32(1)); return tmp; }
	hlslpp_inline int3 operator -- (int3& i, int) { int3 tmp = i; i = i - int3(_hlslpp_set1_epi32(1)); return tmp; }
	hlslpp_inline int4 operator -- (int4& i, int) { int4 tmp = i; i = i - int4(_hlslpp_set1_epi32(1)); return tmp; }

	template<int X>
	hlslpp_inline iswizzle1<X> operator -- (iswizzle1<X>& i, int) { iswizzle1<X> tmp = i; i = i - int1(_hlslpp_set1_epi32(1)); return tmp; }
	template<int X, int Y>
	hlslpp_inline iswizzle2<X, Y> operator -- (iswizzle2<X, Y>& i, int) { iswizzle2<X, Y> tmp = i; i = i - int2(_hlslpp_set1_epi32(1)); return tmp; }
	template<int X, int Y, int Z>
	hlslpp_inline iswizzle3<X, Y, Z> operator -- (iswizzle3<X, Y, Z>& i, int) { iswizzle3<X, Y, Z> tmp = i; i = i - int3(_hlslpp_set1_epi32(1)); return tmp; }
	template<int X, int Y, int Z, int W>
	hlslpp_inline iswizzle4<X, Y, Z, W> operator -- (iswizzle4<X, Y, Z, W>& i, int) { iswizzle4<X, Y, Z, W> tmp = i; i = i - int4(_hlslpp_set1_epi32(1)); return tmp; }

HLSLPP_WARNING_IMPLICIT_CONSTRUCTOR_END

	//------------------------------------------------------------------------------------------------------------------------//
	// int1 and iswizzle1 need special overloads to disambiguate between our operators/functions and built-in float operators //
	// and functions that are part of common headers such as cmath, math.h, algorithm, etc                                    //
	//------------------------------------------------------------------------------------------------------------------------//

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator + (const int1& i1, T i2) { return i1 + int1(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int2) operator + (const int2& i1, T i2) { return i1 + int2(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int3) operator + (const int3& i1, T i2) { return i1 + int3(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int4) operator + (const int4& i1, T i2) { return i1 + int4(i2); }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator + (T i1, const int1& i2) { return int1(i1) + i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int2) operator + (T i1, const int2& i2) { return int2(i1) + i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int3) operator + (T i1, const int3& i2) { return int3(i1) + i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int4) operator + (T i1, const int4& i2) { return int4(i1) + i2; }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator - (const int1& i1, T i2) { return i1 - int1(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int2) operator - (const int2& i1, T i2) { return i1 - int2(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int3) operator - (const int3& i1, T i2) { return i1 - int3(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int4) operator - (const int4& i1, T i2) { return i1 - int4(i2); }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator - (T i1, const int1& i2) { return int1(i1) - i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int2) operator - (T i1, const int2& i2) { return int2(i1) - i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int3) operator - (T i1, const int3& i2) { return int3(i1) - i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int4) operator - (T i1, const int4& i2) { return int4(i1) - i2; }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator * (const int1& i1, T i2) { return i1 * int1(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int2) operator * (const int2& i1, T i2) { return i1 * int2(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int3) operator * (const int3& i1, T i2) { return i1 * int3(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int4) operator * (const int4& i1, T i2) { return i1 * int4(i2); }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator * (T i1, const int1& i2) { return int1(i1) * i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int2) operator * (T i1, const int2& i2) { return int2(i1) * i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int3) operator * (T i1, const int3& i2) { return int3(i1) * i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int4) operator * (T i1, const int4& i2) { return int4(i1) * i2; }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator / (const int1& i1, T i2) { return i1 / int1(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int2) operator / (const int2& i1, T i2) { return i1 / int2(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int3) operator / (const int3& i1, T i2) { return i1 / int3(i2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int4) operator / (const int4& i1, T i2) { return i1 / int4(i2); }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator / (T i1, const int1& i2) { return int1(i1) / i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int2) operator / (T i1, const int2& i2) { return int2(i1) / i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int3) operator / (T i1, const int3& i2) { return int3(i1) / i2; }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int4) operator / (T i1, const int4& i2) { return int4(i1) / i2; }

	template<int X> hlslpp_inline_nodiscard int1 operator + (const iswizzle1<X>& s, const int1& i) { return int1(s) + i; }
	template<int X> hlslpp_inline_nodiscard int1 operator - (const iswizzle1<X>& s, const int1& i) { return int1(s) - i; }
	template<int X> hlslpp_inline_nodiscard int1 operator * (const iswizzle1<X>& s, const int1& i) { return int1(s) * i; }
	template<int X> hlslpp_inline_nodiscard int1 operator / (const iswizzle1<X>& s, const int1& i) { return int1(s) / i; }

	hlslpp_inline int1& operator += (int1& i1, const int1& i2) { i1 = i1 + i2; return i1; }
	hlslpp_inline int2& operator += (int2& i1, const int2& i2) { i1 = i1 + i2; return i1; }
	hlslpp_inline int3& operator += (int3& i1, const int3& i2) { i1 = i1 + i2; return i1; }
	hlslpp_inline int4& operator += (int4& i1, const int4& i2) { i1 = i1 + i2; return i1; }

	hlslpp_inline int1& operator -= (int1& i1, const int1& i2) { i1 = i1 - i2; return i1; }
	hlslpp_inline int2& operator -= (int2& i1, const int2& i2) { i1 = i1 - i2; return i1; }
	hlslpp_inline int3& operator -= (int3& i1, const int3& i2) { i1 = i1 - i2; return i1; }
	hlslpp_inline int4& operator -= (int4& i1, const int4& i2) { i1 = i1 - i2; return i1; }

	hlslpp_inline int1& operator *= (int1& i1, const int1& i2) { i1 = i1 * i2; return i1; }
	hlslpp_inline int2& operator *= (int2& i1, const int2& i2) { i1 = i1 * i2; return i1; }
	hlslpp_inline int3& operator *= (int3& i1, const int3& i2) { i1 = i1 * i2; return i1; }
	hlslpp_inline int4& operator *= (int4& i1, const int4& i2) { i1 = i1 * i2; return i1; }

	hlslpp_inline int1& operator /= (int1& i1, const int1& i2) { i1 = i1 / i2; return i1; }
	hlslpp_inline int2& operator /= (int2& i1, const int2& i2) { i1 = i1 / i2; return i1; }
	hlslpp_inline int3& operator /= (int3& i1, const int3& i2) { i1 = i1 / i2; return i1; }
	hlslpp_inline int4& operator /= (int4& i1, const int4& i2) { i1 = i1 / i2; return i1; }

	template<int X>	hlslpp_inline iswizzle1<X>& operator += (iswizzle1<X>& s, const int1& i) { s = int1(s) + i; return s; }
	template<int X>	hlslpp_inline iswizzle1<X>& operator -= (iswizzle1<X>& s, const int1& i) { s = int1(s) - i; return s; }
	template<int X>	hlslpp_inline iswizzle1<X>& operator *= (iswizzle1<X>& s, const int1& i) { s = int1(s) * i; return s; }
	template<int X>	hlslpp_inline iswizzle1<X>& operator /= (iswizzle1<X>& s, const int1& i) { s = int1(s) / i; return s; }

	template<int X, int Y> hlslpp_inline iswizzle2<X, Y>& operator += (iswizzle2<X, Y>& s, const int2& i) { s = int2(s) + i; return s; }
	template<int X, int Y> hlslpp_inline iswizzle2<X, Y>& operator -= (iswizzle2<X, Y>& s, const int2& i) { s = int2(s) - i; return s; }
	template<int X, int Y> hlslpp_inline iswizzle2<X, Y>& operator *= (iswizzle2<X, Y>& s, const int2& i) { s = int2(s) * i; return s; }
	template<int X, int Y> hlslpp_inline iswizzle2<X, Y>& operator /= (iswizzle2<X, Y>& s, const int2& i) { s = int2(s) / i; return s; }

	template<int X, int Y, int Z> hlslpp_inline iswizzle3<X, Y, Z>& operator += (iswizzle3<X, Y, Z>& s, const int3& i) { s = int3(s) + i; return s; }
	template<int X, int Y, int Z> hlslpp_inline iswizzle3<X, Y, Z>& operator -= (iswizzle3<X, Y, Z>& s, const int3& i) { s = int3(s) - i; return s; }
	template<int X, int Y, int Z> hlslpp_inline iswizzle3<X, Y, Z>& operator *= (iswizzle3<X, Y, Z>& s, const int3& i) { s = int3(s) * i; return s; }
	template<int X, int Y, int Z> hlslpp_inline iswizzle3<X, Y, Z>& operator /= (iswizzle3<X, Y, Z>& s, const int3& i) { s = int3(s) / i; return s; }

	template<int X, int Y, int Z, int W> hlslpp_inline iswizzle4<X, Y, Z, W>& operator += (iswizzle4<X, Y, Z, W>& s, const int4& i) { s = int4(s) + i; return s; }
	template<int X, int Y, int Z, int W> hlslpp_inline iswizzle4<X, Y, Z, W>& operator -= (iswizzle4<X, Y, Z, W>& s, const int4& i) { s = int4(s) - i; return s; }
	template<int X, int Y, int Z, int W> hlslpp_inline iswizzle4<X, Y, Z, W>& operator *= (iswizzle4<X, Y, Z, W>& s, const int4& i) { s = int4(s) * i; return s; }
	template<int X, int Y, int Z, int W> hlslpp_inline iswizzle4<X, Y, Z, W>& operator /= (iswizzle4<X, Y, Z, W>& s, const int4& i) { s = int4(s) / i; return s; }

	hlslpp_inline_nodiscard int1 operator == (const int1& i1, const int1& i2) { return int1(_hlslpp_cmpeq1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator == (const int2& i1, const int2& i2) { return int2(_hlslpp_cmpeq1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator == (const int3& i1, const int3& i2) { return int3(_hlslpp_cmpeq1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator == (const int4& i1, const int4& i2) { return int4(_hlslpp_cmpeq1_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 operator != (const int1& i1, const int1& i2) { return int1(_hlslpp_cmpneq1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator != (const int2& i1, const int2& i2) { return int2(_hlslpp_cmpneq1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator != (const int3& i1, const int3& i2) { return int3(_hlslpp_cmpneq1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator != (const int4& i1, const int4& i2) { return int4(_hlslpp_cmpneq1_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 operator > (const int1& i1, const int1& i2) { return int1(_hlslpp_cmpgt1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator > (const int2& i1, const int2& i2) { return int2(_hlslpp_cmpgt1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator > (const int3& i1, const int3& i2) { return int3(_hlslpp_cmpgt1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator > (const int4& i1, const int4& i2) { return int4(_hlslpp_cmpgt1_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 operator >= (const int1& i1, const int1& i2) { return int1(_hlslpp_cmpge1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator >= (const int2& i1, const int2& i2) { return int2(_hlslpp_cmpge1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator >= (const int3& i1, const int3& i2) { return int3(_hlslpp_cmpge1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator >= (const int4& i1, const int4& i2) { return int4(_hlslpp_cmpge1_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 operator < (const int1& i1, const int1& i2) { return int1(_hlslpp_cmplt1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator < (const int2& i1, const int2& i2) { return int2(_hlslpp_cmplt1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator < (const int3& i1, const int3& i2) { return int3(_hlslpp_cmplt1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator < (const int4& i1, const int4& i2) { return int4(_hlslpp_cmplt1_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 operator <= (const int1& i1, const int1& i2) { return int1(_hlslpp_cmple1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator <= (const int2& i1, const int2& i2) { return int2(_hlslpp_cmple1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator <= (const int3& i1, const int3& i2) { return int3(_hlslpp_cmple1_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator <= (const int4& i1, const int4& i2) { return int4(_hlslpp_cmple1_epi32(i1.vec, i2.vec)); }

	// Bitwise

	hlslpp_inline_nodiscard int1 operator >> (const int1& i1, const int1& i2) { return int1(_hlslpp_srav_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator >> (const int2& i1, const int2& i2) { return int2(_hlslpp_srav_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator >> (const int3& i1, const int3& i2) { return int3(_hlslpp_srav_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator >> (const int4& i1, const int4& i2) { return int4(_hlslpp_srav_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int2 operator >> (const int2& i1, const int1& i2) { return int2(_hlslpp_srav_epi32(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int3 operator >> (const int3& i1, const int1& i2) { return int3(_hlslpp_srav_epi32(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int4 operator >> (const int4& i1, const int1& i2) { return int4(_hlslpp_srav_epi32(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }

	hlslpp_inline_nodiscard int1 operator >> (const int1& i1, uint i2) { return int1(_hlslpp_srai_epi32(i1.vec, i2)); }
	hlslpp_inline_nodiscard int2 operator >> (const int2& i1, uint i2) { return int2(_hlslpp_srai_epi32(i1.vec, i2)); }
	hlslpp_inline_nodiscard int3 operator >> (const int3& i1, uint i2) { return int3(_hlslpp_srai_epi32(i1.vec, i2)); }
	hlslpp_inline_nodiscard int4 operator >> (const int4& i1, uint i2) { return int4(_hlslpp_srai_epi32(i1.vec, i2)); }

	// Prefer the vector overload over the built-in shift when the count is an integer literal
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator >> (const int1& i1, T i2) { return i1 >> uint(i2); }

	hlslpp_inline_nodiscard int1 operator << (const int1& i1, const int1& i2) { return int1(_hlslpp_sllv_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator << (const int2& i1, const int2& i2) { return int2(_hlslpp_sllv_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator << (const int3& i1, const int3& i2) { return int3(_hlslpp_sllv_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator << (const int4& i1, const int4& i2) { return int4(_hlslpp_sllv_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int2 operator << (const int2& i1, const int1& i2) { return int2(_hlslpp_sllv_epi32(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int3 operator << (const int3& i1, const int1& i2) { return int3(_hlslpp_sllv_epi32(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int4 operator << (const int4& i1, const int1& i2) { return int4(_hlslpp_sllv_epi32(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }

	hlslpp_inline_nodiscard int1 operator << (const int1& i1, uint i2) { return int1(_hlslpp_slli_epi32(i1.vec, i2)); }
	hlslpp_inline_nodiscard int2 operator << (const int2& i1, uint i2) { return int2(_hlslpp_slli_epi32(i1.vec, i2)); }
	hlslpp_inline_nodiscard int3 operator << (const int3& i1, uint i2) { return int3(_hlslpp_slli_epi32(i1.vec, i2)); }
	hlslpp_inline_nodiscard int4 operator << (const int4& i1, uint i2) { return int4(_hlslpp_slli_epi32(i1.vec, i2)); }

	hlslpp_inline_nodiscard int1 operator & (const int1& i1, const int1& i2) { return int1(_hlslpp_and_si128(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator & (const int2& i1, const int2& i2) { return int2(_hlslpp_and_si128(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator & (const int3& i1, const int3& i2) { return int3(_hlslpp_and_si128(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator & (const int4& i1, const int4& i2) { return int4(_hlslpp_and_si128(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int2 operator & (const int2& i1, const int1& i2) { return int2(_hlslpp_and_si128(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int3 operator & (const int3& i1, const int1& i2) { return int3(_hlslpp_and_si128(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int4 operator & (const int4& i1, const int1& i2) { return int4(_hlslpp_and_si128(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }

	hlslpp_inline_nodiscard int1 operator | (const int1& i1, const int1& i2) { return int1(_hlslpp_or_si128(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator | (const int2& i1, const int2& i2) { return int2(_hlslpp_or_si128(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator | (const int3& i1, const int3& i2) { return int3(_hlslpp_or_si128(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator | (const int4& i1, const int4& i2) { return int4(_hlslpp_or_si128(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int2 operator | (const int2& i1, const int1& i2) { return int2(_hlslpp_or_si128(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int3 operator | (const int3& i1, const int1& i2) { return int3(_hlslpp_or_si128(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int4 operator | (const int4& i1, const int1& i2) { return int4(_hlslpp_or_si128(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }

	hlslpp_inline_nodiscard int1 operator ^ (const int1& i1, const int1& i2) { return int1(_hlslpp_xor_si128(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 operator ^ (const int2& i1, const int2& i2) { return int2(_hlslpp_xor_si128(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 operator ^ (const int3& i1, const int3& i2) { return int3(_hlslpp_xor_si128(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 operator ^ (const int4& i1, const int4& i2) { return int4(_hlslpp_xor_si128(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int2 operator ^ (const int2& i1, const int1& i2) { return int2(_hlslpp_xor_si128(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int3 operator ^ (const int3& i1, const int1& i2) { return int3(_hlslpp_xor_si128(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }
	hlslpp_inline_nodiscard int4 operator ^ (const int4& i1, const int1& i2) { return int4(_hlslpp_xor_si128(i1.vec, _hlslpp_perm_xxxx_epi32(i2.vec))); }

	hlslpp_inline_nodiscard int1 operator ~ (const int1& i1) { return int1(_hlslpp_not_si128(i1.vec)); }
	hlslpp_inline_nodiscard int2 operator ~ (const int2& i1) { return int2(_hlslpp_not_si128(i1.vec)); }
	hlslpp_inline_nodiscard int3 operator ~ (const int3& i1) { return int3(_hlslpp_not_si128(i1.vec)); }
	hlslpp_inline_nodiscard int4 operator ~ (const int4& i1) { return int4(_hlslpp_not_si128(i1.vec)); }

	hlslpp_inline int1& operator >>= (int1& i1, const int1& i2) { i1 = i1 >> i2; return i1; }
	hlslpp_inline int2& operator >>= (int2& i1, const int2& i2) { i1 = i1 >> i2; return i1; }
	hlslpp_inline int3& operator >>= (int3& i1, const int3& i2) { i1 = i1 >> i2; return i1; }
	hlslpp_inline int4& operator >>= (int4& i1, const int4& i2) { i1 = i1 >> i2; return i1; }

	hlslpp_inline int2& operator >>= (int2& i1, const int1& i2) { i1 = i1 >> i2; return i1; }
	hlslpp_inline int3& operator >>= (int3& i1, const int1& i2) { i1 = i1 >> i2; return i1; }
	hlslpp_inline int4& operator >>= (int4& i1, const int1& i2) { i1 = i1 >> i2; return i1; }

	hlslpp_inline int1& operator >>= (int1& i1, uint i2) { i1 = i1 >> i2; return i1; }
	hlslpp_inline int2& operator >>= (int2& i1, uint i2) { i1 = i1 >> i2; return i1; }
	hlslpp_inline int3& operator >>= (int3& i1, uint i2) { i1 = i1 >> i2; return i1; }
	hlslpp_inline int4& operator >>= (int4& i1, uint i2) { i1 = i1 >> i2; return i1; }

	hlslpp_inline int1& operator <<= (int1& i1, const int1& i2) { i1 = i1 << i2; return i1; }
	hlslpp_inline int2& operator <<= (int2& i1, const int2& i2) { i1 = i1 << i2; return i1; }
	hlslpp_inline int3& operator <<= (int3& i1, const int3& i2) { i1 = i1 << i2; return i1; }
	hlslpp_inline int4& operator <<= (int4& i1, const int4& i2) { i1 = i1 << i2; return i1; }

	hlslpp_inline int2& operator <<= (int2& i1, const int1& i2) { i1 = i1 << i2; return i1; }
	hlslpp_inline int3& operator <<= (int3& i1, const int1& i2) { i1 = i1 << i2; return i1; }
	hlslpp_inline int4& operator <<= (int4& i1, const int1& i2) { i1 = i1 << i2; return i1; }

	hlslpp_inline int1& operator <<= (int1& i1, uint i2) { i1 = i1 << i2; return i1; }
	hlslpp_inline int2& operator <<= (int2& i1, uint i2) { i1 = i1 << i2; return i1; }
	hlslpp_inline int3& operator <<= (int3& i1, uint i2) { i1 = i1 << i2; return i1; }
	hlslpp_inline int4& operator <<= (int4& i1, uint i2) { i1 = i1 << i2; return i1; }

	hlslpp_inline int1& operator &= (int1& i1, const int1& i2) { i1 = i1 & i2; return i1; }
	hlslpp_inline int2& operator &= (int2& i1, const int2& i2) { i1 = i1 & i2; return i1; }
	hlslpp_inline int3& operator &= (int3& i1, const int3& i2) { i1 = i1 & i2; return i1; }
	hlslpp_inline int4& operator &= (int4& i1, const int4& i2) { i1 = i1 & i2; return i1; }

	hlslpp_inline int1& operator |= (int1& i1, const int1& i2) { i1 = i1 | i2; return i1; }
	hlslpp_inline int2& operator |= (int2& i1, const int2& i2) { i1 = i1 | i2; return i1; }
	hlslpp_inline int3& operator |= (int3& i1, const int3& i2) { i1 = i1 | i2; return i1; }
	hlslpp_inline int4& operator |= (int4& i1, const int4& i2) { i1 = i1 | i2; return i1; }

	hlslpp_inline int1& operator ^= (int1& i1, const int1& i2) { i1 = i1 ^ i2; return i1; }
	hlslpp_inline int2& operator ^= (int2& i1, const int2& i2) { i1 = i1 ^ i2; return i1; }
	hlslpp_inline int3& operator ^= (int3& i1, const int3& i2) { i1 = i1 ^ i2; return i1; }
	hlslpp_inline int4& operator ^= (int4& i1, const int4& i2) { i1 = i1 ^ i2; return i1; }

	template<int X, typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator + (const iswizzle1<X>& i1, T i2) { return int1(i1) + int1(i2); }
	template<int X, typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator + (T i1, const iswizzle1<X>& i2) { return int1(i1) + int1(i2); }

	template<int X, typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator - (const iswizzle1<X>& i1, T i2) { return int1(i1) - int1(i2); }
	template<int X, typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator - (T i1, const iswizzle1<X>& i2) { return int1(i1) - int1(i2); }

	template<int X, typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator * (const iswizzle1<X>& i1, T i2) { return int1(i1) * int1(i2); }
	template<int X, typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator * (T i1, const iswizzle1<X>& i2) { return int1(i1) * int1(i2); }

	template<int X, typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator / (const iswizzle1<X>& i1, T i2) { return int1(i1) / int1(i2); }
	template<int X, typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator / (T i1, const iswizzle1<X>& i2) { return int1(i1) / int1(i2); }

	hlslpp_inline_nodiscard int1 abs(const int1& i) { return int1(_hlslpp_abs_epi32(i.vec)); }
	hlslpp_inline_nodiscard int2 abs(const int2& i) { return int2(_hlslpp_abs_epi32(i.vec)); }
	hlslpp_inline_nodiscard int3 abs(const int3& i) { return int3(_hlslpp_abs_epi32(i.vec)); }
	hlslpp_inline_nodiscard int4 abs(const int4& i) { return int4(_hlslpp_abs_epi32(i.vec)); }

	hlslpp_inline_nodiscard bool all(const int1& i) { return _hlslpp_all1_epi32(i.vec); }
	hlslpp_inline_nodiscard bool all(const int2& i) { return _hlslpp_all2_epi32(i.vec); }
	hlslpp_inline_nodiscard bool all(const int3& i) { return _hlslpp_all3_epi32(i.vec); }
	hlslpp_inline_nodiscard bool all(const int4& i) { return _hlslpp_all4_epi32(i.vec); }

	hlslpp_inline_nodiscard bool any(const int1& i) { return _hlslpp_any1_epi32(i.vec); }
	hlslpp_inline_nodiscard bool any(const int2& i) { return _hlslpp_any2_epi32(i.vec); }
	hlslpp_inline_nodiscard bool any(const int3& i) { return _hlslpp_any3_epi32(i.vec); }
	hlslpp_inline_nodiscard bool any(const int4& i) { return _hlslpp_any4_epi32(i.vec); }

	hlslpp_inline_nodiscard int1 clamp(const int1& i, const int1& mini, const int1& maxi) { return int1(_hlslpp_clamp_epi32(i.vec, mini.vec, maxi.vec)); }
	hlslpp_inline_nodiscard int2 clamp(const int2& i, const int2& mini, const int2& maxi) { return int2(_hlslpp_clamp_epi32(i.vec, mini.vec, maxi.vec)); }
	hlslpp_inline_nodiscard int3 clamp(const int3& i, const int3& mini, const int3& maxi) { return int3(_hlslpp_clamp_epi32(i.vec, mini.vec, maxi.vec)); }
	hlslpp_inline_nodiscard int4 clamp(const int4& i, const int4& mini, const int4& maxi) { return int4(_hlslpp_clamp_epi32(i.vec, mini.vec, maxi.vec)); }

	hlslpp_inline_nodiscard int1 countbits(const int1& i) { return int1(_hlslpp_countbits_epi32(i.vec)); }
	hlslpp_inline_nodiscard int2 countbits(const int2& i) { return int2(_hlslpp_countbits_epi32(i.vec)); }
	hlslpp_inline_nodiscard int3 countbits(const int3& i) { return int3(_hlslpp_countbits_epi32(i.vec)); }
	hlslpp_inline_nodiscard int4 countbits(const int4& i) { return int4(_hlslpp_countbits_epi32(i.vec)); }

	hlslpp_inline_nodiscard int1 dot(const int1& i1, const int1& i2) { return int1(_hlslpp_mul_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int1 dot(const int2& i1, const int2& i2) { return int1(_hlslpp_dot2_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int1 dot(const int3& i1, const int3& i2) { return int1(_hlslpp_dot3_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int1 dot(const int4& i1, const int4& i2) { return int1(_hlslpp_dot4_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 firstbithigh(const int1& i) { return int1(_hlslpp_firstbithigh_epi32(i.vec)); }
	hlslpp_inline_nodiscard int2 firstbithigh(const int2& i) { return int2(_hlslpp_firstbithigh_epi32(i.vec)); }
	hlslpp_inline_nodiscard int3 firstbithigh(const int3& i) { return int3(_hlslpp_firstbithigh_epi32(i.vec)); }
	hlslpp_inline_nodiscard int4 firstbithigh(const int4& i) { return int4(_hlslpp_firstbithigh_epi32(i.vec)); }

	hlslpp_inline_nodiscard int1 firstbitlow(const int1& i) { return int1(_hlslpp_firstbitlow_epi32(i.vec)); }
	hlslpp_inline_nodiscard int2 firstbitlow(const int2& i) { return int2(_hlslpp_firstbitlow_epi32(i.vec)); }
	hlslpp_inline_nodiscard int3 firstbitlow(const int3& i) { return int3(_hlslpp_firstbitlow_epi32(i.vec)); }
	hlslpp_inline_nodiscard int4 firstbitlow(const int4& i) { return int4(_hlslpp_firstbitlow_epi32(i.vec)); }

	hlslpp_inline_nodiscard int1 min(const int1& i1, const int1& i2) { return int1(_hlslpp_min_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 min(const int2& i1, const int2& i2) { return int2(_hlslpp_min_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 min(const int3& i1, const int3& i2) { return int3(_hlslpp_min_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 min(const int4& i1, const int4& i2) { return int4(_hlslpp_min_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 mad(const int1& i1, const int1& i2, const int1& i3) { return int1(_hlslpp_madd_epi32(i1.vec, i2.vec, i3.vec)); }
	hlslpp_inline_nodiscard int2 mad(const int2& i1, const int2& i2, const int2& i3) { return int2(_hlslpp_madd_epi32(i1.vec, i2.vec, i3.vec)); }
	hlslpp_inline_nodiscard int3 mad(const int3& i1, const int3& i2, const int3& i3) { return int3(_hlslpp_madd_epi32(i1.vec, i2.vec, i3.vec)); }
	hlslpp_inline_nodiscard int4 mad(const int4& i1, const int4& i2, const int4& i3) { return int4(_hlslpp_madd_epi32(i1.vec, i2.vec, i3.vec)); }

	hlslpp_inline_nodiscard int1 max(const int1& i1, const int1& i2) { return int1(_hlslpp_max_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int2 max(const int2& i1, const int2& i2) { return int2(_hlslpp_max_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int3 max(const int3& i1, const int3& i2) { return int3(_hlslpp_max_epi32(i1.vec, i2.vec)); }
	hlslpp_inline_nodiscard int4 max(const int4& i1, const int4& i2) { return int4(_hlslpp_max_epi32(i1.vec, i2.vec)); }

	hlslpp_inline_nodiscard int1 select(const int1& condition, const int1& i1, const int1& i2) { return int1(_hlslpp_sel_epi32(i1.vec, i2.vec, _hlslpp_cmpeq_epi32(condition.vec, _hlslpp_setzero_epi32()))); }
	hlslpp_inline_nodiscard int2 select(const int2& condition, const int2& i1, const int2& i2) { return int2(_hlslpp_sel_epi32(i1.vec, i2.vec, _hlslpp_cmpeq_epi32(condition.vec, _hlslpp_setzero_epi32()))); }
	hlslpp_inline_nodiscard int3 select(const int3& condition, const int3& i1, const int3& i2) { return int3(_hlslpp_sel_epi32(i1.vec, i2.vec, _hlslpp_cmpeq_epi32(condition.vec, _hlslpp_setzero_epi32()))); }
	hlslpp_inline_nodiscard int4 select(const int4& condition, const int4& i1, const int4& i2) { return int4(_hlslpp_sel_epi32(i1.vec, i2.vec, _hlslpp_cmpeq_epi32(condition.vec, _hlslpp_setzero_epi32()))); }

	hlslpp_inline_nodiscard int1 reversebits(const int1& i) { return int1(_hlslpp_reversebits_epi32(i.vec)); }
	hlslpp_inline_nodiscard int2 reversebits(const int2& i) { return int2(_hlslpp_reversebits_epi32(i.vec)); }
	hlslpp_inline_nodiscard int3 reversebits(const int3& i) { return int3(_hlslpp_reversebits_epi32(i.vec)); }
	hlslpp_inline_nodiscard int4 reversebits(const int4& i) { return int4(_hlslpp_reversebits_epi32(i.vec)); }

	//--------------------------------------------------------------------------------------------------------------------------
	// Function disambiguation. This typically happens when pulling in math.h, <cmath> or <algorithm>, where functions now live
	// in the global namespace. Due to implicit conversions, we need to clarify to the compiler which functions it needs to use.
	//--------------------------------------------------------------------------------------------------------------------------

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator == (const int1& f1, T f2) { return f1 == int1(f2); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, int1) operator == (T f1, const int1& f2) { return int1(f1) == f2; }

	template<int X> hlslpp_inline_nodiscard int1 operator - (const iswizzle1<X>& s) { return -int1(s); }

	template<int X> hlslpp_inline_nodiscard int1 abs(const iswizzle1<X>& s) { return abs(int1(s)); }

	template<int X, int Y> hlslpp_inline_nodiscard int1 operator == (const iswizzle1<X>& i1, const iswizzle1<Y>& i2) { return int1(i1) == int1(i2); }
	template<int X, int Y> hlslpp_inline_nodiscard int1 operator != (const iswizzle1<X>& i1, const iswizzle1<Y>& i2) { return int1(i1) != int1(i2); }
	template<int X, int Y> hlslpp_inline_nodiscard int1 operator >  (const iswizzle1<X>& i1, const iswizzle1<Y>& i2) { return int1(i1) >  int1(i2); }
	template<int X, int Y> hlslpp_inline_nodiscard int1 operator >= (const iswizzle1<X>& i1, const iswizzle1<Y>& i2) { return int1(i1) >= int1(i2); }
	template<int X, int Y> hlslpp_inline_nodiscard int1 operator <  (const iswizzle1<X>& i1, const iswizzle1<Y>& i2) { return int1(i1) <  int1(i2); }
	template<int X, int Y> hlslpp_inline_nodiscard int1 operator <= (const iswizzle1<X>& i1, const iswizzle1<Y>& i2) { return int1(i1) <= int1(i2); }

	template<int X>
	hlslpp_inline iswizzle1<X>& iswizzle1<X>::operator = (int32_t i)
	{
		vec = _hlslpp_blend_epi32(vec, _hlslpp_set1_epi32(i), HLSLPP_COMPONENT_X(X));
		return *this;
	}

	// Revise these functions. Can I not do with swizzle?

	template<int X>
	template<int A>
	hlslpp_inline iswizzle1<X>& iswizzle1<X>::operator = (const iswizzle1<A>& s)
	{
		n128i t = _hlslpp_perm_epi32(s.vec, A, A, A, A);
		vec = _hlslpp_blend_epi32(vec, t, HLSLPP_COMPONENT_X(X));
		return *this;
	}

	template<int X>
	hlslpp_inline iswizzle1<X>& iswizzle1<X>::operator = (const iswizzle1<X>& s)
	{
		n128i t = _hlslpp_perm_epi32(s.vec, X, X, X, X);
		vec = _hlslpp_blend_epi32(vec, t, HLSLPP_COMPONENT_X(X));
		return *this;
	}

	template<int X>
	iswizzle1<X>& iswizzle1<X>::operator = (const int1& i)
	{
		vec = _hlslpp_blend_epi32(vec, hlslpp_iswizzle1_swizzle(0, X, i.vec), HLSLPP_COMPONENT_X(X)); return *this;
	}

	template<int X, int Y>
	template<int A, int B>
	hlslpp_inline iswizzle2<X, Y>& iswizzle2<X, Y>::operator = (const iswizzle2<A, B>& s)
	{
		static_assert(X != Y, "\"l-value specifies const object\" No component can be equal for assignment.");
		vec = hlslpp_iswizzle2_blend(vec, hlslpp_iswizzle2_swizzle(A, B, X, Y, s.vec));
		return *this;
	}

	template<int X, int Y>
	hlslpp_inline iswizzle2<X, Y>& iswizzle2<X, Y>::operator = (const iswizzle2<X, Y>& s)
	{
		static_assert(X != Y, "\"l-value specifies const object\" No component can be equal for assignment.");
		vec = hlslpp_iswizzle2_blend(vec, hlslpp_iswizzle2_swizzle(X, Y, X, Y, s.vec));
		return *this;
	}

	template<int X, int Y>
	iswizzle2<X, Y>& iswizzle2<X, Y>::operator = (const int2& i)
	{
		static_assert(X != Y, "\"l-value specifies const object\" No component can be equal for assignment.");
		vec = hlslpp_iswizzle2_blend(vec, hlslpp_iswizzle2_swizzle(0, 1, X, Y, i.vec));
		return *this;
	}

	template<int X, int Y, int Z>
	template<int A, int B, int C>
	hlslpp_inline iswizzle3<X, Y, Z>& iswizzle3<X, Y, Z>::operator = (const iswizzle3<A, B, C>& s)
	{
		static_assert(X != Y && X != Z && Y != Z, "\"l-value specifies const object\" No component can be equal for assignment.");
		vec = hlslpp_iswizzle3_blend(vec, hlslpp_iswizzle3_swizzle(A, B, C, X, Y, Z, s.vec));
		return *this;
	}

	template<int X, int Y, int Z>
	hlslpp_inline iswizzle3<X, Y, Z>& iswizzle3<X, Y, Z>::operator = (const iswizzle3<X, Y, Z>& s)
	{
		static_assert(X != Y && X != Z && Y != Z, "\"l-value specifies const object\" No component can be equal for assignment.");
		vec = hlslpp_iswizzle3_blend(vec, hlslpp_iswizzle3_swizzle(X, Y, Z, X, Y, Z, s.vec));
		return *this;
	}

	template<int X, int Y, int Z>
	iswizzle3<X, Y, Z>& iswizzle3<X, Y, Z>::operator = (const int3& i)
	{
		static_assert(X != Y && X != Z && Y != Z, "\"l-value specifies const object\" No component can be equal for assignment.");
		vec = hlslpp_iswizzle3_blend(vec, hlslpp_iswizzle3_swizzle(0, 1, 2, X, Y, Z, i.vec));
		return *this;
	}

	template<int X, int Y, int Z, int W>
	template<int A, int B, int C, int D>
	hlslpp_inline iswizzle4<X, Y, Z, W>& iswizzle4<X, Y, Z, W>::operator = (const iswizzle4<A, B, C, D>& s)
	{
		static_assert(X != Y && X != Z && X != W && Y != Z && Y != W && Z != W, "\"l-value specifies const object\" No component can be equal for assignment.");
		vec = hlslpp_iswizzle4_swizzle(A, B, C, D, X, Y, Z, W, s.vec);
		return *this;
	}

	template<int X, int Y, int Z, int W>
	iswizzle4<X, Y, Z, W>& iswizzle4<X, Y, Z, W>::operator = (const int4& i)
	{
		static_assert(X != Y && X != Z && X != W && Y != Z && Y != W && Z != W, "\"l-value specifies const object\" No component can be equal for assignment.");
		vec = hlslpp_iswizzle4_swizzle(0, 1, 2, 3, X, Y, Z, W, i.vec);
		return *this;
	}
}