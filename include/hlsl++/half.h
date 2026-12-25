#pragma once

#include "hlsl++/common.h"

namespace hlslpp
{
	class half;

	namespace binary
	{
		enum t
		{
			tag
		};
	}

	union float_bits
	{
		explicit float_bits(float f) : f(f) {}
		explicit float_bits(uint32_t u) : u(u) {}

		float f;
		uint32_t u;
	};

	// https://stackoverflow.com/questions/1659440/32-bit-to-16-bit-floating-point-conversion
	// Original algorithm used here had several problems. One is that the rounding wasn't correct. The other was its handling of denormals and NaN/infinity
	// We don't use it anymore, replaced it with an optimized table-based implementation

	// We follow the D3D convention for floating point conversion here
	// 
	// https://microsoft.github.io/DirectX-Specs/d3d/archive/D3D11_3_FunctionalSpec.htm
	// Round-to-zero must be used during conversion to another float format. If the target is an integer or fixed point format, round-to-nearest-even must be used, 
	// unless the conversion is explicitly documented in the spec using another rounding behavior, such as round-to-nearest for FLOAT->SNORM(3.2.3.4), FLOAT->UNORM(3.2.3.6), FLOAT->SRGB(3.2.3.8)
	// Other exceptions are the ftoi(22.13.3) and ftou(22.13.4) shader instructions, which use round-to-zero. 
	// Finally, the float-to-fixed(3.2.4.1) conversions used by the texture sampler and rasterizer have a specified tolerance measured in ULP(3.1.2) from an infinitely precise ideal.
	//
	// NaN in a higher range format must get converted to NaN representation in the lower range format
	//
	// 1) Discarding fraction bits truncates the magnitude for either sign
	// 2) Finite overflow saturates to +/-65504, and underflow preserves the sign of zero
	// 3) All NaNs are converted to a signed quiet NaN with all mantissa bits set. The original NaN payload is discarded for performance

