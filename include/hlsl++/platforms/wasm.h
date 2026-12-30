#pragma once

#include <wasm_simd128.h>

typedef __f32x4 n128;
typedef __i32x4 n128i;
typedef __i32x4 n128u;
typedef __f64x2 n128d;

#define HLSLPP_DOUBLE

//------
// Float
//------

#define _hlslpp_set1_ps(x)						wasm_f32x4_splat((x))
#define _hlslpp_set_ps(x, y, z, w)				wasm_f32x4_make((x), (y), (z), (w))
#define _hlslpp_setzero_ps()					wasm_f32x4_const_splat(0.0f)

#define _hlslpp_add_ps(x, y)					wasm_f32x4_add((x), (y))
#define _hlslpp_sub_ps(x, y)					wasm_f32x4_sub((x), (y))
#define _hlslpp_mul_ps(x, y)					wasm_f32x4_mul((x), (y))
#define _hlslpp_div_ps(x, y)					wasm_f32x4_div((x), (y))

#define _hlslpp_rcp_ps(x)						wasm_f32x4_div(wasm_f32x4_const_splat(1.0f), (x))

#define _hlslpp_neg_ps(x)						wasm_v128_xor((x), wasm_i32x4_const_splat(0x80000000u))

#define _hlslpp_madd_ps(x, y, z)				wasm_f32x4_add(wasm_f32x4_mul((x), (y)), (z)) // x * y + z
#define _hlslpp_msub_ps(x, y, z)				wasm_f32x4_sub(wasm_f32x4_mul((x), (y)), (z)) // x * y - z
#define _hlslpp_subm_ps(x, y, z)				wasm_f32x4_sub((x), wasm_f32x4_mul((y), (z))) // x - y * z

// Reference http://www.liranuna.com/sse-intrinsics-optimizations-in-popular-compilers/
#define _hlslpp_abs_ps(x)						wasm_v128_and(wasm_i32x4_splat(0x7fffffff), (x))

#define _hlslpp_sqrt_ps(x)						wasm_f32x4_sqrt((x))
#define _hlslpp_rsqrt_ps(x)						wasm_f32x4_div(wasm_f32x4_const_splat(1.0f), wasm_f32x4_sqrt(x))

#define _hlslpp_cmpeq_ps(x, y)					wasm_f32x4_eq((x), (y))
#define _hlslpp_cmpneq_ps(x, y)					wasm_f32x4_ne((x), (y))

#define _hlslpp_cmpgt_ps(x, y)					wasm_f32x4_gt((x), (y))
#define _hlslpp_cmpge_ps(x, y)					wasm_f32x4_ge((x), (y))

#define _hlslpp_cmplt_ps(x, y)					wasm_f32x4_lt((x), (y))
#define _hlslpp_cmple_ps(x, y)					wasm_f32x4_le((x), (y))

#define _hlslpp_max_ps(x, y)					wasm_f32x4_pmax((x), (y))
#define _hlslpp_min_ps(x, y)					wasm_f32x4_pmin((x), (y))

#define _hlslpp_sel_ps(x, y, mask)				wasm_v128_xor((x), wasm_v128_and(mask, wasm_v128_xor((y), (x))))

#define _hlslpp_blend_ps(x, y, mask)			wasm_i32x4_shuffle((x), (y), (mask & 1) ? 4 : 0, ((mask >> 1) & 1) ? 5 : 1, ((mask >> 2) & 1) ? 6 : 2, ((mask >> 3) & 1) ? 7 : 3)

#define _hlslpp_trunc_ps(x)						wasm_f32x4_trunc((x))
#define _hlslpp_floor_ps(x)						wasm_f32x4_floor((x))
#define _hlslpp_ceil_ps(x)						wasm_f32x4_ceil((x))
#define _hlslpp_round_ps(x)						wasm_f32x4_nearest((x))

#define _hlslpp_frac_ps(x)						wasm_f32x4_sub((x), wasm_f32x4_floor(x))

#define _hlslpp_clamp_ps(x, minx, maxx)			wasm_f32x4_pmax(wasm_f32x4_pmin((x), (maxx)), (minx))
#define _hlslpp_sat_ps(x)						wasm_f32x4_pmax(wasm_f32x4_pmin((x), wasm_f32x4_const_splat(1.0f)), wasm_f32x4_const_splat(0.0f))

#define _hlslpp_and_ps(x, y)					wasm_v128_and((x), (y))
#define _hlslpp_andnot_ps(x, y)					wasm_v128_andnot((x), (y))
#define _hlslpp_not_ps(x)						wasm_v128_not((x))
#define _hlslpp_or_ps(x, y)						wasm_v128_or((x), (y))
#define _hlslpp_xor_ps(x, y)					wasm_v128_xor((x), (y))

// Equivalent to shuffle(x, y, X, Y, X, Y)
#define _hlslpp_movelh_ps(x, y)					wasm_i32x4_shuffle((x), (y), 0, 1, 4, 5)

// Equivalent to shuffle(y, x, Z, W, Z, W)
#define _hlslpp_movehl_ps(x, y)					wasm_i32x4_shuffle((x), (y), 2, 3, 6, 7)

