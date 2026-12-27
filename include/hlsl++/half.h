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
		// The sign and 8-bit biased exponent are an index into one of 512 entries from this 1KB table. Each entry holds a half base in bits [15:6] and a right shift in bits [5:0]
		// The shift selects which 16 bits of the packed word below to add to the base
		//
		// Entry      | Base without sign | Shift   | Result
		// [  0, 102] | 0                 | 24      | Zero, including all float32 denormals
		// [103, 112] | 0                 | 126 - e | Denormal half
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

			// Negative Values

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
		// 1) Bits [23:0] hold the mantissa and the implicit leading 1 for denormals
		// 2) The gap at bits [39:24] keeps the upper fields out of the result for shifts up to 24.
		// 3) Bits [55:40] hold 0 for infinity or 0x3FF for NaN. Only e = 255 reads this field, and any nonzero fraction bit counts, even one we would truncate.
		// 4) Bits [63:56] supply the low byte of the largest finite half on overflow.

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

	// Half input (16 bits)
	// |-------------- top byte ---------------|----- bottom byte ------|
	// | [15] | [14:10]  |        [9:8]        |         [7:0]          |
	// | Sign | Exponent | Top 2 mantissa bits | Bottom 8 mantissa bits |
	//
	// Half2FloatTableTop[top byte] (256 x 32 bits, 1 KB)
	// |  [31:21]   |  [20:6] |    [5:0]    |
	// | Float base |  Zeros  | Right shift |
	//
	// Half2FloatTableBottom[bottom byte] (256 x 64 bits, 2 KB)
	// | [63:57]  |     [56:43]     | [42:31]  |       [30]       |[29]|   [28:21]   | [20:10]  |    [9:2]    | [1:0]  |
	// |    0     | Small subnormal |    0     | Bottom byte != 0 |  0 | Bottom byte |    0     | Bottom byte |   0    |
	// The small subnormal field holds bits [29:16] of the float value (bottom byte * 2^-24).
	//
	// Half exponent | Top 2 mantissa bits | Right shift | Stored float exponent | Float bits from bottom table
	//    [1, 30]    |         Any         |      2      | Half exponent + 112   | [20:13]   Bottom byte
	//       0       |         01          |      0      | 111 (unbiased -16)    | [22:15]   Bottom byte
	//       0       |      10 or 11       |      1      | 112 (unbiased -15)    | [21:14]   Bottom byte
	//       0       |         00          |     40      | From bottom table     | [29:16]   Small subnormal or zero
	//      31       |         Any         |     21      | 255                   | [20:13]   Bottom byte, [22] quiet bit
	//
	// For exponent 31, either nonzero mantissa part sets the quiet bit. Both zero give infinity.
	//
	// Float output (32 bits) = float base OR (low 19 bits of the shifted bottom entry << 13)
	// | [31] | [30:23]  |       [22:13]        |    [12:0]    |
	// | Sign | Exponent | Top 10 mantissa bits | 13 zero bits |

	inline float half2float(uint16_t value)
	{
		static const uint32_t Half2FloatTableTop[256] =
		{
			// Positive values
			0x00000028u, 0x37800000u, 0x38000001u, 0x38400001u, 0x38800002u, 0x38A00002u, 0x38C00002u, 0x38E00002u, 0x39000002u, 0x39200002u, 0x39400002u, 0x39600002u, 0x39800002u, 0x39A00002u, 0x39C00002u, 0x39E00002u,
			0x3A000002u, 0x3A200002u, 0x3A400002u, 0x3A600002u, 0x3A800002u, 0x3AA00002u, 0x3AC00002u, 0x3AE00002u, 0x3B000002u, 0x3B200002u, 0x3B400002u, 0x3B600002u, 0x3B800002u, 0x3BA00002u, 0x3BC00002u, 0x3BE00002u,
			0x3C000002u, 0x3C200002u, 0x3C400002u, 0x3C600002u, 0x3C800002u, 0x3CA00002u, 0x3CC00002u, 0x3CE00002u, 0x3D000002u, 0x3D200002u, 0x3D400002u, 0x3D600002u, 0x3D800002u, 0x3DA00002u, 0x3DC00002u, 0x3DE00002u,
			0x3E000002u, 0x3E200002u, 0x3E400002u, 0x3E600002u, 0x3E800002u, 0x3EA00002u, 0x3EC00002u, 0x3EE00002u, 0x3F000002u, 0x3F200002u, 0x3F400002u, 0x3F600002u, 0x3F800002u, 0x3FA00002u, 0x3FC00002u, 0x3FE00002u,
			0x40000002u, 0x40200002u, 0x40400002u, 0x40600002u, 0x40800002u, 0x40A00002u, 0x40C00002u, 0x40E00002u, 0x41000002u, 0x41200002u, 0x41400002u, 0x41600002u, 0x41800002u, 0x41A00002u, 0x41C00002u, 0x41E00002u,
			0x42000002u, 0x42200002u, 0x42400002u, 0x42600002u, 0x42800002u, 0x42A00002u, 0x42C00002u, 0x42E00002u, 0x43000002u, 0x43200002u, 0x43400002u, 0x43600002u, 0x43800002u, 0x43A00002u, 0x43C00002u, 0x43E00002u,
			0x44000002u, 0x44200002u, 0x44400002u, 0x44600002u, 0x44800002u, 0x44A00002u, 0x44C00002u, 0x44E00002u, 0x45000002u, 0x45200002u, 0x45400002u, 0x45600002u, 0x45800002u, 0x45A00002u, 0x45C00002u, 0x45E00002u,
			0x46000002u, 0x46200002u, 0x46400002u, 0x46600002u, 0x46800002u, 0x46A00002u, 0x46C00002u, 0x46E00002u, 0x47000002u, 0x47200002u, 0x47400002u, 0x47600002u, 0x7F800015u, 0x7FE00015u, 0x7FC00015u, 0x7FE00015u,

			// Negative values
			0x80000028u, 0xB7800000u, 0xB8000001u, 0xB8400001u, 0xB8800002u, 0xB8A00002u, 0xB8C00002u, 0xB8E00002u, 0xB9000002u, 0xB9200002u, 0xB9400002u, 0xB9600002u, 0xB9800002u, 0xB9A00002u, 0xB9C00002u, 0xB9E00002u,
			0xBA000002u, 0xBA200002u, 0xBA400002u, 0xBA600002u, 0xBA800002u, 0xBAA00002u, 0xBAC00002u, 0xBAE00002u, 0xBB000002u, 0xBB200002u, 0xBB400002u, 0xBB600002u, 0xBB800002u, 0xBBA00002u, 0xBBC00002u, 0xBBE00002u,
			0xBC000002u, 0xBC200002u, 0xBC400002u, 0xBC600002u, 0xBC800002u, 0xBCA00002u, 0xBCC00002u, 0xBCE00002u, 0xBD000002u, 0xBD200002u, 0xBD400002u, 0xBD600002u, 0xBD800002u, 0xBDA00002u, 0xBDC00002u, 0xBDE00002u,
			0xBE000002u, 0xBE200002u, 0xBE400002u, 0xBE600002u, 0xBE800002u, 0xBEA00002u, 0xBEC00002u, 0xBEE00002u, 0xBF000002u, 0xBF200002u, 0xBF400002u, 0xBF600002u, 0xBF800002u, 0xBFA00002u, 0xBFC00002u, 0xBFE00002u,
			0xC0000002u, 0xC0200002u, 0xC0400002u, 0xC0600002u, 0xC0800002u, 0xC0A00002u, 0xC0C00002u, 0xC0E00002u, 0xC1000002u, 0xC1200002u, 0xC1400002u, 0xC1600002u, 0xC1800002u, 0xC1A00002u, 0xC1C00002u, 0xC1E00002u,
			0xC2000002u, 0xC2200002u, 0xC2400002u, 0xC2600002u, 0xC2800002u, 0xC2A00002u, 0xC2C00002u, 0xC2E00002u, 0xC3000002u, 0xC3200002u, 0xC3400002u, 0xC3600002u, 0xC3800002u, 0xC3A00002u, 0xC3C00002u, 0xC3E00002u,
			0xC4000002u, 0xC4200002u, 0xC4400002u, 0xC4600002u, 0xC4800002u, 0xC4A00002u, 0xC4C00002u, 0xC4E00002u, 0xC5000002u, 0xC5200002u, 0xC5400002u, 0xC5600002u, 0xC5800002u, 0xC5A00002u, 0xC5C00002u, 0xC5E00002u,
			0xC6000002u, 0xC6200002u, 0xC6400002u, 0xC6600002u, 0xC6800002u, 0xC6A00002u, 0xC6C00002u, 0xC6E00002u, 0xC7000002u, 0xC7200002u, 0xC7400002u, 0xC7600002u, 0xFF800015u, 0xFFE00015u, 0xFFC00015u, 0xFFE00015u,
		};

		static const uint64_t Half2FloatTableBottom[256] =
		{
			0x0000000000000000ull, 0x019C000040200004ull, 0x01A0000040400008ull, 0x01A200004060000Cull, 0x01A4000040800010ull, 0x01A5000040A00014ull, 0x01A6000040C00018ull, 0x01A7000040E0001Cull,
			0x01A8000041000020ull, 0x01A8800041200024ull, 0x01A9000041400028ull, 0x01A980004160002Cull, 0x01AA000041800030ull, 0x01AA800041A00034ull, 0x01AB000041C00038ull, 0x01AB800041E0003Cull,
			0x01AC000042000040ull, 0x01AC400042200044ull, 0x01AC800042400048ull, 0x01ACC0004260004Cull, 0x01AD000042800050ull, 0x01AD400042A00054ull, 0x01AD800042C00058ull, 0x01ADC00042E0005Cull,
			0x01AE000043000060ull, 0x01AE400043200064ull, 0x01AE800043400068ull, 0x01AEC0004360006Cull, 0x01AF000043800070ull, 0x01AF400043A00074ull, 0x01AF800043C00078ull, 0x01AFC00043E0007Cull,
			0x01B0000044000080ull, 0x01B0200044200084ull, 0x01B0400044400088ull, 0x01B060004460008Cull, 0x01B0800044800090ull, 0x01B0A00044A00094ull, 0x01B0C00044C00098ull, 0x01B0E00044E0009Cull,
			0x01B10000450000A0ull, 0x01B12000452000A4ull, 0x01B14000454000A8ull, 0x01B16000456000ACull, 0x01B18000458000B0ull, 0x01B1A00045A000B4ull, 0x01B1C00045C000B8ull, 0x01B1E00045E000BCull,
			0x01B20000460000C0ull, 0x01B22000462000C4ull, 0x01B24000464000C8ull, 0x01B26000466000CCull, 0x01B28000468000D0ull, 0x01B2A00046A000D4ull, 0x01B2C00046C000D8ull, 0x01B2E00046E000DCull,
			0x01B30000470000E0ull, 0x01B32000472000E4ull, 0x01B34000474000E8ull, 0x01B36000476000ECull, 0x01B38000478000F0ull, 0x01B3A00047A000F4ull, 0x01B3C00047C000F8ull, 0x01B3E00047E000FCull,

			0x01B4000048000100ull, 0x01B4100048200104ull, 0x01B4200048400108ull, 0x01B430004860010Cull, 0x01B4400048800110ull, 0x01B4500048A00114ull, 0x01B4600048C00118ull, 0x01B4700048E0011Cull,
			0x01B4800049000120ull, 0x01B4900049200124ull, 0x01B4A00049400128ull, 0x01B4B0004960012Cull, 0x01B4C00049800130ull, 0x01B4D00049A00134ull, 0x01B4E00049C00138ull, 0x01B4F00049E0013Cull,
			0x01B500004A000140ull, 0x01B510004A200144ull, 0x01B520004A400148ull, 0x01B530004A60014Cull, 0x01B540004A800150ull, 0x01B550004AA00154ull, 0x01B560004AC00158ull, 0x01B570004AE0015Cull,
			0x01B580004B000160ull, 0x01B590004B200164ull, 0x01B5A0004B400168ull, 0x01B5B0004B60016Cull, 0x01B5C0004B800170ull, 0x01B5D0004BA00174ull, 0x01B5E0004BC00178ull, 0x01B5F0004BE0017Cull,
			0x01B600004C000180ull, 0x01B610004C200184ull, 0x01B620004C400188ull, 0x01B630004C60018Cull, 0x01B640004C800190ull, 0x01B650004CA00194ull, 0x01B660004CC00198ull, 0x01B670004CE0019Cull,
			0x01B680004D0001A0ull, 0x01B690004D2001A4ull, 0x01B6A0004D4001A8ull, 0x01B6B0004D6001ACull, 0x01B6C0004D8001B0ull, 0x01B6D0004DA001B4ull, 0x01B6E0004DC001B8ull, 0x01B6F0004DE001BCull,
			0x01B700004E0001C0ull, 0x01B710004E2001C4ull, 0x01B720004E4001C8ull, 0x01B730004E6001CCull, 0x01B740004E8001D0ull, 0x01B750004EA001D4ull, 0x01B760004EC001D8ull, 0x01B770004EE001DCull,
			0x01B780004F0001E0ull, 0x01B790004F2001E4ull, 0x01B7A0004F4001E8ull, 0x01B7B0004F6001ECull, 0x01B7C0004F8001F0ull, 0x01B7D0004FA001F4ull, 0x01B7E0004FC001F8ull, 0x01B7F0004FE001FCull,

			0x01B8000050000200ull, 0x01B8080050200204ull, 0x01B8100050400208ull, 0x01B818005060020Cull, 0x01B8200050800210ull, 0x01B8280050A00214ull, 0x01B8300050C00218ull, 0x01B8380050E0021Cull,
			0x01B8400051000220ull, 0x01B8480051200224ull, 0x01B8500051400228ull, 0x01B858005160022Cull, 0x01B8600051800230ull, 0x01B8680051A00234ull, 0x01B8700051C00238ull, 0x01B8780051E0023Cull,
			0x01B8800052000240ull, 0x01B8880052200244ull, 0x01B8900052400248ull, 0x01B898005260024Cull, 0x01B8A00052800250ull, 0x01B8A80052A00254ull, 0x01B8B00052C00258ull, 0x01B8B80052E0025Cull,
			0x01B8C00053000260ull, 0x01B8C80053200264ull, 0x01B8D00053400268ull, 0x01B8D8005360026Cull, 0x01B8E00053800270ull, 0x01B8E80053A00274ull, 0x01B8F00053C00278ull, 0x01B8F80053E0027Cull,
			0x01B9000054000280ull, 0x01B9080054200284ull, 0x01B9100054400288ull, 0x01B918005460028Cull, 0x01B9200054800290ull, 0x01B9280054A00294ull, 0x01B9300054C00298ull, 0x01B9380054E0029Cull,
			0x01B94000550002A0ull, 0x01B94800552002A4ull, 0x01B95000554002A8ull, 0x01B95800556002ACull, 0x01B96000558002B0ull, 0x01B9680055A002B4ull, 0x01B9700055C002B8ull, 0x01B9780055E002BCull,
			0x01B98000560002C0ull, 0x01B98800562002C4ull, 0x01B99000564002C8ull, 0x01B99800566002CCull, 0x01B9A000568002D0ull, 0x01B9A80056A002D4ull, 0x01B9B00056C002D8ull, 0x01B9B80056E002DCull,
			0x01B9C000570002E0ull, 0x01B9C800572002E4ull, 0x01B9D000574002E8ull, 0x01B9D800576002ECull, 0x01B9E000578002F0ull, 0x01B9E80057A002F4ull, 0x01B9F00057C002F8ull, 0x01B9F80057E002FCull,

			0x01BA000058000300ull, 0x01BA080058200304ull, 0x01BA100058400308ull, 0x01BA18005860030Cull, 0x01BA200058800310ull, 0x01BA280058A00314ull, 0x01BA300058C00318ull, 0x01BA380058E0031Cull,
			0x01BA400059000320ull, 0x01BA480059200324ull, 0x01BA500059400328ull, 0x01BA58005960032Cull, 0x01BA600059800330ull, 0x01BA680059A00334ull, 0x01BA700059C00338ull, 0x01BA780059E0033Cull,
			0x01BA80005A000340ull, 0x01BA88005A200344ull, 0x01BA90005A400348ull, 0x01BA98005A60034Cull, 0x01BAA0005A800350ull, 0x01BAA8005AA00354ull, 0x01BAB0005AC00358ull, 0x01BAB8005AE0035Cull,
			0x01BAC0005B000360ull, 0x01BAC8005B200364ull, 0x01BAD0005B400368ull, 0x01BAD8005B60036Cull, 0x01BAE0005B800370ull, 0x01BAE8005BA00374ull, 0x01BAF0005BC00378ull, 0x01BAF8005BE0037Cull,
			0x01BB00005C000380ull, 0x01BB08005C200384ull, 0x01BB10005C400388ull, 0x01BB18005C60038Cull, 0x01BB20005C800390ull, 0x01BB28005CA00394ull, 0x01BB30005CC00398ull, 0x01BB38005CE0039Cull,
			0x01BB40005D0003A0ull, 0x01BB48005D2003A4ull, 0x01BB50005D4003A8ull, 0x01BB58005D6003ACull, 0x01BB60005D8003B0ull, 0x01BB68005DA003B4ull, 0x01BB70005DC003B8ull, 0x01BB78005DE003BCull,
			0x01BB80005E0003C0ull, 0x01BB88005E2003C4ull, 0x01BB90005E4003C8ull, 0x01BB98005E6003CCull, 0x01BBA0005E8003D0ull, 0x01BBA8005EA003D4ull, 0x01BBB0005EC003D8ull, 0x01BBB8005EE003DCull,
			0x01BBC0005F0003E0ull, 0x01BBC8005F2003E4ull, 0x01BBD0005F4003E8ull, 0x01BBD8005F6003ECull, 0x01BBE0005F8003F0ull, 0x01BBE8005FA003F4ull, 0x01BBF0005FC003F8ull, 0x01BBF8005FE003FCull,
		};

		// Read and extract base and shift
		uint32_t entry = Half2FloatTableTop[value >> 8];
		uint32_t base  = entry & ~63u;
		uint32_t shift = entry & 63u;

		// Read the precomputed packed fields
		uint64_t packed_fields = Half2FloatTableBottom[value & 0xFFu];

		// Shift precomputed mantissa bits into place based on the shift
		uint32_t mantissa = static_cast<uint32_t>(packed_fields >> shift);

		// A float has 23 mantissa bits and a half has 10. Shift left by 13 into the correct position
		return asfloat(base | (mantissa << 13));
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
