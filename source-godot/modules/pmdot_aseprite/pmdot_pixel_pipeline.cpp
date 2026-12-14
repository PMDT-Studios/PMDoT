/**************************************************************************/
/*  pmdot_pixel_pipeline.cpp                                              */
/**************************************************************************/
/*  PMDoT Engine - Runtime-Dispatched SIMD Pixel Pipeline                 */
/**************************************************************************/

#include "pmdot_pixel_pipeline.h"

#include "core/object/class_db.h"
#include "core/templates/hash_map.h"
#include "core/templates/local_vector.h"
#include "editor/pmdot_pixel_simd.h"

#include <algorithm>
#include <cstring>
#include <limits>

namespace {

#if PMDOT_HAS_X86_SIMD

PMDOT_TARGET_AVX2 size_t convert_indexed_to_rgba_avx2(
		const uint8_t *p_indexed_indices,
		const uint32_t *p_palette_rgba,
		uint32_t *p_out_rgba,
		size_t p_pixel_count) {
	size_t i = 0;
	for (; i + 8 <= p_pixel_count; i += 8) {
		const __m128i idx8 = _mm_loadl_epi64(reinterpret_cast<const __m128i *>(p_indexed_indices + i));
		const __m256i idx32 = _mm256_cvtepu8_epi32(idx8);
		const __m256i colors = _mm256_i32gather_epi32(reinterpret_cast<const int *>(p_palette_rgba), idx32, 4);
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(p_out_rgba + i), colors);
	}
	return i;
}

PMDOT_TARGET_AVX2 size_t convert_bgra_to_rgba_avx2(
		const uint8_t *p_bgra_pixels,
		uint8_t *p_rgba_pixels,
		size_t p_byte_count) {
	const __m256i shuffle_mask = _mm256_setr_epi8(
			2, 1, 0, 3, 6, 5, 4, 7, 10, 9, 8, 11, 14, 13, 12, 15,
			2, 1, 0, 3, 6, 5, 4, 7, 10, 9, 8, 11, 14, 13, 12, 15);
	size_t i = 0;
	for (; i + 32 <= p_byte_count; i += 32) {
		const __m256i bgra = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p_bgra_pixels + i));
		const __m256i rgba = _mm256_shuffle_epi8(bgra, shuffle_mask);
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(p_rgba_pixels + i), rgba);
	}
	return i;
}

PMDOT_TARGET_SSSE3 size_t convert_bgra_to_rgba_ssse3(
		const uint8_t *p_bgra_pixels,
		uint8_t *p_rgba_pixels,
		size_t p_start_byte,
		size_t p_byte_count) {
	const __m128i shuffle_mask = _mm_setr_epi8(
			2, 1, 0, 3,
			6, 5, 4, 7,
			10, 9, 8, 11,
			14, 13, 12, 15);
	size_t i = p_start_byte;
	for (; i + 16 <= p_byte_count; i += 16) {
		const __m128i bgra = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p_bgra_pixels + i));
		const __m128i rgba = _mm_shuffle_epi8(bgra, shuffle_mask);
		_mm_storeu_si128(reinterpret_cast<__m128i *>(p_rgba_pixels + i), rgba);
	}
	return i;
}