// Equivalent to shuffle(x, x, Y, Y, W, W)
#define _hlslpp_movehdup_ps(x)					wasm_i32x4_shuffle((x), (x), 1, 1, 7, 7)

namespace hlslpp
{
	template<int X, int Y, int Z, int W>
	hlslpp_inline __f32x4 permute(__f32x4 x)
	{
		return wasm_i32x4_shuffle((x), (x), X, Y, Z, W);
	}

	template<>
	hlslpp_inline __f32x4 permute<0, 1, 2, 3>(__f32x4 x)
	{
		return x;
	}
};

#define _hlslpp_perm_ps(x, X, Y, Z, W)			hlslpp::permute<X, Y, Z, W>((x))

#define _hlslpp_shuffle_ps(x, y, X, Y, A, B)	wasm_i32x4_shuffle((x), (y), X, Y, 4 + A, 4 + B)

#define _hlslpp_unpacklo_ps(x, y)				wasm_i32x4_shuffle((x), (y), 0, 4, 1, 5)

#define _hlslpp_unpackhi_ps(x, y)				wasm_i32x4_shuffle((x), (y), 2, 6, 3, 7)

hlslpp_inline n128 _hlslpp_dot4_ps(n128 x, n128 y)
{
	n128 multi  = wasm_f32x4_mul(x, y);                        // Multiply components
	n128 shuf1  = wasm_i32x4_shuffle(multi, multi, 1, 0, 3, 0);    // Move y into x and w into z (ignore the rest)
	n128 add1   = wasm_f32x4_add(shuf1, multi);                // Contains x+y, _, z+w, _
	n128 shuf2  = wasm_i32x4_shuffle(shuf1, add1, 2, 0, 0, 0); // Move (z + w) into x
	n128 result = wasm_f32x4_add(add1, shuf2);                 // Contains x+y+z+w, _, _, _
	return result;
}

hlslpp_inline bool _hlslpp_any1_ps(n128 x)
{
	return (wasm_i32x4_bitmask(wasm_f32x4_eq(x, wasm_f32x4_const_splat(0.0f))) & 0x1) != 0x1;
}

hlslpp_inline bool _hlslpp_any2_ps(n128 x)
{
	return (wasm_i32x4_bitmask(wasm_f32x4_eq(x, wasm_f32x4_const_splat(0.0f))) & 0x3) != 0x3;
}

hlslpp_inline bool _hlslpp_any3_ps(n128 x)
{
	return (wasm_i32x4_bitmask(wasm_f32x4_eq(x, wasm_f32x4_const_splat(0.0f))) & 0x7) != 0x7;
}

hlslpp_inline bool _hlslpp_any4_ps(n128 x)
{
	return wasm_i32x4_bitmask(wasm_f32x4_eq(x, wasm_f32x4_const_splat(0.0f))) != 0xf;
}

hlslpp_inline bool _hlslpp_all1_ps(n128 x)
{
	return (wasm_i32x4_bitmask(wasm_f32x4_eq(x, wasm_f32x4_const_splat(0.0f))) & 0x1) == 0;
}

hlslpp_inline bool _hlslpp_all2_ps(n128 x)
{
	return (wasm_i32x4_bitmask(wasm_f32x4_eq(x, wasm_f32x4_const_splat(0.0f))) & 0x3) == 0;
}

hlslpp_inline bool _hlslpp_all3_ps(n128 x)
{
	return (wasm_i32x4_bitmask(wasm_f32x4_eq(x, wasm_f32x4_const_splat(0.0f))) & 0x7) == 0;
}

hlslpp_inline bool _hlslpp_all4_ps(n128 x)
{
	return wasm_i32x4_bitmask(wasm_f32x4_eq(x, wasm_f32x4_const_splat(0.0f))) == 0;
}

//-----------------
// Float Store/Load
//-----------------

hlslpp_inline void _hlslpp_store1_ps(float* dst, n128 src)
{
	wasm_v128_store32_lane(dst, src, 0);
}

hlslpp_inline void _hlslpp_store2_ps(float* dst, n128 src)
{
	wasm_v128_store64_lane(dst, src, 0);
}

hlslpp_inline void _hlslpp_store3_ps(float* dst, n128 src)
{
	wasm_v128_store64_lane(dst, src, 0);
	wasm_v128_store32_lane(dst + 2, src, 2);
}

hlslpp_inline void _hlslpp_store4_ps(float* dst, n128 src)
{
	wasm_v128_store(dst, src);
}

// Store first 3, store second 3, store last 2 and then the last one
// We need to do it this way to avoid stomping memory outside the provided buffer
hlslpp_inline void _hlslpp_store3x3_ps(float* dst, n128 src0, n128 src1, n128 src2)
{
	wasm_v128_store(dst, src0);
	wasm_v128_store(dst + 3, src1);
	wasm_v128_store64_lane(dst + 6, src2, 0);
	wasm_v128_store32_lane(dst + 8, src2, 2);
}

hlslpp_inline void _hlslpp_store4x4_ps(float* dst, const n128& src0, const n128& src1, const n128& src2, const n128& src3)
{
	wasm_v128_store(dst, src0);
	wasm_v128_store(dst + 4, src1);
	wasm_v128_store(dst + 8, src2);
	wasm_v128_store(dst + 12, src3);
}

