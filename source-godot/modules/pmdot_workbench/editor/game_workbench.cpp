#ifdef TOOLS_ENABLED

#include "game_workbench.h"

#include "core/config/project_settings.h"
#include "core/object/callable_method_pointer.h"
#include "editor/editor_node.h"
#include "editor/editor_string_names.h"
#include "editor/gui/editor_run_bar.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/pmdot_theme_tokens.h"
#include "main/performance.h"
#include "scene/gui/aspect_ratio_container.h"
#include "scene/gui/button.h"
#include "scene/gui/grid_container.h"
#include "scene/gui/label.h"
#include "scene/gui/margin_container.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/scroll_container.h"
#include "scene/gui/texture_rect.h"
#include "scene/main/viewport.h"
#include "scene/resources/style_box_flat.h"

namespace {

Ref<StyleBoxFlat> make_card_style(const Color &p_bg, const Color &p_border, int p_border_w = 1, int p_radius = PMDoTThemeTokens::DEFAULT_CORNER_RADIUS) {
	Ref<StyleBoxFlat> sb;
	sb.instantiate();
	sb->set_bg_color(p_bg);
	sb->set_border_width_all(p_border_w);
	sb->set_border_color(p_border);
	sb->set_corner_radius_all(p_radius);
	return sb;
}

void style_semantic_button(Button *p_btn, const Color &p_bg, const Color &p_hover, const Color &p_pressed, const Color &p_border, const Color &p_fg, const Color &p_fg_hover) {
	Ref<StyleBoxFlat> sb_norm = make_card_style(p_bg, p_border, 1, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
	sb_norm->set_content_margin_individual(14 * EDSCALE, 8 * EDSCALE, 14 * EDSCALE, 8 * EDSCALE);

	Ref<StyleBoxFlat> sb_hov = make_card_style(p_hover, p_hover.lightened(0.15f), 1, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
	sb_hov->set_content_margin_individual(14 * EDSCALE, 8 * EDSCALE, 14 * EDSCALE, 8 * EDSCALE);

	Ref<StyleBoxFlat> sb_prs = make_card_style(p_pressed, p_border, 1, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
	sb_prs->set_content_margin_individual(14 * EDSCALE, 8 * EDSCALE, 14 * EDSCALE, 8 * EDSCALE);

	Ref<StyleBoxFlat> sb_dis = make_card_style(PMDoTThemeTokens::bg_surface(), PMDoTThemeTokens::border_hairline(), 1, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
	sb_dis->set_content_margin_individual(14 * EDSCALE, 8 * EDSCALE, 14 * EDSCALE, 8 * EDSCALE);

	p_btn->add_theme_style_override(CoreStringName(normal), sb_norm);
	p_btn->add_theme_style_override("hover", sb_hov);
	p_btn->add_theme_style_override("pressed", sb_prs);
	p_btn->add_theme_style_override("disabled", sb_dis);
	p_btn->add_theme_color_override(SceneStringName(font_color), p_fg);
	p_btn->add_theme_color_override("font_hover_color", p_fg_hover);
	p_btn->add_theme_color_override("font_pressed_color", p_fg_hover);
	p_btn->add_theme_color_override("font_disabled_color", PMDoTThemeTokens::text_muted());
}

} // namespace

// ============================================================================
// PMDoTTelemetryChart
// ============================================================================

void PMDoTTelemetryChart::_bind_methods() {
}

PMDoTTelemetryChart::PMDoTTelemetryChart() {
	set_custom_minimum_size(Size2(0, 120) * EDSCALE);
	set_h_size_flags(SIZE_EXPAND_FILL);
}

void PMDoTTelemetryChart::push_sample(float p_fps, float p_frame_ms) {
	if (fps_samples.size() >= MAX_SAMPLES) {
		fps_samples.remove_at(0);
	}
	if (frame_ms_samples.size() >= MAX_SAMPLES) {
		frame_ms_samples.remove_at(0);
	}
	fps_samples.push_back(MAX(0.0f, p_fps));
	frame_ms_samples.push_back(MAX(0.0f, p_frame_ms));
	queue_redraw();
}

void PMDoTTelemetryChart::clear_samples() {
	fps_samples.clear();
	frame_ms_samples.clear();
	queue_redraw();
}

void PMDoTTelemetryChart::_notification(int p_what) {
	if (p_what != NOTIFICATION_DRAW) {
		return;
	}

	Size2 sz = get_size();
	if (sz.width <= 4.0f || sz.height <= 4.0f) {
		return;
	}

	Rect2 full_rect(Vector2(), sz);
	draw_rect(full_rect, PMDoTThemeTokens::bg_base(), true);
	draw_rect(full_rect, PMDoTThemeTokens::border_hairline(), false, 1.0f);

	const float pad_x = 8.0f * EDSCALE;
	const float pad_y = 10.0f * EDSCALE;
	const float plot_w = MAX(1.0f, sz.width - pad_x * 2.0f);
	const float plot_h = MAX(1.0f, sz.height - pad_y * 2.0f);

	// Subtle horizontal reference grid lines (25%, 50%, 75%).
	Color grid_col = PMDoTThemeTokens::border_hairline();
	for (int i = 1; i <= 3; i++) {
		float y = pad_y + plot_h * (float(i) / 4.0f);
		draw_line(Point2(pad_x, y), Point2(pad_x + plot_w, y), grid_col, 1.0f);
	}

	Ref<Font> font = get_theme_font(SceneStringName(font), SNAME("Label"));
	int font_size = MAX(10, int(11 * EDSCALE));

	if (fps_samples.size() < 2) {
		if (font.is_valid()) {
			draw_string(font, Point2(pad_x + 4.0f, pad_y + plot_h * 0.5f), TTR("Coletando telemetria (2 Hz)..."), HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, PMDoTThemeTokens::text_muted());
		}
		return;
	}

	float max_fps = 60.0f;
	for (int i = 0; i < fps_samples.size(); i++) {
		max_fps = MAX(max_fps, fps_samples[i]);
	}
	float max_ms = 33.3f;
	for (int i = 0; i < frame_ms_samples.size(); i++) {
		max_ms = MAX(max_ms, frame_ms_samples[i]);
	}

	Vector<Point2> fps_pts;
	Vector<Point2> ms_pts;
	int count = fps_samples.size();
	fps_pts.resize(count);
	ms_pts.resize(count);

	for (int i = 0; i < count; i++) {
		float x = pad_x + (count > 1 ? (plot_w * float(i) / float(MAX_SAMPLES - 1)) : 0.0f);
		float norm_fps = CLAMP(fps_samples[i] / max_fps, 0.0f, 1.0f);
		float norm_ms = CLAMP(frame_ms_samples[i] / max_ms, 0.0f, 1.0f);
		fps_pts.write[i] = Point2(x, pad_y + plot_h * (1.0f - norm_fps));
		ms_pts.write[i] = Point2(x, pad_y + plot_h * (1.0f - norm_ms));
	}

	draw_polyline(ms_pts, PMDoTThemeTokens::primary_purple(), 2.0f * EDSCALE, true);
	draw_polyline(fps_pts, PMDoTThemeTokens::accent_green(), 2.0f * EDSCALE, true);

	if (font.is_valid()) {
		draw_string(font, Point2(pad_x + 4.0f, pad_y + font_size), vformat("FPS (verde, max %.0f)", max_fps), HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, PMDoTThemeTokens::accent_green_light());
		draw_string(font, Point2(pad_x + 170.0f * EDSCALE, pad_y + font_size), vformat("Frame ms (roxo, max %.1f ms)", max_ms), HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, PMDoTThemeTokens::primary_purple_light());
	}
}

// ============================================================================
// PMDoTGameWorkbench
// ============================================================================

void PMDoTGameWorkbench::_bind_methods() {
}

Vector<PMDoTGameWorkbench::PixelPreset> PMDoTGameWorkbench::get_default_presets() {
	Vector<PixelPreset> list;
	list.push_back({ "px128", String::utf8("px128 (128\u00d772 \u2022 10x)"), 128, 72, 10 });
	list.push_back({ "px256", String::utf8("px256 (256\u00d7144 \u2022 5x)"), 256, 144, 5 });
	list.push_back({ "px320", String::utf8("px320 (320\u00d7180 \u2022 4x)"), 320, 180, 4 });
	list.push_back({ "px480", String::utf8("px480 (480\u00d7270 \u2022 3x)"), 480, 270, 3 });
	list.push_back({ "px640", String::utf8("px640 (640\u00d7360 \u2022 3x)"), 640, 360, 3 });
	return list;
}

PMDoTGameWorkbench::PresetMetrics PMDoTGameWorkbench::compute_preset_metrics(int p_base_w, int p_base_h, int p_scale) {
	PresetMetrics m;
	m.base_width = MAX(1, p_base_w);
	m.base_height = MAX(1, p_base_h);
	m.integer_scale = MAX(1, p_scale);
	m.window_width = m.base_width * m.integer_scale;
	m.window_height = m.base_height * m.integer_scale;
	m.aspect_ratio = float(m.base_width) / float(m.base_height);
	return m;
}

PMDoTGameWorkbench::PMDoTGameWorkbench() {
	set_v_size_flags(SIZE_EXPAND_FILL);
	set_h_size_flags(SIZE_EXPAND_FILL);
	presets = get_default_presets();
	_build_ui();
}

PMDoTGameWorkbench::~PMDoTGameWorkbench() {
}

void PMDoTGameWorkbench::_build_ui() {
	PanelContainer *bg_root = memnew(PanelContainer);
	bg_root->set_v_size_flags(SIZE_EXPAND_FILL);
	bg_root->set_h_size_flags(SIZE_EXPAND_FILL);
	Ref<StyleBoxFlat> root_sb = make_card_style(PMDoTThemeTokens::bg_base(), PMDoTThemeTokens::transparent(), 0, 0);
	bg_root->add_theme_style_override(SceneStringName(panel), root_sb);
	add_child(bg_root);

	ScrollContainer *scroll = memnew(ScrollContainer);
	scroll->set_v_size_flags(SIZE_EXPAND_FILL);
	scroll->set_h_size_flags(SIZE_EXPAND_FILL);
	scroll->set_horizontal_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);
	bg_root->add_child(scroll);

	MarginContainer *margin = memnew(MarginContainer);
	margin->set_h_size_flags(SIZE_EXPAND_FILL);
	margin->set_v_size_flags(SIZE_EXPAND_FILL);
	margin->add_theme_constant_override("margin_left", Math::round(18 * EDSCALE));
	margin->add_theme_constant_override("margin_right", Math::round(18 * EDSCALE));
	margin->add_theme_constant_override("margin_top", Math::round(14 * EDSCALE));
	margin->add_theme_constant_override("margin_bottom", Math::round(18 * EDSCALE));
	scroll->add_child(margin);

	VBoxContainer *dashboard_vb = memnew(VBoxContainer);
	dashboard_vb->set_h_size_flags(SIZE_EXPAND_FILL);
	dashboard_vb->add_theme_constant_override("separation", Math::round(14 * EDSCALE));
	margin->add_child(dashboard_vb);

	// Header banner
	HBoxContainer *banner_hb = memnew(HBoxContainer);
	banner_hb->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
	dashboard_vb->add_child(banner_hb);

	Label *title_lbl = memnew(Label);
	title_lbl->set_text(String::utf8("Bancada Game \u2014 Runtime, Escala & QA"));
	title_lbl->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_primary());
	title_lbl->add_theme_font_size_override(SceneStringName(font_size), Math::round(18 * EDSCALE));
	title_lbl->set_h_size_flags(SIZE_EXPAND_FILL);
	banner_hb->add_child(title_lbl);

	Label *hint_lbl = memnew(Label);
	hint_lbl->set_text(TTR("Execucao sob demanda: o jogo so inicia ao clicar em Jogar."));
	hint_lbl->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_muted());
	banner_hb->add_child(hint_lbl);

	_build_execution_card(dashboard_vb);
	_build_simulator_card(dashboard_vb);
	_build_telemetry_card(dashboard_vb);
}

void PMDoTGameWorkbench::_build_execution_card(VBoxContainer *p_root) {
	PanelContainer *card = memnew(PanelContainer);
	card->set_h_size_flags(SIZE_EXPAND_FILL);
	Ref<StyleBoxFlat> card_sb = make_card_style(PMDoTThemeTokens::bg_card(), PMDoTThemeTokens::border_hairline());
	card_sb->set_content_margin_individual(14 * EDSCALE, 12 * EDSCALE, 14 * EDSCALE, 12 * EDSCALE);
	card->add_theme_style_override(SceneStringName(panel), card_sb);
	p_root->add_child(card);

	VBoxContainer *vb = memnew(VBoxContainer);
	vb->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
	card->add_child(vb);

	HBoxContainer *hdr = memnew(HBoxContainer);
	hdr->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
	vb->add_child(hdr);

	Label *card_title = memnew(Label);
	card_title->set_text(String::utf8("1. Barra de Execu\u00e7\u00e3o Runtime & QA"));
	card_title->set_h_size_flags(SIZE_EXPAND_FILL);
	card_title->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_primary());
	card_title->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
	hdr->add_child(card_title);