PMDOT_TARGET_AVX2 size_t premultiply_alpha_avx2(uint8_t *p_rgba_pixels, size_t p_byte_count) {
	const __m256i alpha_mask = _mm256_set1_epi32(static_cast<int>(0xFF000000u));
	const __m256i k128 = _mm256_set1_epi16(128);
	const __m256i k257 = _mm256_set1_epi16(257);
	const __m256i zero = _mm256_setzero_si256();

	size_t i = 0;
	for (; i + 32 <= p_byte_count; i += 32) {
		const __m256i px = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p_rgba_pixels + i));
		if (_mm256_testc_si256(px, alpha_mask)) {
			continue;
		}
		if (_mm256_testz_si256(px, alpha_mask)) {
			_mm256_storeu_si256(reinterpret_cast<__m256i *>(p_rgba_pixels + i), zero);
			continue;
		}

		const __m256i lo = _mm256_cvtepu8_epi16(_mm256_castsi256_si128(px));
		const __m256i hi = _mm256_cvtepu8_epi16(_mm256_extracti128_si256(px, 1));

		const __m256i a_lo = _mm256_shufflehi_epi16(_mm256_shufflelo_epi16(lo, _MM_SHUFFLE(3, 3, 3, 3)), _MM_SHUFFLE(3, 3, 3, 3));
		const __m256i a_hi = _mm256_shufflehi_epi16(_mm256_shufflelo_epi16(hi, _MM_SHUFFLE(3, 3, 3, 3)), _MM_SHUFFLE(3, 3, 3, 3));

		__m256i prod_lo = _mm256_mulhi_epu16(_mm256_add_epi16(_mm256_mullo_epi16(lo, a_lo), k128), k257);
		__m256i prod_hi = _mm256_mulhi_epu16(_mm256_add_epi16(_mm256_mullo_epi16(hi, a_hi), k128), k257);

		prod_lo = _mm256_blend_epi16(prod_lo, lo, 0x88);
		prod_hi = _mm256_blend_epi16(prod_hi, hi, 0x88);

		const __m256i packed = _mm256_packus_epi16(prod_lo, prod_hi);
		const __m256i out = _mm256_permute4x64_epi64(packed, _MM_SHUFFLE(3, 1, 2, 0));
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(p_rgba_pixels + i), out);
	}
	return i;
}

PMDOT_TARGET_SSE41 size_t premultiply_alpha_sse41(uint8_t *p_rgba_pixels, size_t p_start_byte, size_t p_byte_count) {
	const __m128i alpha_mask = _mm_set1_epi32(static_cast<int>(0xFF000000u));
	const __m128i k128 = _mm_set1_epi16(128);
	const __m128i k257 = _mm_set1_epi16(257);
	const __m128i zero = _mm_setzero_si128();

	size_t i = p_start_byte;
	for (; i + 16 <= p_byte_count; i += 16) {
		const __m128i px = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p_rgba_pixels + i));
		if (_mm_testc_si128(px, alpha_mask)) {
			continue;
		}
		if (_mm_testz_si128(px, alpha_mask)) {
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p_rgba_pixels + i), zero);
			continue;
		}

		const __m128i lo = _mm_cvtepu8_epi16(px);
		const __m128i hi = _mm_cvtepu8_epi16(_mm_srli_si128(px, 8));

		const __m128i a_lo = _mm_shufflehi_epi16(_mm_shufflelo_epi16(lo, _MM_SHUFFLE(3, 3, 3, 3)), _MM_SHUFFLE(3, 3, 3, 3));
		const __m128i a_hi = _mm_shufflehi_epi16(_mm_shufflelo_epi16(hi, _MM_SHUFFLE(3, 3, 3, 3)), _MM_SHUFFLE(3, 3, 3, 3));

		__m128i prod_lo = _mm_mulhi_epu16(_mm_add_epi16(_mm_mullo_epi16(lo, a_lo), k128), k257);
		__m128i prod_hi = _mm_mulhi_epu16(_mm_add_epi16(_mm_mullo_epi16(hi, a_hi), k128), k257);

		prod_lo = _mm_blend_epi16(prod_lo, lo, 0x88);
		prod_hi = _mm_blend_epi16(prod_hi, hi, 0x88);

		const __m128i out = _mm_packus_epi16(prod_lo, prod_hi);
		_mm_storeu_si128(reinterpret_cast<__m128i *>(p_rgba_pixels + i), out);
	}
	return i;
}

#endif // PMDOT_HAS_X86_SIMD

} // namespace

PMDoTPixelPipeline::PMDoTPixelPipeline() {}
PMDoTPixelPipeline::~PMDoTPixelPipeline() {}

void PMDoTPixelPipeline::_bind_methods() {
	ClassDB::bind_static_method("PMDoTPixelPipeline", D_METHOD("process_image_palette_swap", "image", "old_palette", "new_palette"), &PMDoTPixelPipeline::process_image_palette_swap);
}