hlslpp_inline void _hlslpp_load1_ps(n128& dst, const float* src)
{
	dst = wasm_v128_load32_lane(src, dst, 0);
}

hlslpp_inline void _hlslpp_load2_ps(n128& dst, const float* src)
{
	dst = wasm_v128_load64_lane(src, dst, 0);
}

hlslpp_inline void _hlslpp_load3_ps(n128& dst, const float* src)
{
	dst = wasm_i32x4_shuffle(wasm_v128_load64_lane(src, dst, 0), wasm_v128_load32_lane(src + 2, dst, 0), 0, 1, 4, 5);
}

hlslpp_inline void _hlslpp_load4_ps(n128& dst, const float* src)
{
	dst = wasm_v128_load(src);
}

hlslpp_inline void _hlslpp_load3x3_ps(n128& dst0, n128& dst1, n128& dst2, const float* src)
{
	dst0 = wasm_v128_load(src);
	dst1 = wasm_v128_load(src + 3);
	dst2 = _hlslpp_perm_ps(wasm_v128_load(src + 5), 1, 2, 3, 0);
}

hlslpp_inline void _hlslpp_load4x4_ps(n128& dst0, n128& dst1, n128& dst2, n128& dst3, const float* src)
{
	dst0 = wasm_v128_load(src);
	dst1 = wasm_v128_load(src + 4);
	dst2 = wasm_v128_load(src + 8);
	dst3 = wasm_v128_load(src + 12);
}

//--------
// Integer
//--------

#define _hlslpp_set1_epi32(x)					wasm_i32x4_splat((x))
#define _hlslpp_set_epi32(x, y, z, w)			wasm_i32x4_make((x), (y), (z), (w))
#define _hlslpp_setzero_epi32()					wasm_i32x4_const_splat(0)

#define _hlslpp_add_epi32(x, y)					wasm_i32x4_add((x), (y))
#define _hlslpp_sub_epi32(x, y)					wasm_i32x4_sub((x), (y))
#define _hlslpp_mul_epi32(x, y)					wasm_i32x4_mul((x), (y))

hlslpp_inline n128i _hlslpp_div_epi32(n128i x, n128i y)
{
	// Separate out the integers and convert to double, then perform the division in pairs
	n128i x_high = wasm_i32x4_shuffle(x, x, 2, 3, 2, 3);
	n128i y_high = wasm_i32x4_shuffle(y, y, 2, 3, 2, 3);
	n128d div_low = wasm_f64x2_div(wasm_f64x2_convert_low_i32x4(x), wasm_f64x2_convert_low_i32x4(y));
	n128d div_high = wasm_f64x2_div(wasm_f64x2_convert_low_i32x4(x_high), wasm_f64x2_convert_low_i32x4(y_high));

	// pmin selects its first operand for nan (0 / 0) and caps +inf and INT32_MIN / -1
	// pmax clamps -inf to INT32_MIN before packing
	const n128d upper_limit = wasm_f64x2_splat(INT32_MAX);
	const n128d lower_limit = wasm_f64x2_splat(INT32_MIN);
	n128d clamped_low = wasm_f64x2_pmax(lower_limit, wasm_f64x2_pmin(upper_limit, div_low));
	n128d clamped_high = wasm_f64x2_pmax(lower_limit, wasm_f64x2_pmin(upper_limit, div_high));

	// Adding 1.5 * 2^52 puts each truncated quotient in bits [31:0] of its double. Pack those four words
	const n128d bias = wasm_f64x2_splat(6755399441055744.0);
	n128d biased_low = wasm_f64x2_add(bias, wasm_f64x2_trunc(clamped_low));
	n128d biased_high = wasm_f64x2_add(bias, wasm_f64x2_trunc(clamped_high));
	return wasm_i32x4_shuffle(biased_low, biased_high, 0, 2, 4, 6);
}

#define _hlslpp_neg_epi32(x)					wasm_i32x4_neg((x))

#define _hlslpp_madd_epi32(x, y, z)				wasm_i32x4_add(wasm_i32x4_mul((x), (y)), (z))
#define _hlslpp_msub_epi32(x, y, z)				wasm_i32x4_sub(wasm_i32x4_mul((x), (y)), (z))
#define _hlslpp_subm_epi32(x, y, z)				wasm_i32x4_sub((x), wasm_i32x4_mul((y), (z)))

#define _hlslpp_abs_epi32(x)					wasm_i32x4_abs((x))

#define _hlslpp_cmpeq_epi32(x, y)				wasm_i32x4_eq((x), (y))
#define _hlslpp_cmpneq_epi32(x, y)				wasm_i32x4_ne((x), (y))

#define _hlslpp_cmpgt_epi32(x, y)				wasm_i32x4_gt((x), (y))
#define _hlslpp_cmpge_epi32(x, y)				wasm_i32x4_ge((x), (y))

#define _hlslpp_cmplt_epi32(x, y)				wasm_i32x4_lt((x), (y))
#define _hlslpp_cmple_epi32(x, y)				wasm_i32x4_le((x), (y))

#define _hlslpp_max_epi32(x, y)					wasm_i32x4_max((x), (y))
#define _hlslpp_min_epi32(x, y)					wasm_i32x4_min((x), (y))

