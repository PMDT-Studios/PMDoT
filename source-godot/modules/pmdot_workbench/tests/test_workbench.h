#ifndef TEST_WORKBENCH_H
#define TEST_WORKBENCH_H

#include "tests/test_macros.h"

#ifdef TOOLS_ENABLED
#include "core/string/string_name.h"
#include "../editor/game_workbench.h"
#include "../editor/workbench_manager_plugin.h"
#include "core/object/pm_register.h"

namespace TestPMDoTWorkbench {

TEST_CASE("[PMDoT][Workbench] Adaptive 2D/3D scene classification and preset scaling") {
	SUBCASE("Pixel Art integer scaling presets") {
		Vector<PMDoTGameWorkbench::PixelPreset> presets = PMDoTGameWorkbench::get_default_presets();
		CHECK(presets.size() == 5);
		CHECK(presets[0].id == "px128");
		CHECK(presets[1].id == "px256");
		CHECK(presets[2].id == "px320");
		CHECK(presets[3].id == "px480");
		CHECK(presets[4].id == "px640");

		PMDoTGameWorkbench::PresetMetrics m128 = PMDoTGameWorkbench::compute_preset_metrics(128, 72, 10);
		CHECK(m128.window_width == 1280);
		CHECK(m128.window_height == 720);
		CHECK(m128.aspect_ratio == doctest::Approx(16.0f / 9.0f));

		PMDoTGameWorkbench::PresetMetrics m320 = PMDoTGameWorkbench::compute_preset_metrics(320, 180, 4);
		CHECK(m320.window_width == 1280);
		CHECK(m320.window_height == 720);
		CHECK(m320.integer_scale == 4);

		PMDoTGameWorkbench::PresetMetrics m480 = PMDoTGameWorkbench::compute_preset_metrics(480, 270, 3);
		CHECK(m480.window_width == 1440);
		CHECK(m480.window_height == 810);

		PMDoTGameWorkbench::PresetMetrics m640 = PMDoTGameWorkbench::compute_preset_metrics(640, 360, 3);
		CHECK(m640.window_width == 1920);
		CHECK(m640.window_height == 1080);
	}

	SUBCASE("Scene root type and .tscn header classification") {
		CHECK(PMDoTWorkbenchPlugin::classify_node_class(SNAME("Node2D")) == PMDoTWorkbenchPlugin::DIM_2D);
		CHECK(PMDoTWorkbenchPlugin::classify_node_class(SNAME("Control")) == PMDoTWorkbenchPlugin::DIM_2D);
		CHECK(PMDoTWorkbenchPlugin::classify_node_class(SNAME("CharacterBody2D")) == PMDoTWorkbenchPlugin::DIM_2D);
		CHECK(PMDoTWorkbenchPlugin::classify_node_class(SNAME("Node3D")) == PMDoTWorkbenchPlugin::DIM_3D);
		CHECK(PMDoTWorkbenchPlugin::classify_node_class(SNAME("Camera3D")) == PMDoTWorkbenchPlugin::DIM_3D);
		CHECK(PMDoTWorkbenchPlugin::classify_node_class(SNAME("Node")) == PMDoTWorkbenchPlugin::DIM_NONE);

		String tscn_2d = "[gd_scene format=3]\n[node name=\"Main\" type=\"Node2D\"]\n[node name=\"Player\" type=\"Sprite2D\" parent=\".\"]\n";
		CHECK(PMDoTWorkbenchPlugin::classify_tscn_header(tscn_2d) == PMDoTWorkbenchPlugin::DIM_2D);

		String tscn_3d = "[gd_scene format=3]\n[node name=\"World\" type=\"Node3D\"]\n[node name=\"Cam\" type=\"Camera3D\" parent=\".\"]\n";
		CHECK(PMDoTWorkbenchPlugin::classify_tscn_header(tscn_3d) == PMDoTWorkbenchPlugin::DIM_3D);

		String tscn_hybrid = "[gd_scene format=3]\n[node name=\"Root\" type=\"Node3D\"]\n[node name=\"HUD\" type=\"Control\" parent=\".\"]\n";
		CHECK(PMDoTWorkbenchPlugin::classify_tscn_header(tscn_hybrid) == (PMDoTWorkbenchPlugin::DIM_2D | PMDoTWorkbenchPlugin::DIM_3D));
	}

	SUBCASE("Adaptive 2D/3D workbench visibility resolution") {
		// Pure 2D project hides 3D button and offers [+3D] reveal toggle.
		auto d_2d = PMDoTWorkbenchPlugin::resolve_adaptive_visibility(true, false, false, false);
		CHECK(d_2d.show_2d == true);
		CHECK(d_2d.show_3d == false);
		CHECK(d_2d.show_reveal_3d == true);
		CHECK(d_2d.show_reveal_2d == false);

		// User clicks [+3D] -> reveals 3D button while keeping toggle available.
		auto d_2d_forced = PMDoTWorkbenchPlugin::resolve_adaptive_visibility(true, false, false, true);
		CHECK(d_2d_forced.show_2d == true);
		CHECK(d_2d_forced.show_3d == true);
		CHECK(d_2d_forced.show_reveal_3d == true);

		// Pure 3D project hides 2D button and offers [+2D] reveal toggle.
		auto d_3d = PMDoTWorkbenchPlugin::resolve_adaptive_visibility(false, true, false, false);
		CHECK(d_3d.show_2d == false);
		CHECK(d_3d.show_3d == true);
		CHECK(d_3d.show_reveal_2d == true);
		CHECK(d_3d.show_reveal_3d == false);

		// Hybrid or empty project shows both 2D and 3D with no reveal toggles.
		auto d_both = PMDoTWorkbenchPlugin::resolve_adaptive_visibility(true, true, false, false);
		CHECK(d_both.show_2d == true);
		CHECK(d_both.show_3d == true);
		CHECK(d_both.show_reveal_2d == false);
		CHECK(d_both.show_reveal_3d == false);

		auto d_empty = PMDoTWorkbenchPlugin::resolve_adaptive_visibility(false, false, false, false);
		CHECK(d_empty.show_2d == true);
		CHECK(d_empty.show_3d == true);
		CHECK(d_empty.show_reveal_2d == false);
		CHECK(d_empty.show_reveal_3d == false);
	}
}

TEST_CASE("[PMDoT][Registry] PMREGISTER compile-time hashing and internal isolation") {
	constexpr uint32_t h_ct = ::pmdot::fnv1a_32("PMDoTWorkbenchPlugin");
	const uint32_t h_rt = ::pmdot::fnv1a_32_rt("PMDoTWorkbenchPlugin");
	CHECK(h_ct == h_rt);
	CHECK(h_ct != 0u);

	constexpr auto desc = ::pmdot::make_descriptor<PMDoTWorkbenchPlugin>("PMDoTWorkbenchPlugin", true, false);
	CHECK(desc.name_hash == h_ct);
	CHECK(desc.is_internal == true);
	CHECK(desc.is_abstract == false);

	CHECK(ClassDB::class_exists("PMDoTWorkbenchPlugin"));
	CHECK(ClassDB::is_class_exposed("PMDoTWorkbenchPlugin") == false);
	CHECK(ClassDB::class_exists("PMDoTGameWorkbenchPlugin"));
	CHECK(ClassDB::is_class_exposed("PMDoTGameWorkbenchPlugin") == false);
}

} // namespace TestPMDoTWorkbench

#endif // TOOLS_ENABLED

#endif // TEST_WORKBENCH_H
