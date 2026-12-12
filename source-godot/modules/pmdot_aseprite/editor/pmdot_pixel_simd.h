/**************************************************************************/
/*  pmdot_pixel_simd.h                                                    */
/**************************************************************************/
/*  PMDoT Engine - SIMD (AVX2 / SSE2) RGBA8 Pixel Operations              */
/**************************************************************************/

#ifndef PMDOT_PIXEL_SIMD_H
#define PMDOT_PIXEL_SIMD_H

#include "core/math/color.h"
#include "core/templates/local_vector.h"

#include <cstddef>
#include <cstdint>

#if defined(__AVX2__) || defined(__SSE2__) || defined(_M_X64) || defined(_M_AMD64)
#include <immintrin.h>
#define PMDOT_HAS_X86_SIMD 1
#else
#define PMDOT_HAS_X86_SIMD 0
#endif

namespace PMDoTPixelSIMD {

// Pack a Godot Color into little-endian Image::FORMAT_RGBA8 (R, G, B, A bytes).
_FORCE_INLINE_ uint32_t pack_rgba8(const Color &p_c) {
	const uint32_t r = static_cast<uint32_t>(CLAMP(Math::round(p_c.r * 255.0f), 0.0f, 255.0f));
	const uint32_t g = static_cast<uint32_t>(CLAMP(Math::round(p_c.g * 255.0f), 0.0f, 255.0f));
	const uint32_t b = static_cast<uint32_t>(CLAMP(Math::round(p_c.b * 255.0f), 0.0f, 255.0f));
	const uint32_t a = static_cast<uint32_t>(CLAMP(Math::round(p_c.a * 255.0f), 0.0f, 255.0f));
	return r | (g << 8) | (b << 16) | (a << 24);
}

// Fill contiguous RGBA8 pixels using AVX2 (8 px/op), SSE2 (4 px/op), and scalar tail.
_FORCE_INLINE_ void fill_rgba8_simd(uint32_t *p_dst, size_t p_count, uint32_t p_rgba) {
	size_t i = 0;
#if defined(__AVX2__)
	const __m256i v8 = _mm256_set1_epi32(static_cast<int>(p_rgba));
	for (; i + 8 <= p_count; i += 8) {
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(p_dst + i), v8);
	}
#endif
#if PMDOT_HAS_X86_SIMD
	const __m128i v4 = _mm_set1_epi32(static_cast<int>(p_rgba));
	for (; i + 4 <= p_count; i += 4) {
		_mm_storeu_si128(reinterpret_cast<__m128i *>(p_dst + i), v4);
	}
#endif
	for (; i < p_count; ++i) {
		p_dst[i] = p_rgba;
	}
}

// Direct-buffer square brush write (zero per-pixel Color/bounds overhead).
inline void draw_brush_rect_rgba8(uint32_t *p_pixels, int p_width, int p_height, int p_cx, int p_cy, int p_size, uint32_t p_rgba) {
	if (!p_pixels || p_width <= 0 || p_height <= 0 || p_size <= 0) {
		return;
	}
	const int half = p_size / 2;
	const int x0 = MAX(0, p_cx - half);
	const int y0 = MAX(0, p_cy - half);
	const int x1 = MIN(p_width, p_cx - half + p_size);
	const int y1 = MIN(p_height, p_cy - half + p_size);
	if (x0 >= x1 || y0 >= y1) {
		return;
	}
	const size_t span = static_cast<size_t>(x1 - x0);
	for (int y = y0; y < y1; ++y) {
		fill_rgba8_simd(p_pixels + static_cast<size_t>(y) * p_width + x0, span, p_rgba);
	}
}

// Iterative SIMD-accelerated scanline flood fill (immune to stack overflow on any canvas size).
inline size_t flood_fill_scanline_rgba8(uint32_t *p_pixels, int p_width, int p_height, int p_start_x, int p_start_y, uint32_t p_target, uint32_t p_replacement) {
	if (!p_pixels || p_width <= 0 || p_height <= 0) {
		return 0;
	}
	if (p_start_x < 0 || p_start_x >= p_width || p_start_y < 0 || p_start_y >= p_height) {
		return 0;
	}
	if (p_target == p_replacement) {
		return 0;
	}
	if (p_pixels[static_cast<size_t>(p_start_y) * p_width + p_start_x] != p_target) {
		return 0;
	}

	struct SpanSeed {
		int x;
		int y;
	};
	LocalVector<SpanSeed> stack;
	stack.reserve(256);
	stack.push_back({ p_start_x, p_start_y });

#if defined(__AVX2__)
	const __m256i v_target8 = _mm256_set1_epi32(static_cast<int>(p_target));
#endif
#if PMDOT_HAS_X86_SIMD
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

		// Expand right using SIMD vector compares (8 px/op AVX2, 4 px/op SSE2).
		int right = seed.x + 1;
#if defined(__AVX2__)
		while (right + 8 <= p_width) {
			const __m256i v = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(row + right));
			const __m256i cmp = _mm256_cmpeq_epi32(v, v_target8);
			if (_mm256_movemask_epi8(cmp) == -1) {
				right += 8;
			} else {
				break;
			}
		}
#endif
#if PMDOT_HAS_X86_SIMD
		while (right + 4 <= p_width) {
			const __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i *>(row + right));
			const __m128i cmp = _mm_cmpeq_epi32(v, v_target4);
			if (_mm_movemask_epi8(cmp) == 0xFFFF) {
				right += 4;
			} else {
				break;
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