#define _hlslpp_sel_epi32(x, y, mask)			wasm_v128_xor((x), wasm_v128_and(mask, wasm_v128_xor((y), (x))))

#define _hlslpp_blend_epi32(x, y, mask)			wasm_i32x4_shuffle((x), (y), (mask & 1) ? 4 : 0, ((mask >> 1) & 1) ? 5 : 1, ((mask >> 2) & 1) ? 6 : 2, ((mask >> 3) & 1) ? 7 : 3)

#define _hlslpp_clamp_epi32(x, minx, maxx)		wasm_i32x4_max(wasm_i32x4_min((x), (maxx)), (minx))
#define _hlslpp_sat_epi32(x)					wasm_i32x4_max(wasm_i32x4_min((x), wasm_i32x4_const_splat(1)), _hlslpp_setzero_epi32())

#define _hlslpp_and_si128(x, y)					wasm_v128_and((x), (y))
#define _hlslpp_andnot_si128(x, y)				wasm_v128_andnot((x), (y))
#define _hlslpp_not_si128(x)					wasm_v128_not((x))
#define _hlslpp_or_si128(x, y)					wasm_v128_or((x), (y))
#define _hlslpp_xor_si128(x, y)					wasm_v128_xor((x), (y))

namespace hlslpp
{
	template<int X, int Y, int Z, int W>
	hlslpp_inline __i32x4 permute(__i32x4 x)
	{
		return wasm_i32x4_shuffle((x), (x), X, Y, Z, W);
	}

	template<>
	hlslpp_inline __i32x4 permute<0, 1, 2, 3>(__i32x4 x)
	{
		return x;
	}
};

#define _hlslpp_perm_epi32(x, X, Y, Z, W)		hlslpp::permute<X, Y, Z, W>((x))
#define _hlslpp_shuffle_epi32(x, y, X, Y, A, B)	wasm_i32x4_shuffle((x), (y), X, Y, 4 + A, 4 + B)

#define _hlslpp_castps_si128(x)					(x)
#define _hlslpp_castsi128_ps(x)					(x)

#define _hlslpp_cvtepi32_ps(x)					wasm_f32x4_convert_i32x4((x))
#define _hlslpp_cvttps_epi32(x)					wasm_i32x4_trunc_sat_f32x4((x))

// Shift left/right while shifting in zeroes
#define _hlslpp_slli_epi32(x, y)				wasm_i32x4_shl((x), (y))
#define _hlslpp_srli_epi32(x, y)				wasm_u32x4_shr((x), (y))

// Arithmetic right shift does sign extension
#define _hlslpp_srai_epi32(x, y)				wasm_i32x4_shr((x), (y))

// WASM doesn't have a native way of doing this so we scalarize, do the operation, then load back
hlslpp_inline __i32x4 _hlslpp_sllv_epi32(const __i32x4& x, const __i32x4& count)
{
	uint32_t x4[4];
	uint32_t count4[4];

	wasm_v128_store(x4, x);
	wasm_v128_store(count4, count);

	uint32_t result4[4];
	result4[0] = x4[0] << count4[0];
	result4[1] = x4[1] << count4[1];
	result4[2] = x4[2] << count4[2];
	result4[3] = x4[3] << count4[3];

	return wasm_v128_load(result4);
}

hlslpp_inline __i32x4 _hlslpp_srlv_epi32(const __i32x4& x, const __i32x4& count)
{
	uint32_t x4[4];
	uint32_t count4[4];

	wasm_v128_store(x4, x);
	wasm_v128_store(count4, count);

	uint32_t result4[4];
	result4[0] = x4[0] >> count4[0];
	result4[1] = x4[1] >> count4[1];
	result4[2] = x4[2] >> count4[2];
	result4[3] = x4[3] >> count4[3];

	return wasm_v128_load(result4);
}

hlslpp_inline __i32x4 _hlslpp_srav_epi32(const __i32x4& x, const __i32x4& count)
{
	int32_t x4[4];
	int32_t count4[4];

	wasm_v128_store(x4, x);
	wasm_v128_store(count4, count);

	int32_t result4[4];
	result4[0] = x4[0] >> count4[0];
	result4[1] = x4[1] >> count4[1];
	result4[2] = x4[2] >> count4[2];
	result4[3] = x4[3] >> count4[3];

	return wasm_v128_load(result4);
}

hlslpp_inline bool _hlslpp_any1_epi32(n128i x)
{
	return (wasm_i8x16_bitmask(wasm_i32x4_eq(x, wasm_i32x4_const_splat(0))) & 0xf) != 0xf;
}

hlslpp_inline bool _hlslpp_any2_epi32(n128i x)
{
	return (wasm_i8x16_bitmask(wasm_i32x4_eq(x, wasm_i32x4_const_splat(0))) & 0xff) != 0xff;
}

hlslpp_inline bool _hlslpp_any3_epi32(n128i x)
{
	return (wasm_i8x16_bitmask(wasm_i32x4_eq(x, wasm_i32x4_const_splat(0))) & 0xfff) != 0xfff;
}

hlslpp_inline bool _hlslpp_any4_epi32(n128i x)
{
	return (wasm_i8x16_bitmask(wasm_i32x4_eq(x, wasm_i32x4_const_splat(0))) & 0xffff) != 0xffff;
}

