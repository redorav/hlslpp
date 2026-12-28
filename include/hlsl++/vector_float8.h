#pragma once

#include "hlsl++/common.h"

//---------------//
// Float8 Vector //
//---------------//

#if defined(HLSLPP_FLOAT8)

hlslpp_module_export namespace hlslpp
{
	// See http://http.developer.nvidia.com/Cg/fmod.html for reference
	// This implementation does not follow the reference
	// float2 c = frac(abs(a/b))*abs(b);
	// return (a < 0) ? -c : c;    // if ( a < 0 ) c = 0-c
	hlslpp_inline n256 _hlslpp256_fmod_ps(n256 x, n256 y)
	{
		n256 div = _hlslpp256_div_ps(x, y);
		n256 trnc = _hlslpp256_sub_ps(div, _hlslpp256_trunc_ps(div));
		return _hlslpp256_mul_ps(trnc, y);
	}

	hlslpp_inline void _hlslpp256_modf_ps(n256 x, n256& intPart, n256& fracPart)
	{
		intPart = _hlslpp256_trunc_ps(x);
		fracPart = _hlslpp256_sub_ps(x, intPart);
	}

	// Returns true if x is not +infinity or -infinity
	hlslpp_inline n256 _hlslpp256_isfinite_ps(n256 x)
	{
		const n256 inf = _hlslpp256_castsi256_ps(_hlslpp256_set1_epi32(0x7f800000));
		const n256 minusinf = _hlslpp256_castsi256_ps(_hlslpp256_set1_epi32(0xff800000));
		return _hlslpp256_and_ps(_hlslpp256_and_ps(_hlslpp256_cmpneq_ps(x, inf), _hlslpp256_cmpneq_ps(x, minusinf)), _hlslpp256_cmpeq_ps(x, x));
	}

	// Returns true if x is +infinity or -infinity
	hlslpp_inline n256 _hlslpp256_isinf_ps(n256 x)
	{
		const n256 inf = _hlslpp256_castsi256_ps(_hlslpp256_set1_epi32(0x7f800000));
		const n256 minusinf = _hlslpp256_castsi256_ps(_hlslpp256_set1_epi32(0xff800000));
		return _hlslpp256_or_ps(_hlslpp256_cmpeq_ps(x, inf), _hlslpp256_cmpeq_ps(x, minusinf));
	}

	// Returns true if x is nan
	hlslpp_inline n256 _hlslpp256_isnan_ps(n256 x)
	{
		return _hlslpp256_cmpneq_ps(x, x);
	}

	// Follows fxc in order of operations (a * (y - x) + x)
	hlslpp_inline n256 _hlslpp256_lerp_ps(n256 x, n256 y, n256 t)
	{
		n256 y_minus_x = _hlslpp256_sub_ps(y, x);
		n256 result = _hlslpp256_madd_ps(t, y_minus_x, x);
		return result;
	}

	// See http://jrfonseca.blogspot.co.uk/2008/09/fast-sse2-pow-tables-or-polynomials.html for derivation
	// Fonseca derives from here: http://forum.devmaster.net/t/approximate-math-library/11679
	inline n256 _hlslpp256_log2_ps(n256 x)
	{
		const n256 log2_c0 = _hlslpp256_set1_ps( 3.1157899f);
		const n256 log2_c1 = _hlslpp256_set1_ps(-3.3241990f);
		const n256 log2_c2 = _hlslpp256_set1_ps( 2.5988452f);
		const n256 log2_c3 = _hlslpp256_set1_ps(-1.2315303f);
		const n256 log2_c4 = _hlslpp256_set1_ps( 3.1821337e-1f);
		const n256 log2_c5 = _hlslpp256_set1_ps(-3.4436006e-2f);

		const n256i log2_exp    = _hlslpp256_set1_epi32(0x7F800000);
		const n256i log2_mant   = _hlslpp256_set1_epi32(0x007FFFFF);

		const n256 log2_minus127 = _hlslpp256_set1_ps(-127.0f);

		n256i i = _hlslpp256_castps_si256(x);

		n256 e = _hlslpp256_cvtepi32_ps(_hlslpp256_sub_epi32(_hlslpp256_srli_epi32(_hlslpp256_and_si128(i, log2_exp), 23), _hlslpp256_set1_epi32(127)));

		n256 m = _hlslpp256_or_ps(_hlslpp256_castsi256_ps(_hlslpp256_and_si128(i, log2_mant)), _hlslpp256_set1_ps(1.0f));

		n256 p;
		// Minimax polynomial fit of log2(x)/(x - 1), for x in range [1, 2[
		p = _hlslpp256_madd_ps(m, log2_c5, log2_c4);
		p = _hlslpp256_madd_ps(m, p, log2_c3);
		p = _hlslpp256_madd_ps(m, p, log2_c2);
		p = _hlslpp256_madd_ps(m, p, log2_c1);
		p = _hlslpp256_madd_ps(m, p, log2_c0);

		// This effectively increases the polynomial degree by one, but ensures that log2(1) == 0
		p = _hlslpp256_mul_ps(p, _hlslpp256_sub_ps(m, _hlslpp256_set1_ps(1.0f)));

		n256 result = _hlslpp256_add_ps(p, e);

		// We can't compute a logarithm beyond this value, so we'll mark it as -infinity to indicate close to 0
		const n256 minusinf = _hlslpp256_castsi256_ps(_hlslpp256_set1_epi32(0xff800000));
		n256 ltminus127 = _hlslpp256_cmple_ps(result, log2_minus127);
		result = _hlslpp256_sel_ps(result, minusinf, ltminus127);

		// Check for negative values and return NaN
		const n256 nan = _hlslpp256_castsi256_ps(_hlslpp256_set1_epi32(0x7fffffff));
		n256 lt0 = _hlslpp256_cmplt_ps(x, _hlslpp256_setzero_ps());
		result = _hlslpp256_sel_ps(result, nan, lt0);

		return result;
	}

	hlslpp_inline n256 _hlslpp256_log10_ps(n256 x)
	{
		const n256 log10_2 = _hlslpp256_set1_ps(0.30102999566398119521f); // log10(2)
		return _hlslpp256_mul_ps(_hlslpp256_log2_ps(x), log10_2);
	}

	hlslpp_inline n256 _hlslpp256_log_ps(n256 x)
	{
		const n256 ln2 = _hlslpp256_set1_ps(0.69314718055994530942f); // ln(2)
		return _hlslpp256_mul_ps(_hlslpp256_log2_ps(x), ln2);
	}

	// See http://jrfonseca.blogspot.co.uk/2008/09/fast-sse2-pow-tables-or-polynomials.html for derivation
	inline n256 _hlslpp256_exp2_ps(n256 x)
	{
		const n256 exp2_c0 = _hlslpp256_set1_ps(1.0f);
		const n256 exp2_c1 = _hlslpp256_set1_ps(6.9315308e-1f);
		const n256 exp2_c2 = _hlslpp256_set1_ps(2.4015361e-1f);
		const n256 exp2_c3 = _hlslpp256_set1_ps(5.5826318e-2f);
		const n256 exp2_c4 = _hlslpp256_set1_ps(8.9893397e-3f);
		const n256 exp2_c5 = _hlslpp256_set1_ps(1.8775767e-3f);

		const n256 exp2_129 = _hlslpp256_set1_ps(129.00000f);
		const n256 exp2_minus127 = _hlslpp256_set1_ps(-126.99999f);
		const n256i exp2_127i = _hlslpp256_set1_epi32(127);

		n256i ipart;
		n256 fpart, expipart, expfpart;

		// Clamp values
		x = _hlslpp256_min_ps(x, exp2_129);
		x = _hlslpp256_max_ps(x, exp2_minus127);

		// ipart = int(x - 0.5)
		ipart = _hlslpp256_cvtps_epi32(_hlslpp256_sub_ps(x, _hlslpp256_set1_ps(0.5f)));

		// fpart = x - ipart
		fpart = _hlslpp256_sub_ps(x, _hlslpp256_cvtepi32_ps(ipart));

		// expipart = (float) (1 << ipart)
		expipart = _hlslpp256_castsi256_ps(_hlslpp256_slli_epi32(_hlslpp256_add_epi32(ipart, exp2_127i), 23));

		// Minimax polynomial fit of 2^x, in range [-0.5, 0.5[
		expfpart = _hlslpp256_madd_ps(fpart, exp2_c5, exp2_c4);
		expfpart = _hlslpp256_madd_ps(fpart, expfpart, exp2_c3);
		expfpart = _hlslpp256_madd_ps(fpart, expfpart, exp2_c2);
		expfpart = _hlslpp256_madd_ps(fpart, expfpart, exp2_c1);
		expfpart = _hlslpp256_madd_ps(fpart, expfpart, exp2_c0);

		return _hlslpp256_mul_ps(expipart, expfpart);
	}

	hlslpp_inline n256 _hlslpp256_exp_ps(n256 x)
	{
		const n256 log2e = _hlslpp256_set1_ps(1.44269504088896340736f); // log2(e)
		return _hlslpp256_exp2_ps(_hlslpp256_mul_ps(x, log2e));
	}

	// https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/smoothstep.xhtml
	// x = (x - edge0) / (edge1 - edge0);
	// 0,           x <= 0
	// 3x^2 - 2x^3, 0 < x < 1
	// 1,           x >= 1
	hlslpp_inline n256 _hlslpp256_smoothstep_ps(n256 edge0, n256 edge1, n256 x)
	{
		x = _hlslpp256_sat_ps(_hlslpp256_div_ps(_hlslpp256_sub_ps(x, edge0), _hlslpp256_sub_ps(edge1, edge0))); // x = saturate((x - edge0) / (edge1 - edge0))
		n256 result = _hlslpp256_mul_ps(_hlslpp256_mul_ps(x, x), _hlslpp256_sub_ps(_hlslpp256_set1_ps(3.0f), _hlslpp256_add_ps(x, x))); // result = x^2(3 - 2x)
		return result;
	}

	// Hlsl, glsl and Cg behavior is to swap the operands.
	// http://http.developer.nvidia.com/Cg/step.html
	// https://www.opengl.org/sdk/docs/man/html/step.xhtml
	hlslpp_inline n256 _hlslpp256_step_ps(n256 edge, n256 x)
	{
		return _hlslpp256_cmpge1_ps(x, edge);
	}

#if !defined(HLSLPP_SIN_IMPLEMENTATION)

		// Uses a minimax polynomial fitted to the [-pi/2, pi/2] range
	inline n256 _hlslpp256_sin_ps(n256 x)
	{
		const n256 sin_c1 = _hlslpp256_set1_ps(1.0f);
		const n256 sin_c3 = _hlslpp256_set1_ps(-1.6665578e-1f);
		const n256 sin_c5 = _hlslpp256_set1_ps( 8.3109378e-3f);
		const n256 sin_c7 = _hlslpp256_set1_ps(-1.84477486e-4f);

		// Range reduction (into [-pi, pi] range)
		// Formula is x = x - round(x / 2pi) * 2pi
		const n256 twoPi = _hlslpp256_set1_ps(6.28318530f);
		const n256 invTwoPi = _hlslpp256_set1_ps(0.15915494f);
		x = _hlslpp256_subm_ps(x, _hlslpp256_round_ps(_hlslpp256_mul_ps(x, invTwoPi)), twoPi);

		n256 gtpi2      = _hlslpp256_cmpgt_ps(x, _hlslpp256_set1_ps(1.57079632f));
		n256 ltminusPi2 = _hlslpp256_cmplt_ps(x, _hlslpp256_set1_ps(-1.57079632f));

		n256 ox = x;

		// Use identities/mirroring to remap into the range of the minimax polynomial
		const n256 minusPi = _hlslpp256_set1_ps(-3.14159265f);
		x = _hlslpp256_sel_ps(x, _hlslpp256_sub_ps(_hlslpp256_set1_ps(3.14159265f), ox), gtpi2);
		x = _hlslpp256_sel_ps(x, _hlslpp256_sub_ps(minusPi, ox), ltminusPi2);

		n256 x2 = _hlslpp256_mul_ps(x, x);
		n256 result;
		result = _hlslpp256_madd_ps(x2, sin_c7, sin_c5);
		result = _hlslpp256_madd_ps(x2, result, sin_c3);
		result = _hlslpp256_madd_ps(x2, result, sin_c1);
		result = _hlslpp256_mul_ps(result, x);
		return result;
	}

#endif

#if !defined(HLSLPP_COS_IMPLEMENTATION)

	hlslpp_inline n256 _hlslpp256_cos_ps(n256 x)
	{
		return _hlslpp256_sin_ps(_hlslpp256_sub_ps(_hlslpp256_set1_ps(1.57079632f), x));
	}

#endif

#if !defined(HLSLPP_TAN_IMPLEMENTATION)

	// Uses a minimax polynomial fitted to the [-pi/4, pi/4] range
	inline n256 _hlslpp256_tan_ps(n256 x)
	{
		const n256 tan_c1 = _hlslpp256_set1_ps(1.0f);
		const n256 tan_c3 = _hlslpp256_set1_ps(3.329923284e-1f);
		const n256 tan_c5 = _hlslpp256_set1_ps(1.374784343e-1f);
		const n256 tan_c7 = _hlslpp256_set1_ps(3.769634481e-2f);
		const n256 tan_c9 = _hlslpp256_set1_ps(4.609737727e-2f);

		// Range reduction (into [-pi/2, pi/2] range)
		// Formula is x = x - round(x / pi) * pi
		const n256 invPi = _hlslpp256_set1_ps(0.31830988f);
		x = _hlslpp256_subm_ps(x, _hlslpp256_round_ps(_hlslpp256_mul_ps(x, invPi)), _hlslpp256_set1_ps(3.14159265f));

		const n256 piOver4 = _hlslpp256_set1_ps(0.78539816f);
		const n256 minusPiOver4 = _hlslpp256_set1_ps(-0.78539816f);
		n256 gtPi4      = _hlslpp256_cmpgt_ps(x, piOver4);
		n256 ltMinusPi4 = _hlslpp256_cmplt_ps(x, minusPiOver4);
		n256 gtltPi4    = _hlslpp256_or_ps(gtPi4, ltMinusPi4);

		x = _hlslpp256_sel_ps(x, _hlslpp256_sub_ps(_hlslpp256_set1_ps(1.57079632f), x), gtPi4);
		x = _hlslpp256_sel_ps(x, _hlslpp256_sub_ps(_hlslpp256_set1_ps(-1.57079632f), x), ltMinusPi4);

		n256 x2 = _hlslpp256_mul_ps(x, x);
		n256 centerResult;
		centerResult = _hlslpp256_madd_ps(x2, tan_c9, tan_c7);
		centerResult = _hlslpp256_madd_ps(x2, centerResult, tan_c5);
		centerResult = _hlslpp256_madd_ps(x2, centerResult, tan_c3);
		centerResult = _hlslpp256_madd_ps(x2, centerResult, tan_c1);
		centerResult = _hlslpp256_mul_ps(centerResult, x);				// Valid within [-pi/4, pi/4]

		n256 lateralResult = _hlslpp256_div_ps(_hlslpp256_set1_ps(1.0f), centerResult); // Valid in [-pi/2, -pi/4) U (pi/4, pi/2]

		n256 result = _hlslpp256_sel_ps(centerResult, lateralResult, gtltPi4);

		return result;
	}

#endif

#if !defined(HLSLPP_ACOS_IMPLEMENTATION)

	// Max error vs. std::acos
	// SSE : 1.54972076e-6
	inline n256 _hlslpp256_acos_ps(n256 x)
	{
		const n256 asinacos_c0 = _hlslpp256_set1_ps(1.57079632f);
		const n256 asinacos_c1 = _hlslpp256_set1_ps(-2.145329213e-1f);
		const n256 asinacos_c2 = _hlslpp256_set1_ps(8.797308928e-2f);
		const n256 asinacos_c3 = _hlslpp256_set1_ps(-4.513026638e-2f);
		const n256 asinacos_c4 = _hlslpp256_set1_ps(1.946746668e-2f);
		const n256 asinacos_c5 = _hlslpp256_set1_ps(-4.360132611e-3f);

		// We use the trigonometric identity acos(x) = pi - acos(-x) to mirror [0, 1]
		// into the [-1, 0] range
		n256 ltZero = _hlslpp256_cmplt_ps(x, _hlslpp256_setzero_ps());
		x = _hlslpp256_sel_ps(x, _hlslpp256_neg_ps(x), ltZero);

		n256 sqrt1minusx = _hlslpp256_sqrt_ps(_hlslpp256_sub_ps(_hlslpp256_set1_ps(1.0f), x));

		n256 result;
		result = _hlslpp256_madd_ps(x, asinacos_c5, asinacos_c4);
		result = _hlslpp256_madd_ps(x, result, asinacos_c3);
		result = _hlslpp256_madd_ps(x, result, asinacos_c2);
		result = _hlslpp256_madd_ps(x, result, asinacos_c1);
		result = _hlslpp256_madd_ps(x, result, asinacos_c0);
		result = _hlslpp256_mul_ps(result, sqrt1minusx);

		result = _hlslpp256_sel_ps(result, _hlslpp256_sub_ps(_hlslpp256_set1_ps(3.14159265f), result), ltZero); // Select the [0, 1] or [-1, 0] result

		const n256 nan = _hlslpp256_castsi256_ps(_hlslpp256_set1_epi32(0x7fffffff));
		n256 gtltOne = _hlslpp256_cmpgt_ps(_hlslpp256_abs_ps(x), _hlslpp256_set1_ps(1.0f));	// > 1 || < -1
		result = _hlslpp256_sel_ps(result, nan, gtltOne);			// Select NaN if input out of range

		return result;
	}

#endif

#if !defined(HLSLPP_ASIN_IMPLEMENTATION)

	// Max error vs. std::asin
	// SSE : 1.5348196e-6
	inline n256 _hlslpp256_asin_ps(n256 x)
	{
		const n256 asinacos_c0 = _hlslpp256_set1_ps(1.57079632f);
		const n256 asinacos_c1 = _hlslpp256_set1_ps(-2.145329213e-1f);
		const n256 asinacos_c2 = _hlslpp256_set1_ps(8.797308928e-2f);
		const n256 asinacos_c3 = _hlslpp256_set1_ps(-4.513026638e-2f);
		const n256 asinacos_c4 = _hlslpp256_set1_ps(1.946746668e-2f);
		const n256 asinacos_c5 = _hlslpp256_set1_ps(-4.360132611e-3f);

		// We use the trigonometric identity asin(x) = -asin(-x) to mirror [0, 1] into the [-1, 0] range
		n256 ltZero = _hlslpp256_cmplt_ps(x, _hlslpp256_setzero_ps());
		x = _hlslpp256_sel_ps(x, _hlslpp256_neg_ps(x), ltZero);

		n256 sqrt1minusx = _hlslpp256_sqrt_ps(_hlslpp256_sub_ps(_hlslpp256_set1_ps(1.0f), x));

		n256 result;
		result = _hlslpp256_madd_ps(x, asinacos_c5, asinacos_c4);
		result = _hlslpp256_madd_ps(x, result, asinacos_c3);
		result = _hlslpp256_madd_ps(x, result, asinacos_c2);
		result = _hlslpp256_madd_ps(x, result, asinacos_c1);
		result = _hlslpp256_madd_ps(x, result, asinacos_c0);
		result = _hlslpp256_subm_ps(_hlslpp256_set1_ps(1.57079632f), result, sqrt1minusx); // pi/2 - result * sqrt(1 - x)

		result = _hlslpp256_sel_ps(result, _hlslpp256_neg_ps(result), ltZero);	// Select the [0, 1] or [-1, 0] result

		const n256 nan = _hlslpp256_castsi256_ps(_hlslpp256_set1_epi32(0x7fffffff));
		n256 gtltOne = _hlslpp256_cmpgt_ps(_hlslpp256_abs_ps(x), _hlslpp256_set1_ps(1.0f));		// > 1 || < -1
		result = _hlslpp256_sel_ps(result, nan, gtltOne);				// Select NaN if input out of range

		return result;
	}

#endif

#if !defined(HLSLPP_ATAN_IMPLEMENTATION)

	// Max error vs. std::atan
	// SSE : 2.74181366e-6
	inline n256 _hlslpp256_atan_ps(n256 x)
	{
		const n256 atan_c1 = _hlslpp256_set1_ps(1.0f);
		const n256 atan_c3 = _hlslpp256_set1_ps(-3.329452768e-1f);
		const n256 atan_c5 = _hlslpp256_set1_ps(1.949865716e-1f);
		const n256 atan_c7 = _hlslpp256_set1_ps(-1.192157627e-1f);
		const n256 atan_c9 = _hlslpp256_set1_ps(5.506335136e-2f);
		const n256 atan_c11 = _hlslpp256_set1_ps(-1.249072006e-2f);

		n256 ltgtOne = _hlslpp256_cmpgt_ps(_hlslpp256_abs_ps(x), _hlslpp256_set1_ps(1.0f)); // Check if outside the [-1, 1] range
		n256 gtOne = _hlslpp256_cmpgt_ps(x, _hlslpp256_set1_ps(1.0f));				 // Check if input > 1 (as we need to select the constant later)

		x = _hlslpp256_sel_ps(x, _hlslpp256_div_ps(_hlslpp256_set1_ps(1.0f), x), ltgtOne);

		n256 x2 = _hlslpp256_mul_ps(x, x);
		n256 result;
		result = _hlslpp256_madd_ps(x2, atan_c11, atan_c9);
		result = _hlslpp256_madd_ps(x2, result, atan_c7);
		result = _hlslpp256_madd_ps(x2, result, atan_c5);
		result = _hlslpp256_madd_ps(x2, result, atan_c3);
		result = _hlslpp256_madd_ps(x2, result, atan_c1);
		result = _hlslpp256_mul_ps(x, result);

		// if(abs(x) < 1)	return result
		// if(x >  1)		return pi/2 - result
		// if(x < -1)		return -pi/2 - result

		n256 outRangeK = _hlslpp256_sel_ps(_hlslpp256_set1_ps(-1.57079632f), _hlslpp256_set1_ps(1.57079632f), gtOne);
		n256 outRangeResult = _hlslpp256_sub_ps(outRangeK, result);

		result = _hlslpp256_sel_ps(result, outRangeResult, ltgtOne);
		return result;
	}

#endif

#if !defined(HLSLPP_ATAN2_IMPLEMENTATION)

	// Use definition from Wikipedia: https://en.wikipedia.org/wiki/Atan2
	inline n256 _hlslpp256_atan2_ps(n256 y, n256 x)
	{
		n256 isxgt0 = _hlslpp256_cmpgt_ps(x, _hlslpp256_setzero_ps()); // x > 0
		n256 isxeq0 = _hlslpp256_cmpeq_ps(x, _hlslpp256_setzero_ps()); // x == 0
		n256 isxlt0 = _hlslpp256_cmplt_ps(x, _hlslpp256_setzero_ps()); // x < 0

		n256 isyge0 = _hlslpp256_cmpge_ps(y, _hlslpp256_setzero_ps()); // y >= 0
		n256 isygt0 = _hlslpp256_cmpgt_ps(y, _hlslpp256_setzero_ps()); // y > 0
		n256 isylt0 = _hlslpp256_cmplt_ps(y, _hlslpp256_setzero_ps()); // y < 0

		n256 atanydivx = _hlslpp256_atan_ps(_hlslpp256_div_ps(y, x)); // atan(y / x)
		n256 atanydivxpluspi = _hlslpp256_add_ps(atanydivx, _hlslpp256_set1_ps(3.14159265f));   // atan(y / x) + pi
		n256 atanydivxminuspi = _hlslpp256_sub_ps(atanydivx, _hlslpp256_set1_ps(3.14159265f));  // atan(y / x) - pi

		n256 isxlt0yge0 = _hlslpp256_and_ps(isxlt0, isyge0);
		n256 isxlt0ylt0 = _hlslpp256_and_ps(isxlt0, isylt0);
		n256 isxeq0ygt0 = _hlslpp256_and_ps(isxeq0, isygt0);
		n256 isxeq0ylt0 = _hlslpp256_and_ps(isxeq0, isylt0);

		// If x == 0 and y == 0, return NaN
		const n256 nan = _hlslpp256_castsi256_ps(_hlslpp256_set1_epi32(0x7fffffff));
		n256 result = _hlslpp256_sel_ps(nan, atanydivx, isxgt0);
		result = _hlslpp256_sel_ps(result, atanydivxpluspi, isxlt0yge0);
		result = _hlslpp256_sel_ps(result, atanydivxminuspi, isxlt0ylt0);
		result = _hlslpp256_sel_ps(result, _hlslpp256_set1_ps(1.57079632f), isxeq0ygt0);
		result = _hlslpp256_sel_ps(result, _hlslpp256_set1_ps(-1.57079632f), isxeq0ylt0);
		return result;
	}

#endif

#if !defined(HLSLPP_SINH_IMPLEMENTATION)

	// sinh(x) = (exp(x) - exp(-x)) / 2.0
	hlslpp_inline n256 _hlslpp256_sinh_ps(n256 x)
	{
		n256 expx = _hlslpp256_exp_ps(x);
		n256 exp_minusx = _hlslpp256_rcp_ps(expx);
		return _hlslpp256_mul_ps(_hlslpp256_sub_ps(expx, exp_minusx), _hlslpp256_set1_ps(0.5f));
	}

#endif

#if !defined(HLSLPP_COSH_IMPLEMENTATION)

	// cosh(x) = (exp(x) + exp(-x)) / 2.0
	hlslpp_inline n256 _hlslpp256_cosh_ps(n256 x)
	{
		n256 expx = _hlslpp256_exp_ps(x);
		n256 exp_minusx = _hlslpp256_rcp_ps(expx);
		return _hlslpp256_mul_ps(_hlslpp256_add_ps(expx, exp_minusx), _hlslpp256_set1_ps(0.5f));
	}

#endif

#if !defined(HLSLPP_TANH_IMPLEMENTATION)

	// tanh(x) = (exp(x) - exp(-x)) / (exp(x) + exp(-x))
	hlslpp_inline n256 _hlslpp256_tanh_ps(n256 x)
	{
		n256 expx = _hlslpp256_exp_ps(x);
		n256 exp_minusx = _hlslpp256_rcp_ps(expx);
		return _hlslpp256_div_ps(_hlslpp256_sub_ps(expx, exp_minusx), _hlslpp256_add_ps(expx, exp_minusx));
	}

#endif

	hlslpp_inline n256 _hlslpp256_reflect8_ps(n256 i, n256 n)
	{
		const n256 projection = _hlslpp256_mul_ps(n, _hlslpp256_perm_xxxx_xxxx_ps(_hlslpp256_dot8_ps(i, n)));
		return _hlslpp256_sub_ps(i, _hlslpp256_add_ps(projection, projection));
	}

	hlslpp_inline n256 _hlslpp256_refract8_ps(n256 i, n256 n, n128 ior)
	{
		n256 NdotI = _hlslpp256_dot8_ps(i, n);

		n256 NdotI4 = _hlslpp256_perm_xxxx_xxxx_ps(NdotI); // Propagate to all components (dot lives in x)

		n256 ior8 = _hlslpp256_set128_ps(ior, ior);

		n256 ior2      = _hlslpp256_mul_ps(ior8, ior8);             // ior^2
		n256 invNdotI2 = _hlslpp256_subm_ps(_hlslpp256_set1_ps(1.0f), NdotI4, NdotI4);  // 1.0 - dot(n, i)^2
		n256 k         = _hlslpp256_subm_ps(_hlslpp256_set1_ps(1.0f), ior2, invNdotI2); // k = 1.0 - ior^2 * (1.0 - dot(n, i)^2)

		n256 sqrtK          = _hlslpp256_sqrt_ps(k);                       // sqrt(k)
		n256 iorNdotISqrtk  = _hlslpp256_madd_ps(ior8, NdotI4, sqrtK);     // ior * dot(n, i) + sqrt(k)
		n256 iorNdotISqrtkn = _hlslpp256_mul_ps(iorNdotISqrtk, n);         // (ior * dot(n, i) + sqrt(k)) * n
		n256 result         = _hlslpp256_msub_ps(ior8, i, iorNdotISqrtkn); // ior * i - (ior * dot(n, i) + sqrt(k)) * n

		n256 klt0 = _hlslpp256_cmplt_ps(k, _hlslpp256_setzero_ps()); // Whether k was less than 0

		return _hlslpp256_sel_ps(result, _hlslpp256_setzero_ps(), klt0); // Select between 0 and the result 
	}

	struct float8
	{
		hlslpp_inline float8() hlslpp_noexcept {}
		hlslpp_inline float8(const float8& f) hlslpp_noexcept : vec(f.vec) {}
		explicit hlslpp_inline float8(n256 vec) hlslpp_noexcept : vec(vec) {}
		explicit hlslpp_inline float8(const float1& f) hlslpp_noexcept : vec(_hlslpp256_set128_ps(_hlslpp_perm_xxxx_ps(f.vec), _hlslpp_perm_xxxx_ps(f.vec))) {}

		template<typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8>
		hlslpp_inline float8(T1 f1, T2 f2, T3 f3, T4 f4, T5 f5, T6 f6, T7 f7, T8 f8, hlslpp_enable_if_number_8(T1, T2, T3, T4, T5, T6, T7, T8)) 
			hlslpp_noexcept : vec(_hlslpp256_set_ps(float(f1), float(f2), float(f3), float(f4), float(f5), float(f6), float(f7), float(f8))) {}

		template<typename T>
		float8(T f, hlslpp_enable_if_number(T)) hlslpp_noexcept : vec(_hlslpp256_set1_ps(float(f))) {}

		/*hlslpp_inline float8(const float1& f1, const float1& f2, const float1& f3, const float1& f4) { vec = _hlslpp_blend_ps(_hlslpp_shuf_xxxx_ps(f1.vec, f3.vec), _hlslpp_shuf_xxxx_ps(f2.vec, f4.vec), HLSLPP_BLEND_MASK(1, 0, 1, 0)); }

		hlslpp_inline float8(const float2& f1, const float1& f2, const float1& f3) { vec = _hlslpp_blend_ps(_hlslpp_shuf_xyxx_ps(f1.vec, f2.vec), _hlslpp_perm_xxxx_ps(f3.vec), HLSLPP_BLEND_MASK(1, 1, 1, 0)); }
		hlslpp_inline float8(const float1& f1, const float2& f2, const float1& f3) { vec = _hlslpp_blend_ps(_hlslpp_shuf_xxxx_ps(f1.vec, f3.vec), _hlslpp_perm_xxyx_ps(f2.vec), HLSLPP_BLEND_MASK(1, 0, 0, 1)); }
		hlslpp_inline float8(const float1& f1, const float1& f2, const float2& f3) { vec = _hlslpp_blend_ps(_hlslpp_shuf_xxxy_ps(f1.vec, f3.vec), _hlslpp_perm_xxxx_ps(f2.vec), HLSLPP_BLEND_MASK(1, 0, 1, 1)); }

		hlslpp_inline float8(const float2& f1, const float2& f2) { vec = _hlslpp_shuf_xyxy_ps(f1.vec, f2.vec); }

		hlslpp_inline float8(const float1& f1, const float3& f2) { vec = _hlslpp_blend_ps(f1.vec, _hlslpp_perm_xxyz_ps(f2.vec), HLSLPP_BLEND_MASK(1, 0, 0, 0)); }
		hlslpp_inline float8(const float3& f1, const float1& f2) { vec = _hlslpp_blend_ps(f1.vec, _hlslpp_perm_xxxx_ps(f2.vec), HLSLPP_BLEND_MASK(1, 1, 1, 0)); }

		hlslpp_inline float8(const int4& i);*/

		hlslpp_inline float8(float8&& f) hlslpp_noexcept : vec(f.vec) {}
		hlslpp_inline float8& operator = (float8&& f) hlslpp_noexcept { vec = f.vec; return *this; }

		float& operator[](int N)
		{
			hlslpp_assert(N >= 0 && N <= 7);
			return f32[N];
		}

		const float& operator[](int N) const
		{
			hlslpp_assert(N >= 0 && N <= 7);
			return f32[N];
		}

		union
		{
			n256 vec;
			float f32[8];
		};
	};

	// We cannot have swizzle members like with smaller vectors, the combinatorial explosion of template instantiations is
	// impossible to compile. Therefore, a free function seems like the most convenient interface, especially if we plan to
	// introduce float16 later.
	template<int X, int Y, int Z, int W, int A, int B, int C, int D>
	float8 swizzle(const float8& v)
	{
		return float8(_hlslpp256_perm_ps(v.vec, X, Y, Z, W, A, B, C, D));
	}

	// Operators

	hlslpp_inline_nodiscard float8 operator + (const float8& f1, const float8& f2) { return float8(_hlslpp256_add_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 operator + (const float8& f1, const float1& f2)
	{
		n128 perm_xxxx = _hlslpp_perm_xxxx_ps(f2.vec);
		return float8(_hlslpp256_add_ps(f1.vec, _hlslpp256_set128_ps(perm_xxxx, perm_xxxx)));
	}

	hlslpp_inline_nodiscard float8 operator - (const float8& f1, const float8& f2) { return float8(_hlslpp256_sub_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 operator - (const float8& f1, const float1& f2)
	{
		n128 perm_xxxx = _hlslpp_perm_xxxx_ps(f2.vec);
		return float8(_hlslpp256_sub_ps(f1.vec, _hlslpp256_set128_ps(perm_xxxx, perm_xxxx)));
	}

	hlslpp_inline_nodiscard float8 operator * (const float8& f1, const float8& f2) { return float8(_hlslpp256_mul_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 operator * (const float8& f1, const float1& f2)
	{
		n128 perm_xxxx = _hlslpp_perm_xxxx_ps(f2.vec);
		return float8(_hlslpp256_mul_ps(f1.vec, _hlslpp256_set128_ps(perm_xxxx, perm_xxxx)));
	}

	hlslpp_inline_nodiscard float8 operator / (const float8& f1, const float8& f2) { return float8(_hlslpp256_div_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 operator / (const float8& f1, const float1& f2)
	{
		n128 perm_xxxx = _hlslpp_perm_xxxx_ps(f2.vec);
		return float8(_hlslpp256_div_ps(f1.vec, _hlslpp256_set128_ps(perm_xxxx, perm_xxxx)));
	}

	hlslpp_inline_nodiscard float8 operator % (const float8& f1, const float8& f2) { return float8(_hlslpp256_fmod_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 operator % (const float8& f1, const float1& f2)
	{
		n128 perm_xxxx = _hlslpp_perm_xxxx_ps(f2.vec);
		return float8(_hlslpp256_fmod_ps(f1.vec, _hlslpp256_set128_ps(perm_xxxx, perm_xxxx)));
	}

	hlslpp_inline_nodiscard float8 operator - (const float8& f) { return float8(_hlslpp256_neg_ps(f.vec)); }

	hlslpp_inline float8& operator += (float8& f1, const float8& f2) { f1 = f1 + f2; return f1; }

	hlslpp_inline float8& operator -= (float8& f1, const float8& f2) { f1 = f1 - f2; return f1; }

	hlslpp_inline float8& operator *= (float8& f1, const float8& f2) { f1 = f1 * f2; return f1; }

	hlslpp_inline float8& operator /= (float8& f1, const float8& f2) { f1 = f1 / f2; return f1; }

	hlslpp_inline float8& operator %= (float8& f1, const float8& f2) { f1 = f1 % f2; return f1; }


	// Pre-increment

	hlslpp_inline float8& operator ++ (float8& f) { f = f + float8(_hlslpp256_set1_ps(1.0f)); return f; }
	hlslpp_inline float8& operator -- (float8& f) { f = f - float8(_hlslpp256_set1_ps(1.0f)); return f; }

	// Post-increment

	hlslpp_inline float8 operator ++ (float8& f, int) { float8 tmp = f; f = f + float8(_hlslpp256_set1_ps(1.0f)); return tmp; }
	hlslpp_inline float8 operator -- (float8& f, int) { float8 tmp = f; f = f - float8(_hlslpp256_set1_ps(1.0f)); return tmp; }

	//------------------------------------------------------------------------------------------------------------------------
	// float1 and swizzle1 need special overloads to disambiguate between our operators/functions and built-in float operators
	// and functions that are part of common headers such as cmath, math.h, algorithm, etc
	//------------------------------------------------------------------------------------------------------------------------

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator + (const float8& f1, T f2) { return f1 + float8(f2); }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator + (T f1, const float8& f2) { return float8(f1) + f2; }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator - (const float8& f1, T f2) { return f1 - float8(f2); }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator - (T f1, const float8& f2) { return float8(f1) - f2; }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator * (const float8& f1, T f2) { return f1 * float8(f2); }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator * (T f1, const float8& f2) { return float8(f1) * f2; }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator / (const float8& f1, T f2) { return f1 / float8(f2); }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator / (T f1, const float8& f2) { return float8(f1) / f2; }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator % (const float8& f1, T f2) { return f1 % float8(f2); }

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) operator % (T f1, const float8& f2) { return float8(f1) % f2; }

	hlslpp_inline_nodiscard float8 operator == (const float8& f1, const float8& f2) { return float8(_hlslpp256_cmpeq1_ps(f1.vec, f2.vec)); }
	
	hlslpp_inline_nodiscard float8 operator != (const float8& f1, const float8& f2) { return float8(_hlslpp256_cmpneq1_ps(f1.vec, f2.vec)); }
	
	hlslpp_inline_nodiscard float8 operator > (const float8& f1, const float8& f2) { return float8(_hlslpp256_cmpgt1_ps(f1.vec, f2.vec)); }
	
	hlslpp_inline_nodiscard float8 operator >= (const float8& f1, const float8& f2) { return float8(_hlslpp256_cmpge1_ps(f1.vec, f2.vec)); }
	
	hlslpp_inline_nodiscard float8 operator < (const float8& f1, const float8& f2) { return float8(_hlslpp256_cmplt1_ps(f1.vec, f2.vec)); }
	
	hlslpp_inline_nodiscard float8 operator <= (const float8& f1, const float8& f2) { return float8(_hlslpp256_cmple1_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 abs(const float8& f) { return float8(_hlslpp256_abs_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 acos(const float8& f) { return float8(_hlslpp256_acos_ps(f.vec)); }

	hlslpp_inline bool all(const float8& f) { return _hlslpp256_all8_ps(f.vec); }

	hlslpp_inline bool any(const float8& f) { return _hlslpp256_any8_ps(f.vec); }

	hlslpp_inline_nodiscard float8 asin(const float8& f) { return float8(_hlslpp256_asin_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 atan(const float8& f) { return float8(_hlslpp256_atan_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 atan2(const float8& y, const float8& x) { return float8(_hlslpp256_atan2_ps(y.vec, x.vec)); }

	hlslpp_inline_nodiscard float8 ceil(const float8& f) { return float8(_hlslpp256_ceil_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 clamp(const float8& f, const float8& minf, const float8& maxf) { return float8(_hlslpp256_clamp_ps(f.vec, minf.vec, maxf.vec)); }

	hlslpp_inline_nodiscard float8 copysign(const float8& from, const float8& to) { return float8(_hlslpp256_copysign_ps(from.vec, to.vec)); }

	hlslpp_inline_nodiscard float8 cos(const float8& f) { return float8(_hlslpp256_cos_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 cosh(const float8& f) { return float8(_hlslpp256_cosh_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 degrees(const float8& f) { return float8(_hlslpp256_mul_ps(f.vec, _hlslpp256_set1_ps(constants_float::rad2deg))); }

	hlslpp_inline_nodiscard float1 dot(const float8& f1, const float8& f2) { return float1(_hlslpp256_low_ps(_hlslpp256_dot8_ps(f1.vec, f2.vec))); }

	hlslpp_inline_nodiscard float8 exp(const float8& f) { return float8(_hlslpp256_exp_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 exp2(const float8& f) { return float8(_hlslpp256_exp2_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 floor(const float8& f) { return float8(_hlslpp256_floor_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 fmod(const float8& f1, const float8& f2) { return float8(_hlslpp256_fmod_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 frac(const float8& f) { return float8(_hlslpp256_frac_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 isfinite(const float8& f) { return float8(_hlslpp256_and_ps(_hlslpp256_isfinite_ps(f.vec), _hlslpp256_set1_ps(1.0f))); }

	hlslpp_inline_nodiscard float8 isinf(const float8& f) { return float8(_hlslpp256_and_ps(_hlslpp256_isinf_ps(f.vec), _hlslpp256_set1_ps(1.0f))); }

	hlslpp_inline_nodiscard float8 isnan(const float8& f) { return float8(_hlslpp256_and_ps(_hlslpp256_isnan_ps(f.vec), _hlslpp256_set1_ps(1.0f))); }

	hlslpp_inline_nodiscard float1 length(const float8& f) { return float1(_hlslpp256_low_ps(_hlslpp256_sqrt_ps(_hlslpp256_dot8_ps(f.vec, f.vec)))); }

	hlslpp_inline_nodiscard float8 lerp(const float8& f1, const float8& f2, const float8& a) { return float8(_hlslpp256_lerp_ps(f1.vec, f2.vec, a.vec)); }

	hlslpp_inline_nodiscard float8 log(const float8& f) { return float8(_hlslpp256_log_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 log2(const float8& f) { return float8(_hlslpp256_log2_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 log10(const float8& f) { return float8(_hlslpp256_log10_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 min(const float8& f1, const float8& f2) { return float8(_hlslpp256_min_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 mad(const float8& f1, const float8& f2, const float8& f3) { return float8(_hlslpp256_madd_ps(f1.vec, f2.vec, f3.vec)); }

	hlslpp_inline_nodiscard float8 max(const float8& f1, const float8& f2) { return float8(_hlslpp256_max_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 modf(const float8& f1, float8& integerPart)
	{
		n256 signedFrac, signedInteger;
		_hlslpp256_modf_ps(f1.vec, signedInteger, signedFrac);
		integerPart = float8(signedInteger);
		return float8(signedFrac);
	}

	hlslpp_inline_nodiscard float8 normalize(const float8& f) { return float8(_hlslpp256_div_ps(f.vec, _hlslpp256_perm_xxxx_xxxx_ps(_hlslpp256_sqrt_ps(_hlslpp256_dot8_ps(f.vec, f.vec))))); }

	hlslpp_inline_nodiscard float8 pow(const float8& f1, const float8& f2) { return float8(_hlslpp256_exp2_ps(_hlslpp256_mul_ps(f2.vec, _hlslpp256_log2_ps(f1.vec)))); }

	hlslpp_inline_nodiscard float8 radians(const float8& f) { return float8(_hlslpp256_mul_ps(f.vec, _hlslpp256_set1_ps(constants_float::deg2rad))); }

	hlslpp_inline_nodiscard float8 rcp(const float8& f) { return float8(_hlslpp256_rcp_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 reflect(const float8& i, const float8& n) { return float8(_hlslpp256_reflect8_ps(i.vec, n.vec)); }

	hlslpp_inline_nodiscard float8 refract(const float8& i, const float8& n, const float1& ior) { return float8(_hlslpp256_refract8_ps(i.vec, n.vec, ior.vec)); }

	hlslpp_inline_nodiscard float8 rsqrt(const float8& f) { return float8(_hlslpp256_rsqrt_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 round(const float8& f) { return float8(_hlslpp256_round_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 saturate(const float8& f) { return float8(_hlslpp256_sat_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 sign(const float8& f) { return float8(_hlslpp256_sign_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 sin(const float8& f) { return float8(_hlslpp256_sin_ps(f.vec)); }

	hlslpp_inline void sincos(const float8& f, float8& s, float8& c) { s = float8(_hlslpp256_sin_ps(f.vec)); c = float8(_hlslpp256_cos_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 sinh(const float8& f) { return float8(_hlslpp256_sinh_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 smoothstep(const float8& f1, const float8& f2, const float8& a) { return float8(_hlslpp256_smoothstep_ps(f1.vec, f2.vec, a.vec)); }

	hlslpp_inline_nodiscard float8 sqrt(const float8& f) { return float8(_hlslpp256_sqrt_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 step(const float8& f1, const float8& f2) { return float8(_hlslpp256_step_ps(f1.vec, f2.vec)); }

	hlslpp_inline_nodiscard float8 tan(const float8& f) { return float8(_hlslpp256_tan_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 tanh(const float8& f) { return float8(_hlslpp256_tanh_ps(f.vec)); }

	hlslpp_inline_nodiscard float8 trunc(const float8& f) { return float8(_hlslpp256_trunc_ps(f.vec)); }

	hlslpp_inline void store(float* dst, const float8& src)
	{
		_hlslpp256_store8_ps(dst, src.vec);
	}

	hlslpp_inline void load(float8& dst, const float* src)
	{
		_hlslpp256_load8_ps(dst.vec, src);
	}

	//--------------------------------------------------------------------------------------------------------------------------
	// Function disambiguation. This typically happens when pulling in math.h, <cmath> or <algorithm>, where functions now live
	// in the global namespace. Due to implicit conversions, we need to clarify to the compiler which functions it needs to use.
	//--------------------------------------------------------------------------------------------------------------------------

	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) lerp(const float8& f1, const float8& f2, T a) { return lerp(f1, f2, float8(a)); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) lerp(const float8& f1, T f2, const float8& a) { return lerp(f1, float8(f2), a); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) lerp(T f1, const float8& f2, const float8& a) { return lerp(float8(f1), f2, a); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) lerp(const float8& f1, T f2, T a) { return lerp(f1, float8(f2), float8(a)); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) lerp(T f1, const float8& f2, T a) { return lerp(float8(f1), f2, float8(a)); }
	template<typename T> hlslpp_inline_nodiscard hlslpp_enable_if_return(T, float8) lerp(T f1, T f2, const float8& a) { return lerp(float8(f1), float8(f2), a); }
}

#if defined(HLSLPP_USE_IN_GLOBAL_NAMESPACE)

using namespace hlslpp;

#endif

#endif