	pill_running_style = make_card_style(PMDoTThemeTokens::accent_green().darkened(0.7f), PMDoTThemeTokens::accent_green(), 1, 12);
	pill_running_style->set_content_margin_individual(10 * EDSCALE, 3 * EDSCALE, 10 * EDSCALE, 3 * EDSCALE);

	pill_paused_style = make_card_style(PMDoTThemeTokens::warning_amber().darkened(0.7f), PMDoTThemeTokens::warning_amber(), 1, 12);
	pill_paused_style->set_content_margin_individual(10 * EDSCALE, 3 * EDSCALE, 10 * EDSCALE, 3 * EDSCALE);

	pill_stopped_style = make_card_style(PMDoTThemeTokens::bg_surface(), PMDoTThemeTokens::border_hairline(), 1, 12);
	pill_stopped_style->set_content_margin_individual(10 * EDSCALE, 3 * EDSCALE, 10 * EDSCALE, 3 * EDSCALE);

	status_pill = memnew(PanelContainer);
	status_pill->add_theme_style_override(SceneStringName(panel), pill_stopped_style);
	hdr->add_child(status_pill);

	status_pill_label = memnew(Label);
	status_pill_label->set_text(String::utf8("\u25cb Parado"));
	status_pill_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_muted());
	status_pill->add_child(status_pill_label);

	HBoxContainer *btn_hb = memnew(HBoxContainer);
	btn_hb->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
	vb->add_child(btn_hb);

	btn_play_project = memnew(Button);
	btn_play_project->set_text(String::utf8("\u25b6 Jogar Projeto [F5]"));
	btn_play_project->set_focus_mode(FOCUS_NONE);
	btn_play_project->set_h_size_flags(SIZE_EXPAND_FILL);
	style_semantic_button(
			btn_play_project,
			PMDoTThemeTokens::accent_green(),
			PMDoTThemeTokens::accent_green_hover(),
			PMDoTThemeTokens::accent_green_pressed(),
			PMDoTThemeTokens::accent_green_hover(),
			PMDoTThemeTokens::text_on_accent_hover(),
			PMDoTThemeTokens::text_on_accent_hover());
	btn_play_project->connect(SceneStringName(pressed), callable_mp(this, &PMDoTGameWorkbench::_on_play_project_pressed));
	btn_hb->add_child(btn_play_project);

	btn_play_current = memnew(Button);
	btn_play_current->set_text(String::utf8("\u25b6 Jogar Cena Atual [F6]"));
	btn_play_current->set_focus_mode(FOCUS_NONE);
	btn_play_current->set_h_size_flags(SIZE_EXPAND_FILL);
	style_semantic_button(
			btn_play_current,
			PMDoTThemeTokens::primary_purple(),
			PMDoTThemeTokens::primary_purple_hover(),
			PMDoTThemeTokens::primary_purple_pressed(),
			PMDoTThemeTokens::primary_purple_hover(),
			PMDoTThemeTokens::text_white(),
			PMDoTThemeTokens::text_white());
	btn_play_current->connect(SceneStringName(pressed), callable_mp(this, &PMDoTGameWorkbench::_on_play_current_pressed));
	btn_hb->add_child(btn_play_current);

	btn_pause = memnew(Button);
	btn_pause->set_text(String::utf8("\u23f8 Pausar [F7]"));
	btn_pause->set_focus_mode(FOCUS_NONE);
	btn_pause->set_h_size_flags(SIZE_EXPAND_FILL);
	style_semantic_button(
			btn_pause,
			PMDoTThemeTokens::warning_amber().darkened(0.65f),
			PMDoTThemeTokens::warning_amber(),
			PMDoTThemeTokens::warning_amber().darkened(0.2f),
			PMDoTThemeTokens::warning_amber(),
			PMDoTThemeTokens::warning_amber().lightened(0.4f),
			PMDoTThemeTokens::bg_base());
	btn_pause->connect(SceneStringName(pressed), callable_mp(this, &PMDoTGameWorkbench::_on_pause_pressed));
	btn_hb->add_child(btn_pause);

	btn_stop = memnew(Button);
	btn_stop->set_text(String::utf8("\u25a0 Parar [F8]"));
	btn_stop->set_focus_mode(FOCUS_NONE);
	btn_stop->set_h_size_flags(SIZE_EXPAND_FILL);
	style_semantic_button(
			btn_stop,
			PMDoTThemeTokens::danger_bg_normal(),
			PMDoTThemeTokens::danger_red(),
			PMDoTThemeTokens::danger_bg_pressed(),
			PMDoTThemeTokens::danger_red(),
			PMDoTThemeTokens::danger_red_hover(),
			PMDoTThemeTokens::text_white());
	btn_stop->connect(SceneStringName(pressed), callable_mp(this, &PMDoTGameWorkbench::_on_stop_pressed));
	btn_hb->add_child(btn_stop);

	running_scene_label = memnew(Label);
	running_scene_label->set_text("Cena em execucao: Nenhuma");
	running_scene_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_secondary());
	vb->add_child(running_scene_label);
}