hlslpp_inline bool _hlslpp_all1_epi32(n128i x)
{
	return (wasm_i8x16_bitmask(wasm_i32x4_eq(x, wasm_i32x4_const_splat(0))) & 0xf) == 0;
}

hlslpp_inline bool _hlslpp_all2_epi32(n128i x)
{
	return (wasm_i8x16_bitmask(wasm_i32x4_eq(x, wasm_i32x4_const_splat(0))) & 0xff) == 0;
}

hlslpp_inline bool _hlslpp_all3_epi32(n128i x)
{
	return (wasm_i8x16_bitmask(wasm_i32x4_eq(x, wasm_i32x4_const_splat(0))) & 0xfff) == 0;
}

hlslpp_inline bool _hlslpp_all4_epi32(n128i x)
{
	return (wasm_i8x16_bitmask(wasm_i32x4_eq(x, wasm_i32x4_const_splat(0))) & 0xffff) == 0;
}

//-------------------
// Integer Store/Load
//-------------------

hlslpp_inline void _hlslpp_store1_epi32(int32_t* dst, n128i src)
{
	wasm_v128_store32_lane(dst, src, 0);
}

hlslpp_inline void _hlslpp_store2_epi32(int32_t* dst, n128i src)
{
	wasm_v128_store64_lane(dst, src, 0);
}

hlslpp_inline void _hlslpp_store3_epi32(int32_t* dst, n128i src)
{
	wasm_v128_store64_lane(dst, src, 0);
	wasm_v128_store32_lane(dst + 2, src, 2);
}

hlslpp_inline void _hlslpp_store4_epi32(int32_t* dst, n128i src)
{
	wasm_v128_store(dst, src);
}

hlslpp_inline void _hlslpp_load1_epi32(n128i& dst, const int32_t* src)
{
	dst = wasm_v128_load32_lane(src, dst, 0);
}

hlslpp_inline void _hlslpp_load2_epi32(n128i& dst, const int32_t* src)
{
	dst = wasm_v128_load64_lane(src, dst, 0);
}

hlslpp_inline void _hlslpp_load3_epi32(n128i& dst, const int32_t* src)
{
	dst = wasm_i32x4_shuffle(wasm_v128_load64_lane(src, dst, 0), wasm_v128_load32_lane(src, dst, 2), 0, 1, 3, 4);
}

hlslpp_inline void _hlslpp_load4_epi32(n128i& dst, const int32_t* src)
{
	dst = wasm_v128_load(src);
}

//-----------------
// Unsigned Integer
//-----------------

#define _hlslpp_set1_epu32(x)					wasm_u32x4_splat((x))
#define _hlslpp_set_epu32(x, y, z, w)			wasm_u32x4_make((x), (y), (z), (w))
#define _hlslpp_setzero_epu32()					wasm_u32x4_const_splat(0)

#define _hlslpp_add_epu32(x, y)					wasm_i32x4_add((x), (y))
#define _hlslpp_sub_epu32(x, y)					wasm_i32x4_sub((x), (y))
#define _hlslpp_mul_epu32(x, y)					wasm_i32x4_mul((x), (y))

hlslpp_inline n128u _hlslpp_div_epu32(n128u x, n128u y)
{
	n128u x_high = wasm_i32x4_shuffle(x, x, 2, 3, 2, 3);
	n128u y_high = wasm_i32x4_shuffle(y, y, 2, 3, 2, 3);
	n128d div_low = wasm_f64x2_div(wasm_f64x2_convert_low_u32x4(x), wasm_f64x2_convert_low_u32x4(y));
	n128d div_high = wasm_f64x2_div(wasm_f64x2_convert_low_u32x4(x_high), wasm_f64x2_convert_low_u32x4(y_high));

	// pmin returns its first operand for nan (0 / 0) and caps +inf at UINT32_MAX
	const n128d upper = wasm_f64x2_splat(UINT32_MAX);
	n128d clamped_low = wasm_f64x2_pmin(upper, div_low);
	n128d clamped_high = wasm_f64x2_pmin(upper, div_high);

	// Adding 1.5 * 2^52 puts each truncated quotient in bits [31:0] of its double. Pack those four words
	const n128d bias = wasm_f64x2_splat(6755399441055744.0);
	n128d biased_low = wasm_f64x2_add(bias, wasm_f64x2_trunc(clamped_low));
	n128d biased_high = wasm_f64x2_add(bias, wasm_f64x2_trunc(clamped_high));
	return wasm_i32x4_shuffle(biased_low, biased_high, 0, 2, 4, 6);
}

#define _hlslpp_madd_epu32(x, y, z)				wasm_i32x4_add(wasm_i32x4_mul((x), (y)), (z))
#define _hlslpp_msub_epu32(x, y, z)				wasm_i32x4_sub(wasm_i32x4_mul((x), (y)), (z))
#define _hlslpp_subm_epu32(x, y, z)				wasm_i32x4_sub((x), wasm_i32x4_mul((y), (z)))

#define _hlslpp_cmpeq_epu32(x, y)				wasm_i32x4_eq((x), (y))
#define _hlslpp_cmpneq_epu32(x, y)				wasm_i32x4_ne((x), (y))

