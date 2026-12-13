/**************************************************************************/
/*  pmdot_pixel_simd.h                                                    */
/**************************************************************************/
/*  PMDoT Engine - Runtime-Dispatched SIMD (AVX2 / SSE4.1 / SSE2) Ops     */
/**************************************************************************/

#ifndef PMDOT_PIXEL_SIMD_H
#define PMDOT_PIXEL_SIMD_H

#include "core/math/color.h"
#include "core/templates/local_vector.h"

#include <cstddef>
#include <cstdint>

#if defined(_M_X64) || defined(_M_AMD64) || defined(__x86_64__)
#define PMDOT_HAS_X86_SIMD 1
#include <immintrin.h>
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <cpuid.h>
#include <tmmintrin.h>
#endif
#else
#define PMDOT_HAS_X86_SIMD 0
#endif

#if defined(__GNUC__) || defined(__clang__)
#define PMDOT_TARGET_AVX2 __attribute__((target("avx2")))
#define PMDOT_TARGET_SSE41 __attribute__((target("sse4.1,ssse3")))
#define PMDOT_TARGET_SSSE3 __attribute__((target("ssse3")))
#else
#define PMDOT_TARGET_AVX2
#define PMDOT_TARGET_SSE41
#define PMDOT_TARGET_SSSE3
#endif

namespace PMDoTDetail {

#if PMDOT_HAS_X86_SIMD
inline void cpuid_ex(int p_regs[4], int p_leaf, int p_subleaf = 0) {
#if defined(_MSC_VER)
	__cpuidex(p_regs, p_leaf, p_subleaf);
#else
	unsigned int eax = 0;
	unsigned int ebx = 0;
	unsigned int ecx = 0;
	unsigned int edx = 0;
	__cpuid_count(static_cast<unsigned int>(p_leaf), static_cast<unsigned int>(p_subleaf), eax, ebx, ecx, edx);
	p_regs[0] = static_cast<int>(eax);
	p_regs[1] = static_cast<int>(ebx);
	p_regs[2] = static_cast<int>(ecx);
	p_regs[3] = static_cast<int>(edx);
#endif
}

inline uint64_t read_xcr0() {
#if defined(_MSC_VER)
	return _xgetbv(0);
#else
	uint32_t eax = 0;
	uint32_t edx = 0;
	__asm__ volatile("xgetbv" : "=a"(eax), "=d"(edx) : "c"(0));
	return (static_cast<uint64_t>(edx) << 32) | eax;
#endif
}
#endif

} // namespace PMDoTDetail

// Runtime CPUID feature flags cached on first access.
struct PMDoTSIMDCaps {
	bool has_sse2 = false;
	bool has_ssse3 = false;
	bool has_sse41 = false;
	bool has_avx2 = false;

	static const PMDoTSIMDCaps &get() {
		static const PMDoTSIMDCaps instance = detect();
		return instance;
	}

private:
	static PMDoTSIMDCaps detect() {
		PMDoTSIMDCaps caps;
#if PMDOT_HAS_X86_SIMD
		int regs[4] = { 0, 0, 0, 0 };
		PMDoTDetail::cpuid_ex(regs, 0, 0);
		const int max_leaf = regs[0];

		if (max_leaf >= 1) {
			PMDoTDetail::cpuid_ex(regs, 1, 0);
			const uint32_t ecx = static_cast<uint32_t>(regs[2]);
			const uint32_t edx = static_cast<uint32_t>(regs[3]);

			caps.has_sse2 = (edx & (1u << 26)) != 0;
			caps.has_ssse3 = (ecx & (1u << 9)) != 0;
			caps.has_sse41 = (ecx & (1u << 19)) != 0;

			// OS must support XSAVE and have XMM + YMM state enabled in XCR0 (bits 1 and 2).
			const bool osxsave = (ecx & (1u << 27)) != 0;
			const bool has_avx = (ecx & (1u << 28)) != 0;
			if (osxsave && has_avx && (PMDoTDetail::read_xcr0() & 0x6ULL) == 0x6ULL) {
				if (max_leaf >= 7) {
					PMDoTDetail::cpuid_ex(regs, 7, 0);
					const uint32_t ebx7 = static_cast<uint32_t>(regs[1]);
					caps.has_avx2 = (ebx7 & (1u << 5)) != 0;
				}
			}
		}
#endif
		return caps;
	}
};

