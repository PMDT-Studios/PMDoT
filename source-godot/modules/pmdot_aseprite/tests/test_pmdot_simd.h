/**************************************************************************/
/*  test_pmdot_simd.h                                                     */
/**************************************************************************/
/*  PMDoT Engine - Unit Tests for Runtime CPUID & SIMD Pixel Pipeline     */
/**************************************************************************/

#ifndef TEST_PMDOT_SIMD_H
#define TEST_PMDOT_SIMD_H

#include "tests/test_macros.h"

#include "../editor/pmdot_pixel_simd.h"
#include "../pmdot_pixel_pipeline.h"

#include "core/io/image.h"
#include "core/templates/local_vector.h"

#include <cstdint>

namespace TestPMDoTSIMD {

inline Color make_rgba8(uint8_t p_r, uint8_t p_g, uint8_t p_b, uint8_t p_a) {
	return Color(
			static_cast<float>(p_r) / 255.0f,
			static_cast<float>(p_g) / 255.0f,
			static_cast<float>(p_b) / 255.0f,
			static_cast<float>(p_a) / 255.0f);
}

TEST_CASE("[PMDoT][SIMD] Runtime CPUID detection and RGBA8 pixel pipeline kernels") {
	SUBCASE("Runtime CPUID capability struct is cached and consistent") {
		const PMDoTSIMDCaps &caps_a = PMDoTSIMDCaps::get();
		const PMDoTSIMDCaps &caps_b = PMDoTSIMDCaps::get();
		CHECK(&caps_a == &caps_b);
#if PMDOT_HAS_X86_SIMD
		CHECK(caps_a.has_sse2);
		if (caps_a.has_avx2) {
			CHECK(caps_a.has_sse41);
			CHECK(caps_a.has_ssse3);
		}
		if (caps_a.has_sse41) {
			CHECK(caps_a.has_ssse3);
		}
#else
		CHECK_FALSE(caps_a.has_sse2);
		CHECK_FALSE(caps_a.has_ssse3);
		CHECK_FALSE(caps_a.has_sse41);
		CHECK_FALSE(caps_a.has_avx2);
#endif
	}

	SUBCASE("fill_rgba8_simd and flood_fill_scanline_rgba8") {
		constexpr size_t kFillCount = 37;
		constexpr uint32_t kSentinel = 0xDEADBEEFu;
		const uint32_t kFillColor = PMDoTPixelSIMD::pack_rgba8(Color(1.0f, 0.5f, 0.25f, 1.0f));

		LocalVector<uint32_t> buf;
		buf.resize(kFillCount + 1);
		for (size_t i = 0; i < buf.size(); ++i) {
			buf[i] = kSentinel;
		}

		PMDoTPixelSIMD::fill_rgba8_simd(buf.ptr(), kFillCount, kFillColor);
		for (size_t i = 0; i < kFillCount; ++i) {
			CHECK(buf[i] == kFillColor);
		}
		CHECK(buf[kFillCount] == kSentinel);

		// 12x12 canvas with a 1-pixel border of kBorder enclosing a 10x10 region of kTarget,
		// plus a 2-pixel obstacle inside to exercise span splitting across rows.
		constexpr int kW = 12;
		constexpr int kH = 12;
		constexpr uint32_t kTarget = 0xFF112233u;
		constexpr uint32_t kBorder = 0xFF000000u;
		constexpr uint32_t kRepl = 0xFF44AA55u;

		LocalVector<uint32_t> canvas;
		canvas.resize(kW * kH);
		PMDoTPixelSIMD::fill_rgba8_simd(canvas.ptr(), canvas.size(), kTarget);

		for (int x = 0; x < kW; ++x) {
			canvas[0 * kW + x] = kBorder;
			canvas[(kH - 1) * kW + x] = kBorder;
		}
		for (int y = 0; y < kH; ++y) {
			canvas[y * kW + 0] = kBorder;
			canvas[y * kW + (kW - 1)] = kBorder;
		}
		canvas[5 * kW + 5] = kBorder;
		canvas[5 * kW + 6] = kBorder;

		const size_t filled = PMDoTPixelSIMD::flood_fill_scanline_rgba8(canvas.ptr(), kW, kH, 2, 2, kTarget, kRepl);
		// 10x10 interior (100 px) minus 2 obstacle pixels = 98 pixels filled.
		CHECK(filled == 98);
		CHECK(canvas[0 * kW + 0] == kBorder);
		CHECK(canvas[5 * kW + 5] == kBorder);
		CHECK(canvas[5 * kW + 6] == kBorder);
		CHECK(canvas[2 * kW + 2] == kRepl);
		CHECK(canvas[10 * kW + 10] == kRepl);
	}

	SUBCASE("convert_indexed_to_rgba_simd across 37 pixels (AVX2 chunks + tail)") {
		constexpr size_t kPixelCount = 37;
		uint32_t palette[256];
		for (uint32_t i = 0; i < 256; ++i) {
			palette[i] = i | ((255u - i) << 8) | (((i * 3u) & 0xFFu) << 16) | (0xFFu << 24);
		}

		uint8_t indices[kPixelCount];
		for (size_t i = 0; i < kPixelCount; ++i) {
			indices[i] = static_cast<uint8_t>((i * 19u + 7u) & 0xFFu);
		}

		uint32_t out_rgba[kPixelCount + 1];
		out_rgba[kPixelCount] = 0xCAFEBABEu;
		PMDoTPixelPipeline::convert_indexed_to_rgba_simd(indices, palette, out_rgba, kPixelCount);

		for (size_t i = 0; i < kPixelCount; ++i) {
			CHECK(out_rgba[i] == palette[indices[i]]);
		}
		CHECK(out_rgba[kPixelCount] == 0xCAFEBABEu);
	}

	SUBCASE("convert_bgra_to_rgba_simd across 37 pixels (AVX2 + SSSE3 + tail)") {
		constexpr size_t kPixelCount = 37;
		uint8_t bgra[kPixelCount * 4];
		uint8_t rgba[kPixelCount * 4 + 4];
		rgba[kPixelCount * 4 + 0] = 0xAA;
		rgba[kPixelCount * 4 + 1] = 0xBB;
		rgba[kPixelCount * 4 + 2] = 0xCC;
		rgba[kPixelCount * 4 + 3] = 0xDD;

		for (size_t i = 0; i < kPixelCount; ++i) {
			bgra[i * 4 + 0] = static_cast<uint8_t>((i * 7 + 1) & 0xFF); // B
			bgra[i * 4 + 1] = static_cast<uint8_t>((i * 13 + 2) & 0xFF); // G
			bgra[i * 4 + 2] = static_cast<uint8_t>((i * 19 + 3) & 0xFF); // R
			bgra[i * 4 + 3] = static_cast<uint8_t>((i * 23 + 4) & 0xFF); // A
		}

		PMDoTPixelPipeline::convert_bgra_to_rgba_simd(bgra, rgba, kPixelCount);

		for (size_t i = 0; i < kPixelCount; ++i) {
			CHECK(rgba[i * 4 + 0] == bgra[i * 4 + 2]);
			CHECK(rgba[i * 4 + 1] == bgra[i * 4 + 1]);
			CHECK(rgba[i * 4 + 2] == bgra[i * 4 + 0]);
			CHECK(rgba[i * 4 + 3] == bgra[i * 4 + 3]);
		}
		CHECK(rgba[kPixelCount * 4 + 0] == 0xAA);
		CHECK(rgba[kPixelCount * 4 + 3] == 0xDD);
	}

	SUBCASE("premultiply_alpha_simd exact rounding across AVX2, SSE4.1, and scalar tail") {
		constexpr size_t kPixelCount = 15; // 8 (AVX2) + 4 (SSE4.1) + 3 (scalar tail)
		uint8_t pixels[kPixelCount * 4];

		const uint8_t input_samples[kPixelCount][4] = {
			{ 200, 100, 50, 0 }, // alpha = 0
			{ 200, 100, 50, 255 }, // alpha = 255
			{ 255, 200, 128, 128 }, // alpha = 128 -> (128, 100, 64, 128)
			{ 254, 127, 1, 128 }, // alpha = 128 -> (127, 64, 1, 128)
			{ 64, 192, 255, 64 },
			{ 255, 255, 255, 1 },
			{ 10, 20, 30, 0 },
			{ 123, 45, 67, 255 },
			{ 255, 128, 64, 128 }, // SSE4.1 chunk start
			{ 180, 90, 45, 200 },
			{ 255, 255, 255, 0 },
			{ 12, 34, 56, 255 },
			{ 255, 200, 128, 128 }, // Scalar tail start
			{ 99, 88, 77, 0 },
			{ 111, 222, 123, 255 },
		};

		for (size_t i = 0; i < kPixelCount; ++i) {
			pixels[i * 4 + 0] = input_samples[i][0];
			pixels[i * 4 + 1] = input_samples[i][1];
			pixels[i * 4 + 2] = input_samples[i][2];
			pixels[i * 4 + 3] = input_samples[i][3];
		}

		PMDoTPixelPipeline::premultiply_alpha_simd(pixels, kPixelCount);

		// Explicit edge-case assertions.
		CHECK(pixels[0] == 0);
		CHECK(pixels[1] == 0);
		CHECK(pixels[2] == 0);
		CHECK(pixels[3] == 0);

		CHECK(pixels[4] == 200);
		CHECK(pixels[5] == 100);
		CHECK(pixels[6] == 50);
		CHECK(pixels[7] == 255);

		CHECK(pixels[8] == 128);
		CHECK(pixels[9] == 100);
		CHECK(pixels[10] == 64);
		CHECK(pixels[11] == 128);

		// Verify all 15 pixels against exact integer /255 identity.
		for (size_t i = 0; i < kPixelCount; ++i) {
			const uint32_t a = input_samples[i][3];
			for (size_t c = 0; c < 3; ++c) {
				const uint8_t expected = (a == 0)
						? 0
						: static_cast<uint8_t>(((static_cast<uint32_t>(input_samples[i][c]) * a + 128u) * 257u) >> 16);
				CHECK(pixels[i * 4 + c] == expected);
			}
			CHECK(pixels[i * 4 + 3] == a);
		}

		// Also verify fast-path all-255 and all-0 16-pixel blocks.
		uint8_t opaque_block[16 * 4];
		uint8_t zero_block[16 * 4];
		for (size_t i = 0; i < 16; ++i) {
			opaque_block[i * 4 + 0] = 42;
			opaque_block[i * 4 + 1] = 84;
			opaque_block[i * 4 + 2] = 168;
			opaque_block[i * 4 + 3] = 255;

			zero_block[i * 4 + 0] = 200;
			zero_block[i * 4 + 1] = 150;
			zero_block[i * 4 + 2] = 100;
			zero_block[i * 4 + 3] = 0;
		}
		PMDoTPixelPipeline::premultiply_alpha_simd(opaque_block, 16);
		PMDoTPixelPipeline::premultiply_alpha_simd(zero_block, 16);
		for (size_t i = 0; i < 16; ++i) {
			CHECK(opaque_block[i * 4 + 0] == 42);
			CHECK(opaque_block[i * 4 + 1] == 84);
			CHECK(opaque_block[i * 4 + 2] == 168);
			CHECK(opaque_block[i * 4 + 3] == 255);

			CHECK(zero_block[i * 4 + 0] == 0);
			CHECK(zero_block[i * 4 + 1] == 0);
			CHECK(zero_block[i * 4 + 2] == 0);
			CHECK(zero_block[i * 4 + 3] == 0);
		}
	}

	SUBCASE("process_image_palette_swap preserves exact RGBA8 byte order") {
		Ref<Image> img = Image::create_empty(4, 2, false, Image::FORMAT_RGBA8);
		REQUIRE(img.is_valid());

		const Color old_a = make_rgba8(255, 64, 32, 255);
		const Color old_b = make_rgba8(16, 128, 240, 128);
		const Color keep_c = make_rgba8(90, 95, 100, 255);

		const Color new_a = make_rgba8(12, 220, 88, 255);
		const Color new_b = make_rgba8(200, 40, 180, 192);

		img->set_pixel(0, 0, old_a);
		img->set_pixel(1, 0, old_b);
		img->set_pixel(2, 0, keep_c);
		img->set_pixel(3, 0, old_a);
		img->set_pixel(0, 1, old_b);
		img->set_pixel(1, 1, keep_c);
		img->set_pixel(2, 1, old_a);
		img->set_pixel(3, 1, old_b);

		PackedColorArray old_pal;
		old_pal.push_back(old_a);
		old_pal.push_back(old_b);

		PackedColorArray new_pal;
		new_pal.push_back(new_a);
		new_pal.push_back(new_b);

		PMDoTPixelPipeline::process_image_palette_swap(img, old_pal, new_pal);

		const auto check_pixel = [&](int p_x, int p_y, uint8_t p_r, uint8_t p_g, uint8_t p_b, uint8_t p_a) {
			const Color px = img->get_pixel(p_x, p_y);
			CHECK(px.get_r8() == p_r);
			CHECK(px.get_g8() == p_g);
			CHECK(px.get_b8() == p_b);
			CHECK(px.get_a8() == p_a);
		};

		check_pixel(0, 0, 12, 220, 88, 255);
		check_pixel(1, 0, 200, 40, 180, 192);
		check_pixel(2, 0, 90, 95, 100, 255);
		check_pixel(3, 0, 12, 220, 88, 255);
		check_pixel(0, 1, 200, 40, 180, 192);
		check_pixel(1, 1, 90, 95, 100, 255);
		check_pixel(2, 1, 12, 220, 88, 255);
		check_pixel(3, 1, 200, 40, 180, 192);
	}
}

} // namespace TestPMDoTSIMD

#endif // TEST_PMDOT_SIMD_H