#define _hlslpp_cmpgt_epu32(x, y)				wasm_u32x4_gt((x), (y))
#define _hlslpp_cmpge_epu32(x, y)				wasm_u32x4_ge((x), (y))

#define _hlslpp_cmplt_epu32(x, y)				wasm_u32x4_lt((x), (y))
#define _hlslpp_cmple_epu32(x, y)				wasm_u32x4_le((x), (y))

#define _hlslpp_max_epu32(x, y)					wasm_u32x4_max((x), (y))
#define _hlslpp_min_epu32(x, y)					wasm_u32x4_min((x), (y))

#define _hlslpp_sel_epu32(x, y, mask)			_hlslpp_sel_epi32((x), (y), (mask))
#define _hlslpp_blend_epu32(x, y, mask)			_hlslpp_blend_epi32((x), (y), (mask))

#define _hlslpp_clamp_epu32(x, minx, maxx)		_hlslpp_max_epu32(_hlslpp_min_epu32((x), (maxx)), (minx))
#define _hlslpp_sat_epu32(x)					_hlslpp_min_epu32((x), wasm_u32x4_const_splat(1u))

#define _hlslpp_perm_epu32(x, X, Y, Z, W)		hlslpp::permute<X, Y, Z, W>((x))
#define _hlslpp_shuffle_epu32(x, y, X, Y, A, B)	wasm_i32x4_shuffle((x), (y), X, Y, A, B)

#define _hlslpp_cvttps_epu32(x)					wasm_u32x4_trunc_sat_f32x4((x))
#define _hlslpp_cvtepu32_ps(x)					wasm_f32x4_convert_u32x4((x))

#define _hlslpp_slli_epu32(x, y)				wasm_i32x4_shl((x), (y))
#define _hlslpp_srli_epu32(x, y)				wasm_u32x4_shr((x), (y))

#define _hlslpp_sllv_epu32(x, y)				_hlslpp_sllv_epi32((x), (y))

hlslpp_inline __u32x4 _hlslpp_srlv_epu32(const __u32x4& x, const __u32x4& count)
{
	uint32_t x4[4];
	uint32_t count4[4];

	wasm_v128_store(x4, x);
	wasm_v128_store(count4, count);

	uint32_t result4[4];
	result4[0] = x4[0] >> count4[0];
	result4[1] = x4[1] >> count4[1];
	result4[2] = x4[2] >> count4[2];
	result4[3] = x4[3] >> count4[3];

	return wasm_v128_load(result4);
}

#define _hlslpp_any1_epu32(x)					_hlslpp_any1_epi32(x)
#define _hlslpp_any2_epu32(x)					_hlslpp_any2_epi32(x)
#define _hlslpp_any3_epu32(x)					_hlslpp_any3_epi32(x)
#define _hlslpp_any4_epu32(x)					_hlslpp_any4_epi32(x)

#define _hlslpp_all1_epu32(x)					_hlslpp_all1_epi32(x)
#define _hlslpp_all2_epu32(x)					_hlslpp_all2_epi32(x)
#define _hlslpp_all3_epu32(x)					_hlslpp_all3_epi32(x)
#define _hlslpp_all4_epu32(x)					_hlslpp_all4_epi32(x)

//----------------------------
// Unsigned Integer Store/Load
//----------------------------

hlslpp_inline void _hlslpp_store1_epu32(uint32_t* dst, n128u src) { _hlslpp_store1_epi32((int32_t*)dst, src); }
hlslpp_inline void _hlslpp_store2_epu32(uint32_t* dst, n128u src) { _hlslpp_store2_epi32((int32_t*)dst, src); }
hlslpp_inline void _hlslpp_store3_epu32(uint32_t* dst, n128u src) { _hlslpp_store3_epi32((int32_t*)dst, src); }
hlslpp_inline void _hlslpp_store4_epu32(uint32_t* dst, n128u src) { _hlslpp_store4_epi32((int32_t*)dst, src); }
hlslpp_inline void _hlslpp_load1_epu32(n128u& dst, const uint32_t* src) { _hlslpp_load1_epi32(dst, (const int32_t*)src); }
hlslpp_inline void _hlslpp_load2_epu32(n128u& dst, const uint32_t* src) { _hlslpp_load2_epi32(dst, (const int32_t*)src); }
hlslpp_inline void _hlslpp_load3_epu32(n128u& dst, const uint32_t* src) { _hlslpp_load3_epi32(dst, (const int32_t*)src); }
hlslpp_inline void _hlslpp_load4_epu32(n128u& dst, const uint32_t* src) { _hlslpp_load4_epi32(dst, (const int32_t*)src); }

//-------------
// Data Packing
//-------------

hlslpp_inline uint32_t _hlslpp_pack_epu32_rgba8_unorm(__f32x4 v)
{
	__f32x4 v255f = _hlslpp_madd_ps(v, wasm_f32x4_const_splat(255.0f), wasm_f32x4_const_splat(0.5f));
	__i32x4 v255i = wasm_i32x4_trunc_sat_f32x4(v255f);
	return wasm_i8x16_shuffle(v255i, v255i, 0, 4, 8, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)[0];
}