void PMDoTGameWorkbench::_build_simulator_card(VBoxContainer *p_root) {
	PanelContainer *card = memnew(PanelContainer);
	card->set_h_size_flags(SIZE_EXPAND_FILL);
	Ref<StyleBoxFlat> card_sb = make_card_style(PMDoTThemeTokens::bg_card(), PMDoTThemeTokens::border_hairline());
	card_sb->set_content_margin_individual(14 * EDSCALE, 12 * EDSCALE, 14 * EDSCALE, 12 * EDSCALE);
	card->add_theme_style_override(SceneStringName(panel), card_sb);
	p_root->add_child(card);

	VBoxContainer *vb = memnew(VBoxContainer);
	vb->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
	card->add_child(vb);

	HBoxContainer *hdr = memnew(HBoxContainer);
	hdr->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
	vb->add_child(hdr);

	Label *card_title = memnew(Label);
	card_title->set_text(String::utf8("2. Simulador de Escala & Resolu\u00e7\u00e3o Pixel Art"));
	card_title->set_h_size_flags(SIZE_EXPAND_FILL);
	card_title->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_primary());
	card_title->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
	hdr->add_child(card_title);

	btn_apply_project_settings = memnew(Button);
	btn_apply_project_settings->set_text("Aplicar ao project.godot");
	btn_apply_project_settings->set_focus_mode(FOCUS_NONE);
	style_semantic_button(
			btn_apply_project_settings,
			PMDoTThemeTokens::purple_bg_hover(),
			PMDoTThemeTokens::primary_purple(),
			PMDoTThemeTokens::primary_purple_pressed(),
			PMDoTThemeTokens::primary_purple(),
			PMDoTThemeTokens::primary_purple_light(),
			PMDoTThemeTokens::text_white());
	btn_apply_project_settings->connect(SceneStringName(pressed), callable_mp(this, &PMDoTGameWorkbench::_on_apply_project_settings_pressed));
	hdr->add_child(btn_apply_project_settings);

	// Preset pill buttons
	preset_active_style = make_card_style(PMDoTThemeTokens::bg_selected(), PMDoTThemeTokens::primary_purple(), 1, 14);
	preset_active_style->set_content_margin_individual(12 * EDSCALE, 5 * EDSCALE, 12 * EDSCALE, 5 * EDSCALE);
	preset_inactive_style = make_card_style(PMDoTThemeTokens::bg_surface(), PMDoTThemeTokens::border_hairline(), 1, 14);
	preset_inactive_style->set_content_margin_individual(12 * EDSCALE, 5 * EDSCALE, 12 * EDSCALE, 5 * EDSCALE);

	HBoxContainer *pills_hb = memnew(HBoxContainer);
	pills_hb->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
	vb->add_child(pills_hb);

	preset_buttons.clear();
	for (int i = 0; i < presets.size(); i++) {
		Button *pill = memnew(Button);
		pill->set_text(presets[i].label);
		pill->set_toggle_mode(true);
		pill->set_focus_mode(FOCUS_NONE);
		pill->set_pressed(i == selected_preset_index);
		pill->connect(SceneStringName(pressed), callable_mp(this, &PMDoTGameWorkbench::_on_preset_selected).bind(i));
		pills_hb->add_child(pill);
		preset_buttons.push_back(pill);
	}

	// Aspect-ratio & integer-upscale preview box
	PanelContainer *preview_outer = memnew(PanelContainer);
	preview_outer->set_h_size_flags(SIZE_EXPAND_FILL);
	preview_outer->set_custom_minimum_size(Size2(0, 210) * EDSCALE);
	Ref<StyleBoxFlat> outer_sb = make_card_style(PMDoTThemeTokens::bg_base(), PMDoTThemeTokens::border_hairline());
	outer_sb->set_content_margin_all(8 * EDSCALE);
	preview_outer->add_theme_style_override(SceneStringName(panel), outer_sb);
	vb->add_child(preview_outer);

	preview_aspect_container = memnew(AspectRatioContainer);
	preview_aspect_container->set_h_size_flags(SIZE_EXPAND_FILL);
	preview_aspect_container->set_v_size_flags(SIZE_EXPAND_FILL);
	preview_aspect_container->set_stretch_mode(AspectRatioContainer::STRETCH_FIT);
	preview_outer->add_child(preview_aspect_container);

	PanelContainer *inner_frame = memnew(PanelContainer);
	inner_frame->set_h_size_flags(SIZE_EXPAND_FILL);
	inner_frame->set_v_size_flags(SIZE_EXPAND_FILL);
	Ref<StyleBoxFlat> inner_sb = make_card_style(PMDoTThemeTokens::bg_base(), PMDoTThemeTokens::primary_purple(), 1, 2);
	inner_sb->set_content_margin_all(1);
	inner_frame->add_theme_style_override(SceneStringName(panel), inner_sb);
	preview_aspect_container->add_child(inner_frame);

	preview_texture_rect = memnew(TextureRect);
	preview_texture_rect->set_h_size_flags(SIZE_EXPAND_FILL);
	preview_texture_rect->set_v_size_flags(SIZE_EXPAND_FILL);
	preview_texture_rect->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
	preview_texture_rect->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
	preview_texture_rect->set_texture_filter(CanvasItem::TEXTURE_FILTER_NEAREST);
	inner_frame->add_child(preview_texture_rect);

	preview_empty_label = memnew(Label);
	preview_empty_label->set_text(TTR("Nenhuma cena ativa para pre-visualizar escala."));
	preview_empty_label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	preview_empty_label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
	preview_empty_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_muted());
	inner_frame->add_child(preview_empty_label);

	HBoxContainer *sim_footer = memnew(HBoxContainer);
	sim_footer->add_theme_constant_override("separation", Math::round(12 * EDSCALE));
	vb->add_child(sim_footer);

	simulator_details_label = memnew(Label);
	simulator_details_label->set_h_size_flags(SIZE_EXPAND_FILL);
	simulator_details_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_secondary());
	sim_footer->add_child(simulator_details_label);

	project_settings_status_label = memnew(Label);
	project_settings_status_label->set_text("");
	project_settings_status_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::accent_green_light());
	sim_footer->add_child(project_settings_status_label);

	_on_preset_selected(selected_preset_index);
}