void PMDoTPixelPipeline::convert_indexed_to_rgba_simd(
		const uint8_t *p_indexed_indices,
		const uint32_t *p_palette_rgba,
		uint32_t *p_out_rgba,
		size_t p_pixel_count) {
	if (!p_indexed_indices || !p_palette_rgba || !p_out_rgba || p_pixel_count == 0) [[unlikely]] {
		return;
	}

	size_t i = 0;
#if PMDOT_HAS_X86_SIMD
	if (PMDoTSIMDCaps::get().has_avx2) [[likely]] {
		i = convert_indexed_to_rgba_avx2(p_indexed_indices, p_palette_rgba, p_out_rgba, p_pixel_count);
	}
#endif
	for (; i < p_pixel_count; ++i) {
		p_out_rgba[i] = p_palette_rgba[p_indexed_indices[i]];
	}
}

void PMDoTPixelPipeline::convert_bgra_to_rgba_simd(
		const uint8_t *p_bgra_pixels,
		uint8_t *p_rgba_pixels,
		size_t p_pixel_count) {
	if (!p_bgra_pixels || !p_rgba_pixels || p_pixel_count == 0 || p_pixel_count > (std::numeric_limits<size_t>::max() / 4)) [[unlikely]] {
		return;
	}

	const size_t byte_count = p_pixel_count * 4;
	size_t i = 0;

#if PMDOT_HAS_X86_SIMD
	const PMDoTSIMDCaps &caps = PMDoTSIMDCaps::get();
	if (caps.has_avx2) [[likely]] {
		i = convert_bgra_to_rgba_avx2(p_bgra_pixels, p_rgba_pixels, byte_count);
	}
	if (caps.has_ssse3 && i + 16 <= byte_count) {
		i = convert_bgra_to_rgba_ssse3(p_bgra_pixels, p_rgba_pixels, i, byte_count);
	}
#endif

	for (; i < byte_count; i += 4) {
		const uint8_t b = p_bgra_pixels[i + 0];
		const uint8_t g = p_bgra_pixels[i + 1];
		const uint8_t r = p_bgra_pixels[i + 2];
		const uint8_t a = p_bgra_pixels[i + 3];
		p_rgba_pixels[i + 0] = r;
		p_rgba_pixels[i + 1] = g;
		p_rgba_pixels[i + 2] = b;
		p_rgba_pixels[i + 3] = a;
	}
}

void PMDoTPixelPipeline::premultiply_alpha_simd(
		uint8_t *p_rgba_pixels,
		size_t p_pixel_count) {
	if (!p_rgba_pixels || p_pixel_count == 0 || p_pixel_count > (std::numeric_limits<size_t>::max() / 4)) [[unlikely]] {
		return;
	}

	const size_t byte_count = p_pixel_count * 4;
	size_t i = 0;

#if PMDOT_HAS_X86_SIMD
	const PMDoTSIMDCaps &caps = PMDoTSIMDCaps::get();
	if (caps.has_avx2) [[likely]] {
		i = premultiply_alpha_avx2(p_rgba_pixels, byte_count);
	}
	if (caps.has_sse41 && i + 16 <= byte_count) {
		i = premultiply_alpha_sse41(p_rgba_pixels, i, byte_count);
	}
#endif

	for (; i < byte_count; i += 4) {
		const uint32_t a = p_rgba_pixels[i + 3];
		if (a == 255) {
			continue;
		}
		if (a == 0) {
			p_rgba_pixels[i + 0] = 0;
			p_rgba_pixels[i + 1] = 0;
			p_rgba_pixels[i + 2] = 0;
			continue;
		}
		p_rgba_pixels[i + 0] = static_cast<uint8_t>(((static_cast<uint32_t>(p_rgba_pixels[i + 0]) * a + 128u) * 257u) >> 16);
		p_rgba_pixels[i + 1] = static_cast<uint8_t>(((static_cast<uint32_t>(p_rgba_pixels[i + 1]) * a + 128u) * 257u) >> 16);
		p_rgba_pixels[i + 2] = static_cast<uint8_t>(((static_cast<uint32_t>(p_rgba_pixels[i + 2]) * a + 128u) * 257u) >> 16);
	}
}