namespace PMDoTPixelSIMD {

using ::PMDoTSIMDCaps;

namespace detail {

#if PMDOT_HAS_X86_SIMD
PMDOT_TARGET_AVX2 inline size_t fill_rgba8_avx2(uint32_t *p_dst, size_t p_count, uint32_t p_rgba) {
	size_t i = 0;
	const __m256i v8 = _mm256_set1_epi32(static_cast<int>(p_rgba));
	for (; i + 8 <= p_count; i += 8) {
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(p_dst + i), v8);
	}
	return i;
}

PMDOT_TARGET_AVX2 inline int scan_right_avx2(const uint32_t *p_row, int p_right, int p_width, uint32_t p_target) {
	const __m256i v_target8 = _mm256_set1_epi32(static_cast<int>(p_target));
	while (p_right + 8 <= p_width) {
		const __m256i v = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p_row + p_right));
		const __m256i cmp = _mm256_cmpeq_epi32(v, v_target8);
		if (_mm256_movemask_epi8(cmp) == -1) {
			p_right += 8;
		} else {
			break;
		}
	}
	return p_right;
}
#endif

} // namespace detail

_FORCE_INLINE_ constexpr uint32_t pack_rgba8_channel(float p_v) {
	const float scaled = p_v * 255.0f;
	if (scaled <= 0.0f) {
		return 0u;
	}
	if (scaled >= 255.0f) {
		return 255u;
	}
	return static_cast<uint32_t>(scaled + 0.5f);
}

// Pack a Godot Color into little-endian Image::FORMAT_RGBA8 (R, G, B, A bytes).
_FORCE_INLINE_ constexpr uint32_t pack_rgba8(const Color &p_c) {
	return pack_rgba8_channel(p_c.r) |
			(pack_rgba8_channel(p_c.g) << 8) |
			(pack_rgba8_channel(p_c.b) << 16) |
			(pack_rgba8_channel(p_c.a) << 24);
}

// Fill contiguous RGBA8 pixels using runtime-dispatched AVX2 (8 px/op), SSE2 (4 px/op), and scalar tail.
inline void fill_rgba8_simd(uint32_t *p_dst, size_t p_count, uint32_t p_rgba) {
	if (!p_dst || p_count == 0) [[unlikely]] {
		return;
	}

	size_t i = 0;
#if PMDOT_HAS_X86_SIMD
	const PMDoTSIMDCaps &caps = PMDoTSIMDCaps::get();
	if (caps.has_avx2) [[likely]] {
		i = detail::fill_rgba8_avx2(p_dst, p_count, p_rgba);
	}
	if (caps.has_sse2 && i + 4 <= p_count) {
		const __m128i v4 = _mm_set1_epi32(static_cast<int>(p_rgba));
		for (; i + 4 <= p_count; i += 4) {
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p_dst + i), v4);
		}
	}
#endif
	for (; i < p_count; ++i) {
		p_dst[i] = p_rgba;
	}
}

// Direct-buffer square brush write (zero per-pixel Color/bounds overhead).
inline void draw_brush_rect_rgba8(uint32_t *p_pixels, int p_width, int p_height, int p_cx, int p_cy, int p_size, uint32_t p_rgba) {
	if (!p_pixels || p_width <= 0 || p_height <= 0 || p_size <= 0) [[unlikely]] {
		return;
	}
	const int half = p_size / 2;
	const int x0 = MAX(0, p_cx - half);
	const int y0 = MAX(0, p_cy - half);
	const int x1 = MIN(p_width, p_cx - half + p_size);
	const int y1 = MIN(p_height, p_cy - half + p_size);
	if (x0 >= x1 || y0 >= y1) [[unlikely]] {
		return;
	}
	const size_t span = static_cast<size_t>(x1 - x0);
	for (int y = y0; y < y1; ++y) {
		fill_rgba8_simd(p_pixels + static_cast<size_t>(y) * p_width + x0, span, p_rgba);
	}
}