void PMDoTGameWorkbench::_build_telemetry_card(VBoxContainer *p_root) {
	PanelContainer *card = memnew(PanelContainer);
	card->set_h_size_flags(SIZE_EXPAND_FILL);
	Ref<StyleBoxFlat> card_sb = make_card_style(PMDoTThemeTokens::bg_card(), PMDoTThemeTokens::border_hairline());
	card_sb->set_content_margin_individual(14 * EDSCALE, 12 * EDSCALE, 14 * EDSCALE, 12 * EDSCALE);
	card->add_theme_style_override(SceneStringName(panel), card_sb);
	p_root->add_child(card);

	VBoxContainer *vb = memnew(VBoxContainer);
	vb->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
	card->add_child(vb);

	Label *card_title = memnew(Label);
	card_title->set_text("3. Telemetria & Performance em Tempo Real (2 Hz)");
	card_title->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_primary());
	card_title->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
	vb->add_child(card_title);

	telemetry_chart = memnew(PMDoTTelemetryChart);
	vb->add_child(telemetry_chart);

	GridContainer *metrics_grid = memnew(GridContainer);
	metrics_grid->set_columns(4);
	metrics_grid->set_h_size_flags(SIZE_EXPAND_FILL);
	metrics_grid->add_theme_constant_override("h_separation", Math::round(8 * EDSCALE));
	metrics_grid->add_theme_constant_override("v_separation", Math::round(8 * EDSCALE));
	vb->add_child(metrics_grid);

	metric_fps_val = _create_metric_card(metrics_grid, "FPS", PMDoTThemeTokens::accent_green_light());
	metric_frametime_val = _create_metric_card(metrics_grid, "Frame Time (ms)", PMDoTThemeTokens::primary_purple_light());
	metric_ram_val = _create_metric_card(metrics_grid, String::utf8("RAM Est\u00e1tica (MB)"), PMDoTThemeTokens::semantic_info());
	metric_objects_val = _create_metric_card(metrics_grid, "Objetos Ativos", PMDoTThemeTokens::text_primary());
	metric_draw_calls_val = _create_metric_card(metrics_grid, "Draw Calls", PMDoTThemeTokens::text_primary());
	metric_primitives_val = _create_metric_card(metrics_grid, String::utf8("Primitivas / V\u00e9rtices"), PMDoTThemeTokens::text_primary());
	metric_orphans_val = _create_metric_card(metrics_grid, String::utf8("N\u00f3s \u00d3rf\u00e3os"), PMDoTThemeTokens::accent_green_light());
}