void PMDoTPixelPipeline::blit_pixel_rect_simd(
		const uint32_t *p_src_rgba,
		int p_src_width,
		int p_src_height,
		uint32_t *p_dst_rgba,
		int p_dst_width,
		int p_dst_height,
		int p_dst_x,
		int p_dst_y) {
	if (!p_src_rgba || !p_dst_rgba || p_src_width <= 0 || p_src_height <= 0 || p_dst_width <= 0 || p_dst_height <= 0) [[unlikely]] {
		return;
	}

	const int64_t start_x64 = std::max<int64_t>(0, p_dst_x);
	const int64_t start_y64 = std::max<int64_t>(0, p_dst_y);
	const int64_t end_x64 = std::min<int64_t>(p_dst_width, static_cast<int64_t>(p_dst_x) + p_src_width);
	const int64_t end_y64 = std::min<int64_t>(p_dst_height, static_cast<int64_t>(p_dst_y) + p_src_height);

	if (start_x64 >= end_x64 || start_y64 >= end_y64) [[unlikely]] {
		return;
	}
	const int start_x = static_cast<int>(start_x64);
	const int start_y = static_cast<int>(start_y64);
	const int end_x = static_cast<int>(end_x64);
	const int end_y = static_cast<int>(end_y64);

	const int copy_w = end_x - start_x;
	for (int y = start_y; y < end_y; ++y) {
		const int src_y = y - p_dst_y;
		const size_t src_offset = static_cast<size_t>(src_y) * p_src_width + (start_x - p_dst_x);
		const size_t dst_offset = static_cast<size_t>(y) * p_dst_width + start_x;
		std::memcpy(p_dst_rgba + dst_offset, p_src_rgba + src_offset, static_cast<size_t>(copy_w) * sizeof(uint32_t));
	}
}

void PMDoTPixelPipeline::process_image_palette_swap(
		Ref<Image> p_image,
		const PackedColorArray &p_old_palette,
		const PackedColorArray &p_new_palette) {
	if (p_image.is_null() || p_image->is_empty()) [[unlikely]] {
		return;
	}

	const int palette_size = static_cast<int>(std::min(p_old_palette.size(), p_new_palette.size()));
	if (palette_size <= 0) [[unlikely]] {
		return;
	}

	if (p_image->get_format() != Image::FORMAT_RGBA8) {
		p_image->convert(Image::FORMAT_RGBA8);
	}

	const int width = p_image->get_width();
	const int height = p_image->get_height();
	const size_t pixel_count = static_cast<size_t>(width) * static_cast<size_t>(height);

	uint8_t *ptr = p_image->ptrw();
	if (!ptr) [[unlikely]] {
		return;
	}

	LocalVector<uint32_t> old_packed;
	LocalVector<uint32_t> new_packed;
	old_packed.resize(palette_size);
	new_packed.resize(palette_size);
	for (int p = 0; p < palette_size; ++p) {
		old_packed[p] = PMDoTPixelSIMD::pack_rgba8(p_old_palette[p]);
		new_packed[p] = PMDoTPixelSIMD::pack_rgba8(p_new_palette[p]);
	}

	uint32_t *pixels = reinterpret_cast<uint32_t *>(ptr);
	if (palette_size <= 8) {
		for (size_t i = 0; i < pixel_count; ++i) {
			const uint32_t px = pixels[i];
			for (int p = 0; p < palette_size; ++p) {
				if (px == old_packed[p]) {
					pixels[i] = new_packed[p];
					break;
				}
			}
		}
	} else {
		HashMap<uint32_t, uint32_t> swap_map;
		swap_map.reserve(palette_size);
		for (int p = palette_size - 1; p >= 0; --p) {
			swap_map[old_packed[p]] = new_packed[p];
		}
		for (size_t i = 0; i < pixel_count; ++i) {
			const uint32_t *mapped = swap_map.getptr(pixels[i]);
			if (mapped) {
				pixels[i] = *mapped;
			}
		}
	}
}