hlslpp_inline __f32x4 _hlslpp_unpack_rgba8_unorm_epu32(uint32_t p)
{
	__i32x4 i = wasm_u32x4_splat(p);
	__f32x4 t = wasm_f32x4_convert_u32x4(wasm_u32x4_extend_low_u16x8(wasm_u16x8_extend_low_u8x16(i)));
	return wasm_f32x4_mul(t, wasm_f32x4_const_splat(1.0f / 255.0f));
}

inline uint32_t _hlslpp_pack_epu32_rgba8_snorm(__f32x4 v)
{
	// Copy sign from x to 0.5
	__f32x4 vbias = wasm_v128_or(wasm_f32x4_const_splat(0.5f), wasm_v128_and(v, wasm_i32x4_const_splat(0x80000000u)));
	__f32x4 v127f = _hlslpp_madd_ps(v, wasm_f32x4_const_splat(127.0f), vbias);
	__i32x4 v127i = wasm_i32x4_trunc_sat_f32x4(v127f);
	return wasm_i8x16_shuffle(v127i, v127i, 0, 4, 8, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)[0];
}

inline __f32x4 _hlslpp_unpack_rgba8_snorm_epu32(uint32_t p)
{
	__i32x4 i = wasm_u32x4_splat(p);
	__f32x4 t = wasm_f32x4_convert_i32x4(wasm_i32x4_extend_low_i16x8(wasm_i16x8_extend_low_i8x16(i)));
	return wasm_f32x4_mul(t, wasm_f32x4_const_splat(1.0f / 127.0f));
}

//-------
// Double
//-------

#define _hlslpp_set1_pd(x)						wasm_f64x2_splat((x))
#define _hlslpp_set_pd(x, y)					wasm_f64x2_make((x), (y))
#define _hlslpp_setzero_pd()					wasm_f64x2_const_splat(0.0)

#define _hlslpp_add_pd(x, y)					wasm_f64x2_add((x), (y))
#define _hlslpp_sub_pd(x, y)					wasm_f64x2_sub((x), (y))
#define _hlslpp_mul_pd(x, y)					wasm_f64x2_mul((x), (y))
#define _hlslpp_div_pd(x, y)					wasm_f64x2_div((x), (y))

#define _hlslpp_rcp_pd(x)						wasm_f64x2_div(wasm_f64x2_const_splat(1.0), (x))

#define _hlslpp_neg_pd(x)						wasm_f64x2_neg((x))

#define _hlslpp_madd_pd(x, y, z)				wasm_f64x2_add(wasm_f64x2_mul((x), (y)), (z)) // x * y + z
#define _hlslpp_msub_pd(x, y, z)				wasm_f64x2_sub(wasm_f64x2_mul((x), (y)), (z)) // x * y - z
#define _hlslpp_subm_pd(x, y, z)				wasm_f64x2_sub((x), wasm_f64x2_mul((y), (z))) // x - y * z

#define _hlslpp_abs_pd(x)						wasm_f64x2_abs((x))

#define _hlslpp_sqrt_pd(x)						wasm_f64x2_sqrt((x))
#define _hlslpp_rsqrt_pd(x)						wasm_f64x2_div(wasm_f64x2_const_splat(1.0), wasm_f64x2_sqrt((x)))

#define _hlslpp_cmpeq_pd(x, y)					wasm_f64x2_eq((x), (y))
#define _hlslpp_cmpneq_pd(x, y)					wasm_f64x2_ne((x), (y))

#define _hlslpp_cmpgt_pd(x, y)					wasm_f64x2_gt((x), (y))
#define _hlslpp_cmpge_pd(x, y)					wasm_f64x2_ge((x), (y))

#define _hlslpp_cmplt_pd(x, y)					wasm_f64x2_lt((x), (y))
#define _hlslpp_cmple_pd(x, y)					wasm_f64x2_le((x), (y))

#define _hlslpp_max_pd(x, y)					wasm_f64x2_max((x), (y))
#define _hlslpp_min_pd(x, y)					wasm_f64x2_min((x), (y))

#define _hlslpp_sel_pd(x, y, mask)				wasm_v128_xor((x), wasm_v128_and(mask, wasm_v128_xor((y), (x))))

#define _hlslpp_blend_pd(x, y, mask)			wasm_i64x2_shuffle((x), (y), (mask & 1) ? 2 : 0, ((mask >> 1) & 1) ? 3 : 1)

#define _hlslpp_trunc_pd(x)						wasm_f64x2_trunc((x))
#define _hlslpp_floor_pd(x)						wasm_f64x2_floor((x))
#define _hlslpp_ceil_pd(x)						wasm_f64x2_ceil((x))

#define _hlslpp_round_pd(x)						wasm_f64x2_nearest((x))

#define _hlslpp_frac_pd(x)						wasm_f64x2_sub((x), wasm_f64x2_floor(x))

#define _hlslpp_clamp_pd(x, minx, maxx)			wasm_f64x2_max(wasm_f64x2_min((x), (maxx)), (minx))
#define _hlslpp_sat_pd(x)						wasm_f64x2_max(wasm_f64x2_min((x), wasm_f64x2_const_splat(1.0)), wasm_f64x2_const_splat(0.0))