Label *PMDoTGameWorkbench::_create_metric_card(Control *p_parent, const String &p_title, const Color &p_accent) {
	PanelContainer *box = memnew(PanelContainer);
	box->set_h_size_flags(SIZE_EXPAND_FILL);
	Ref<StyleBoxFlat> sb = make_card_style(PMDoTThemeTokens::bg_surface(), PMDoTThemeTokens::border_hairline());
	sb->set_content_margin_individual(10 * EDSCALE, 8 * EDSCALE, 10 * EDSCALE, 8 * EDSCALE);
	box->add_theme_style_override(SceneStringName(panel), sb);
	p_parent->add_child(box);

	VBoxContainer *vb = memnew(VBoxContainer);
	vb->add_theme_constant_override("separation", Math::round(2 * EDSCALE));
	box->add_child(vb);

	Label *lbl_title = memnew(Label);
	lbl_title->set_text(p_title);
	lbl_title->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_muted());
	lbl_title->add_theme_font_size_override(SceneStringName(font_size), Math::round(11 * EDSCALE));
	vb->add_child(lbl_title);

	Label *lbl_val = memnew(Label);
	lbl_val->set_text("0");
	lbl_val->add_theme_color_override(SceneStringName(font_color), p_accent);
	lbl_val->add_theme_font_size_override(SceneStringName(font_size), Math::round(16 * EDSCALE));
	vb->add_child(lbl_val);

	return lbl_val;
}