	inline uint16_t float2half(float value)
	{
		// The sign and 8-bit biased exponent are an index into one of 512 entries from this 1KB table. Each entry holds a half base in bits [15, 6] and a right shift in bits [5, 0]
		// The shift selects which 16 bits of the packed word below to add to the base
		//
		// Entry      | Base without sign | Shift   | Result
		// [  0, 102] | 0                 | 24      | Zero, including all float32 subnormals
		// [103, 112] | 0                 | 126 - e | Subnormal half
		// [113, 142] | (e - 113) << 10   | 13      | Normal half
		// [143, 254] | 0x7B00            | 56      | 0x7B00 + 0xFF = 0x7BFF (largest finite half)
		// [     255] | 0x7C00            | 40      | Infinity or quiet NaN
		//
		// A normal half keeps 10 of the float's 23 fraction bits, so we shift by 13.
		// Below e = 113 (2^-14), each step down in exponent shifts the significand
		// one more place. At e = 102 the shift discards all 24 bits
		static const uint16_t Float2HalfTable[512] =
		{
			// [0, 102]
			0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u,
			0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u,
			0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u,
			0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u,
			0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u,
			0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u,
			0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u, 0x0018u,
			
			// [103, 112]
			0x0017u, 0x0016u, 0x0015u, 0x0014u, 0x0013u, 0x0012u, 0x0011u, 0x0010u, 0x000Fu, 0x000Eu,
			
			// [113, 142]
			0x000Du, 0x040Du, 0x080Du, 0x0C0Du, 0x100Du, 0x140Du, 0x180Du, 0x1C0Du, 0x200Du, 0x240Du, 0x280Du, 0x2C0Du, 0x300Du, 0x340Du, 0x380Du, 0x3C0Du, 
			0x400Du, 0x440Du, 0x480Du, 0x4C0Du, 0x500Du, 0x540Du, 0x580Du, 0x5C0Du, 0x600Du, 0x640Du, 0x680Du, 0x6C0Du, 0x700Du, 0x740Du,
			
			// [143, 254]
			0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u,
			0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u,
			0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u,
			0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u,
			0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u,
			0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u,
			0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u, 0x7B38u,
			
			// [255]
			0x7C28u,

			// With Sign

			// [0, 102]
			0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u,
			0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u,
			0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u,
			0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u,
			0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u,
			0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u,
			0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 0x8018u, 
			
			// [103, 112]
			0x8017u, 0x8016u, 0x8015u, 0x8014u, 0x8013u, 0x8012u, 0x8011u, 0x8010u, 0x800Fu, 0x800Eu, 0x800Du, 
			
			// [113, 142]
			0x840Du, 0x880Du, 0x8C0Du, 0x900Du, 0x940Du, 0x980Du, 0x9C0Du, 0xA00Du, 0xA40Du, 0xA80Du, 0xAC0Du, 0xB00Du, 0xB40Du, 0xB80Du, 0xBC0Du, 0xC00Du, 
			0xC40Du, 0xC80Du, 0xCC0Du, 0xD00Du, 0xD40Du, 0xD80Du, 0xDC0Du, 0xE00Du, 0xE40Du, 0xE80Du, 0xEC0Du, 0xF00Du, 0xF40Du, 
			
			// [143, 254]
			0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u,
			0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u,
			0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u,
			0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u,
			0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u,
			0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u,
			0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u, 0xFB38u,
			
			// [255]
			0xFC28u,
		};

		uint32_t value_as_uint = float_bits(value).u;

		// The index includes the sign, already placed at bit 15 in the base
		uint32_t table_entry = Float2HalfTable[value_as_uint >> 23];

		// Extract the base (10 bits)
		uint32_t base = table_entry & 0xFFC0u;

		// Extract the shift (6 bits)
		uint32_t shift = table_entry & 63u;

		// Pack three possible contributions so the same shift handles every input.
		// 1) Bits 0..23 hold the mantissa and the implicit leading 1 for subnormals
		// 2) The gap at bits 24..39 keeps the upper fields out of the result for shifts up to 24.
		// 3) Bits 40..55 hold 0 for infinity or 0x3FF for NaN. Only e = 255 reads this field, and any nonzero fraction bit counts, even one we would truncate.
		// 4) Bits 56..63 supply the low byte of the largest finite half on overflow.

		static const uint64_t ImplicitBit = 1ull << 23;

		static const uint64_t NaNPayload = 0x3FFull << 40;

		static const uint64_t OverflowBits = 0xFFull << 56;

		static const uint64_t FixedBits = OverflowBits | ImplicitBit;

		static const uint64_t FixedBitsWithNaN = FixedBits | NaNPayload;
		
		// Mantissa of the original float
		uint32_t mantissa = value_as_uint & 0x007FFFFFu;
		
		// OR the mantissa with the fixed bits
		uint64_t packed = mantissa | (mantissa == 0 ? FixedBits : FixedBitsWithNaN);

		// Shift all the packed alternatives with the shift defined by our table
		uint32_t shifted = static_cast<uint32_t>(packed >> shift);

		return static_cast<uint16_t>(base + shifted);
	}

	inline float half2float(uint16_t h)
	{
		const uint32_t e = (uint32_t)((h & 0x7C00) >> 10); // exponent
		const uint32_t m = (uint32_t)((h & 0x03FF) << 13); // mantissa
		const uint32_t v = float_bits((float)m).u >> 23; // evil log2 bit hack to count leading zeros in denormalized format
		const uint32_t result = 
			(uint32_t)((h & 0x8000) << 16) | 
			(uint32_t)((e != 0) * ((e + 112) << 23 | m)) |
			(uint32_t)(((e == 0) & (m != 0)) * ((v - 37) << 23 | ((m << (150 - v)) & 0x007FE000))); // sign : normalized : denormalized

		return float_bits(result).f;
	}

	hlslpp_inline uint32_t f32tof16(float f)
	{
		return (uint32_t)float2half(f);
	}

	hlslpp_inline float f16tof32(uint32_t h)
	{
		return half2float((uint16_t)h);
	}

	class half
	{
	public:

		half() : binary_value(0) {}

		explicit half(float f) : binary_value(float2half(f)) {}

		explicit half(binary::t, uint16_t binary_value) : binary_value(binary_value) {}

		operator float() const
		{
			return half2float(binary_value);
		}

	private:

		uint16_t binary_value;
	};

#if defined(HLSLPP_USER_DEFINED_LITERALS)

	namespace half_literal
	{
		inline half operator ""_h(long double value)
		{
			return half(binary::tag, float2half((float)value));
		}
	}

#endif
};

#if defined(HLSLPP_USE_IN_GLOBAL_NAMESPACE)

using namespace hlslpp;
using namespace hlslpp::half_literal;

#endif