#define _hlslpp_and_pd(x, y)					wasm_v128_and((x), (y))
#define _hlslpp_andnot_pd(x, y)					wasm_v128_andnot((x), (y))
#define _hlslpp_not_pd(x)						wasm_v128_not((x))
#define _hlslpp_or_pd(x, y)						wasm_v128_or((x), (y))
#define _hlslpp_xor_pd(x, y)					wasm_v128_xor((x), (y))

namespace hlslpp
{
	template<int X, int Y>
	hlslpp_inline __f64x2 permute(__f64x2 x)
	{
		return wasm_i64x2_shuffle((x), (x), X, Y);
	}

	template<>
	hlslpp_inline __f64x2 permute<0, 1>(__f64x2 x)
	{
		return x;
	}
};

#define _hlslpp_perm_pd(x, X, Y)				hlslpp::permute<X, Y>((x))
#define _hlslpp_shuffle_pd(x, y, X, Y)			wasm_i64x2_shuffle((x), (y), X, Y)

hlslpp_inline bool _hlslpp_any1_pd(n128d x)
{
	return (wasm_i64x2_bitmask(wasm_f64x2_eq(x, wasm_f64x2_const_splat(0.0))) & 0x1) != 0x1;
}

hlslpp_inline bool _hlslpp_any2_pd(n128d x)
{
	return (wasm_i64x2_bitmask(wasm_f64x2_eq(x, wasm_f64x2_const_splat(0.0))) & 0x3) != 0x3;
}

hlslpp_inline bool _hlslpp_any3_pd(n128d x0, n128d x1)
{
	return
		((wasm_i64x2_bitmask(wasm_f64x2_eq(x0, wasm_f64x2_const_splat(0.0))) & 0x3) != 0x3) ||
		((wasm_i64x2_bitmask(wasm_f64x2_eq(x1, wasm_f64x2_const_splat(0.0))) & 0x1) != 0x1);
}

hlslpp_inline bool _hlslpp_any4_pd(n128d x0, n128d x1)
{
	return
		((wasm_i64x2_bitmask(wasm_f64x2_eq(x0, wasm_f64x2_const_splat(0.0))) & 0x3) != 0x3) ||
		((wasm_i64x2_bitmask(wasm_f64x2_eq(x1, wasm_f64x2_const_splat(0.0))) & 0x3) != 0x3);
}

hlslpp_inline bool _hlslpp_all1_pd(n128d x)
{
	return (wasm_i64x2_bitmask(wasm_f64x2_eq(x, wasm_f64x2_const_splat(0.0))) & 0x1) == 0;
}

hlslpp_inline bool _hlslpp_all2_pd(n128d x)
{
	return (wasm_i64x2_bitmask(wasm_f64x2_eq(x, wasm_f64x2_const_splat(0.0))) & 0x3) == 0;
}

hlslpp_inline bool _hlslpp_all3_pd(n128d x0, n128d x1)
{
	return 
		((wasm_i64x2_bitmask(wasm_f64x2_eq(x0, wasm_f64x2_const_splat(0.0))) & 0x3) == 0) &&
		((wasm_i64x2_bitmask(wasm_f64x2_eq(x1, wasm_f64x2_const_splat(0.0))) & 0x1) == 0);
}

hlslpp_inline bool _hlslpp_all4_pd(n128d x0, n128d x1)
{
	return
		((wasm_i64x2_bitmask(wasm_f64x2_eq(x0, wasm_f64x2_const_splat(0.0))) & 0x3) == 0) &&
		((wasm_i64x2_bitmask(wasm_f64x2_eq(x1, wasm_f64x2_const_splat(0.0))) & 0x3) == 0);
}

//------------------
// Double Store/Load
//------------------

hlslpp_inline void _hlslpp_store1_pd(double* dst, n128d src)
{
	wasm_v128_store64_lane(dst, src, 0);
}

hlslpp_inline void _hlslpp_store2_pd(double* dst, n128d src)
{
	wasm_v128_store(dst, src);
}

hlslpp_inline void _hlslpp_store3_pd(double* dst, n128d src0, n128d src1)
{
	wasm_v128_store(dst, src0);
	wasm_v128_store64_lane(dst + 2, src1, 0);
}

hlslpp_inline void _hlslpp_store4_pd(double* dst, n128d src0, n128d src1)
{
	wasm_v128_store(dst, src0);
	wasm_v128_store(dst + 2, src1);
}

hlslpp_inline void _hlslpp_load1_pd(n128d& dst, const double* src)
{
	dst = wasm_v128_load64_lane(src, dst, 0);
}

// http://fastcpp.blogspot.com/2011/03/loading-3d-vector-into-sse-register.html
hlslpp_inline void _hlslpp_load2_pd(n128d& dst, const double* src)
{
	dst = wasm_v128_load(src);
}

hlslpp_inline void _hlslpp_load3_pd(n128d& dst0, n128d& dst1, const double* src)
{
	dst0 = wasm_v128_load(src);
	dst1 = wasm_v128_load64_lane(src, dst1, 2);
}

hlslpp_inline void _hlslpp_load4_pd(n128d& dst0, n128d& dst1, const double* src)
{
	dst0 = wasm_v128_load(src);
	dst1 = wasm_v128_load(src + 2);
}