void PMDoTGameWorkbench::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			set_process(is_visible_in_tree());
		} break;

		case NOTIFICATION_VISIBILITY_CHANGED: {
			bool vis = is_visible_in_tree();
			set_process(vis);
			telemetry_accumulator = 0.0;
			if (vis) {
				_refresh_execution_state();
				_refresh_simulator_preview();
				_sample_telemetry();
			}
		} break;

		case NOTIFICATION_PROCESS: {
			if (!is_visible_in_tree()) {
				set_process(false);
				return;
			}
			_refresh_execution_state();
			telemetry_accumulator += get_process_delta_time();
			if (telemetry_accumulator >= 0.5) {
				telemetry_accumulator = 0.0;
				_sample_telemetry();
			}
		} break;

		case NOTIFICATION_EXIT_TREE: {
			set_process(false);
		} break;
	}
}

void PMDoTGameWorkbench::_on_play_project_pressed() {
	if (EditorRunBar::get_singleton()) {
		EditorRunBar::get_singleton()->play_main_scene(false);
		_refresh_execution_state();
	}
}

void PMDoTGameWorkbench::_on_play_current_pressed() {
	if (EditorRunBar::get_singleton()) {
		EditorRunBar::get_singleton()->play_current_scene(false);
		_refresh_execution_state();
	}
}

void PMDoTGameWorkbench::_on_pause_pressed() {
	if (!EditorRunBar::get_singleton() || !EditorRunBar::get_singleton()->is_playing()) {
		return;
	}
	Button *pause_btn = EditorRunBar::get_singleton()->get_pause_button();
	if (pause_btn && !pause_btn->is_disabled()) {
		pause_btn->set_pressed(!pause_btn->is_pressed());
		pause_btn->emit_signal(SceneStringName(pressed));
		_refresh_execution_state();
	}
}