// Iterative SIMD-accelerated scanline flood fill (immune to stack overflow on any canvas size).
inline size_t flood_fill_scanline_rgba8(uint32_t *p_pixels, int p_width, int p_height, int p_start_x, int p_start_y, uint32_t p_target, uint32_t p_replacement) {
	if (!p_pixels || p_width <= 0 || p_height <= 0) [[unlikely]] {
		return 0;
	}
	if (p_start_x < 0 || p_start_x >= p_width || p_start_y < 0 || p_start_y >= p_height) [[unlikely]] {
		return 0;
	}
	if (p_target == p_replacement) [[unlikely]] {
		return 0;
	}
	if (p_pixels[static_cast<size_t>(p_start_y) * p_width + p_start_x] != p_target) [[unlikely]] {
		return 0;
	}

	struct SpanSeed {
		int x;
		int y;
	};
	LocalVector<SpanSeed> stack;
	stack.reserve(256);
	stack.push_back({ p_start_x, p_start_y });

#if PMDOT_HAS_X86_SIMD
	const PMDoTSIMDCaps &caps = PMDoTSIMDCaps::get();
	const __m128i v_target4 = _mm_set1_epi32(static_cast<int>(p_target));
#endif

	size_t filled = 0;

	while (!stack.is_empty()) {
		const SpanSeed seed = stack[stack.size() - 1];
		stack.remove_at(stack.size() - 1);

		const int y = seed.y;
		uint32_t *row = p_pixels + static_cast<size_t>(y) * p_width;
		if (row[seed.x] != p_target) {
			continue;
		}

		// Expand left.
		int left = seed.x;
		while (left > 0 && row[left - 1] == p_target) {
			--left;
		}

		// Expand right using runtime-dispatched SIMD vector compares (8 px/op AVX2, 4 px/op SSE2).
		int right = seed.x + 1;
#if PMDOT_HAS_X86_SIMD
		if (caps.has_avx2) [[likely]] {
			right = detail::scan_right_avx2(row, right, p_width, p_target);
		}
		if (caps.has_sse2) {
			while (right + 4 <= p_width) {
				const __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i *>(row + right));
				const __m128i cmp = _mm_cmpeq_epi32(v, v_target4);
				if (_mm_movemask_epi8(cmp) == 0xFFFF) {
					right += 4;
				} else {
					break;
				}
			}
		}
#endif
		while (right < p_width && row[right] == p_target) {
			++right;
		}

		// Paint the entire horizontal span with SIMD stores.
		const size_t span_len = static_cast<size_t>(right - left);
		fill_rgba8_simd(row + left, span_len, p_replacement);
		filled += span_len;

		// Scan neighboring rows (y - 1 and y + 1) and push one seed per contiguous target span.
		const int neighbors[2] = { y - 1, y + 1 };
		for (int n = 0; n < 2; ++n) {
			const int ny = neighbors[n];
			if (ny < 0 || ny >= p_height) {
				continue;
			}
			const uint32_t *nrow = p_pixels + static_cast<size_t>(ny) * p_width;
			bool in_span = false;
			for (int x = left; x < right; ++x) {
				if (nrow[x] == p_target) {
					if (!in_span) {
						stack.push_back({ x, ny });
						in_span = true;
					}
				} else {
					in_span = false;
				}
			}
		}
	}

	return filled;
}

} // namespace PMDoTPixelSIMD

#endif // PMDOT_PIXEL_SIMD_H