void PMDoTGameWorkbench::_on_stop_pressed() {
	if (EditorRunBar::get_singleton()) {
		EditorRunBar::get_singleton()->stop_playing();
		_refresh_execution_state();
	}
}

void PMDoTGameWorkbench::_on_preset_selected(int p_index) {
	if (p_index < 0 || p_index >= presets.size()) {
		return;
	}
	selected_preset_index = p_index;

	for (int i = 0; i < preset_buttons.size(); i++) {
		Button *b = preset_buttons[i];
		bool active = (i == selected_preset_index);
		b->set_pressed(active);
		b->add_theme_style_override(CoreStringName(normal), active ? preset_active_style : preset_inactive_style);
		b->add_theme_style_override("hover", preset_active_style);
		b->add_theme_style_override("pressed", preset_active_style);
		b->add_theme_color_override(SceneStringName(font_color), active ? PMDoTThemeTokens::primary_purple_light() : PMDoTThemeTokens::text_secondary());
		b->add_theme_color_override("font_pressed_color", PMDoTThemeTokens::primary_purple_light());
	}

	const PixelPreset &p = presets[selected_preset_index];
	PresetMetrics m = compute_preset_metrics(p.base_width, p.base_height, p.integer_scale);

	if (preview_aspect_container) {
		preview_aspect_container->set_ratio(m.aspect_ratio);
	}
	if (simulator_details_label) {
		simulator_details_label->set_text(vformat(
				String::utf8("Base: %d\u00d7%d | Janela: %d\u00d7%d | Escala: %dx Inteira | Aspect: 16:9 | Filtro: Nearest-Neighbor"),
				m.base_width, m.base_height, m.window_width, m.window_height, m.integer_scale));
	}
	_refresh_simulator_preview();
}

void PMDoTGameWorkbench::_on_apply_project_settings_pressed() {
	if (selected_preset_index < 0 || selected_preset_index >= presets.size()) {
		return;
	}
	ProjectSettings *ps = ProjectSettings::get_singleton();
	if (!ps) {
		return;
	}

	const PixelPreset &p = presets[selected_preset_index];
	PresetMetrics m = compute_preset_metrics(p.base_width, p.base_height, p.integer_scale);

	ps->set_setting("display/window/size/viewport_width", m.base_width);
	ps->set_setting("display/window/size/viewport_height", m.base_height);
	ps->set_setting("display/window/size/window_width_override", m.window_width);
	ps->set_setting("display/window/size/window_height_override", m.window_height);
	ps->set_setting("rendering/textures/canvas_textures/default_texture_filter", 0);

	Error err = ps->save();
	if (project_settings_status_label) {
		if (err == OK) {
			project_settings_status_label->set_text(vformat(String::utf8("\u2713 Salvo em project.godot (%d\u00d7%d)"), m.base_width, m.base_height));
			project_settings_status_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::accent_green_light());
		} else {
			project_settings_status_label->set_text("Erro ao salvar project.godot");
			project_settings_status_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::danger_red());
		}
	}
}

void PMDoTGameWorkbench::_refresh_execution_state() {
	EditorRunBar *run_bar = EditorRunBar::get_singleton();
	if (!run_bar) {
		return;
	}

	bool playing = run_bar->is_playing();
	Button *native_pause = run_bar->get_pause_button();
	bool paused = playing && native_pause && native_pause->is_pressed();
	bool pause_disabled = !playing || (native_pause && native_pause->is_disabled());
	String scn = playing ? run_bar->get_playing_scene() : String();
	int state = paused ? 2 : (playing ? 1 : 0);

	// Skip redundant 60 Hz style/text overrides when execution state has not changed.
	if (state == last_exec_state && pause_disabled == last_pause_disabled && scn == last_playing_scene) {
		return;
	}
	last_exec_state = state;
	last_pause_disabled = pause_disabled;
	last_playing_scene = scn;

	if (btn_pause) {
		btn_pause->set_disabled(pause_disabled);
		btn_pause->set_text(paused ? String::utf8("\u25b6 Retomar [F7]") : String::utf8("\u23f8 Pausar [F7]"));
	}
	if (btn_stop) {
		btn_stop->set_disabled(!playing);
	}

	if (status_pill && status_pill_label) {
		if (paused) {
			status_pill->add_theme_style_override(SceneStringName(panel), pill_paused_style);
			status_pill_label->set_text(String::utf8("\u23f8 Pausado"));
			status_pill_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::warning_amber());
		} else if (playing) {
			status_pill->add_theme_style_override(SceneStringName(panel), pill_running_style);
			status_pill_label->set_text(String::utf8("\u25cf Em Execu\u00e7\u00e3o"));
			status_pill_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::accent_green_light());
		} else {
			status_pill->add_theme_style_override(SceneStringName(panel), pill_stopped_style);
			status_pill_label->set_text(String::utf8("\u25cb Parado"));
			status_pill_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_muted());
		}
	}

	if (running_scene_label) {
		if (playing) {
			String scn = run_bar->get_playing_scene();
			running_scene_label->set_text("Cena em execucao: " + (scn.is_empty() ? String("Projeto Principal") : scn.get_file()));
		} else {
			running_scene_label->set_text("Cena em execucao: Nenhuma (pronto para QA)");
		}
	}
}

void PMDoTGameWorkbench::_refresh_simulator_preview() {
	if (!preview_texture_rect || !EditorNode::get_singleton()) {
		return;
	}
	SubViewport *sr = EditorNode::get_singleton()->get_scene_root();
	Node *edited = (EditorNode::get_editor_data().get_edited_scene() >= 0) ? EditorNode::get_singleton()->get_edited_scene() : nullptr;
	if (sr && edited) {
		preview_texture_rect->set_texture(sr->get_texture());
		preview_texture_rect->show();
		if (preview_empty_label) {
			preview_empty_label->hide();
		}
	} else {
		preview_texture_rect->set_texture(Ref<Texture2D>());
		preview_texture_rect->hide();
		if (preview_empty_label) {
			preview_empty_label->show();
		}
	}
}

void PMDoTGameWorkbench::_sample_telemetry() {
	Performance *perf = Performance::get_singleton();
	if (!perf) {
		return;
	}

	double fps = perf->get_monitor(Performance::TIME_FPS);
	double frame_ms = perf->get_monitor(Performance::TIME_PROCESS) * 1000.0;
	double ram_mb = perf->get_monitor(Performance::MEMORY_STATIC) / (1024.0 * 1024.0);
	double objects = perf->get_monitor(Performance::OBJECT_COUNT);
	double draw_calls = perf->get_monitor(Performance::RENDER_TOTAL_DRAW_CALLS_IN_FRAME);
	double primitives = perf->get_monitor(Performance::RENDER_TOTAL_PRIMITIVES_IN_FRAME);
	double orphans = perf->get_monitor(Performance::OBJECT_ORPHAN_NODE_COUNT);

	if (telemetry_chart) {
		telemetry_chart->push_sample(float(fps), float(frame_ms));
	}

	if (metric_fps_val) {
		metric_fps_val->set_text(vformat("%.0f", fps));
	}
	if (metric_frametime_val) {
		metric_frametime_val->set_text(vformat("%.2f ms", frame_ms));
	}
	if (metric_ram_val) {
		metric_ram_val->set_text(vformat("%.1f MB", ram_mb));
	}
	if (metric_objects_val) {
		metric_objects_val->set_text(vformat("%.0f", objects));
	}
	if (metric_draw_calls_val) {
		metric_draw_calls_val->set_text(vformat("%.0f", draw_calls));
	}
	if (metric_primitives_val) {
		metric_primitives_val->set_text(vformat("%.0f", primitives));
	}
	if (metric_orphans_val) {
		metric_orphans_val->set_text(vformat("%.0f", orphans));
		metric_orphans_val->add_theme_color_override(
				SceneStringName(font_color),
				orphans > 0.0 ? PMDoTThemeTokens::warning_amber() : PMDoTThemeTokens::accent_green_light());
	}
}

// ============================================================================
// PMDoTGameWorkbenchPlugin
// ============================================================================

void PMDoTGameWorkbenchPlugin::_bind_methods() {
}

PMDoTGameWorkbenchPlugin::PMDoTGameWorkbenchPlugin() {
	if (EditorNode::get_singleton() && EditorNode::get_singleton()->get_main_screen_control()) {
		game_workbench = memnew(PMDoTGameWorkbench);
		game_workbench->set_v_size_flags(Control::SIZE_EXPAND_FILL);
		game_workbench->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		EditorNode::get_singleton()->get_main_screen_control()->add_child(game_workbench);
		game_workbench->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
		game_workbench->hide();
	}
}

PMDoTGameWorkbenchPlugin::~PMDoTGameWorkbenchPlugin() {
}

const Ref<Texture2D> PMDoTGameWorkbenchPlugin::get_icon() const {
	if (EditorNode::get_singleton() && EditorNode::get_singleton()->get_editor_theme().is_valid()) {
		Ref<Theme> theme = EditorNode::get_singleton()->get_editor_theme();
		if (theme->has_icon(SNAME("Game"), EditorStringName(EditorIcons))) {
			return theme->get_icon(SNAME("Game"), EditorStringName(EditorIcons));
		}
		if (theme->has_icon(SNAME("Joypad"), EditorStringName(EditorIcons))) {
			return theme->get_icon(SNAME("Joypad"), EditorStringName(EditorIcons));
		}
		if (theme->has_icon(SNAME("Play"), EditorStringName(EditorIcons))) {
			return theme->get_icon(SNAME("Play"), EditorStringName(EditorIcons));
		}
	}
	return Ref<Texture2D>();
}

void PMDoTGameWorkbenchPlugin::make_visible(bool p_visible) {
	// Never auto-run the game when selecting this tab.
	if (game_workbench) {
		game_workbench->set_visible(p_visible);
	}
}

#endif // TOOLS_ENABLED
