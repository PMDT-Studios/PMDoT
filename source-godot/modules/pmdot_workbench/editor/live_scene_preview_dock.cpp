#ifdef TOOLS_ENABLED

#include "live_scene_preview_dock.h"

#include "core/config/project_settings.h"
#include "core/object/callable_method_pointer.h"
#include "core/object/script_language.h"
#include "core/os/time.h"
#include "editor/editor_file_system.h"
#include "editor/editor_node.h"
#include "editor/gui/editor_run_bar.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/pmdot_theme_tokens.h"
#include "scene/gui/button.h"
#include "scene/gui/label.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/texture_rect.h"
#include "scene/main/viewport.h"
#include "scene/resources/style_box_flat.h"
#include "servers/rendering_server.h"

namespace {

Ref<StyleBoxFlat> make_solid_box(const Color &p_bg, const Color &p_border, int p_border_w = 1, int p_radius = PMDoTThemeTokens::DEFAULT_CORNER_RADIUS) {
	Ref<StyleBoxFlat> sb;
	sb.instantiate();
	sb->set_bg_color(p_bg);
	sb->set_border_width_all(p_border_w);
	sb->set_border_color(p_border);
	sb->set_corner_radius_all(p_radius);
	return sb;
}

} // namespace

void PMDoTLiveScenePreviewDock::_bind_methods() {
}

PMDoTLiveScenePreviewDock::PMDoTLiveScenePreviewDock() {
	set_name("PMDoTLivePreview");
	set_v_size_flags(SIZE_EXPAND_FILL);
	set_h_size_flags(SIZE_EXPAND_FILL);
	set_custom_minimum_size(Size2(260, 220) * EDSCALE);
	add_theme_constant_override("separation", Math::round(6 * EDSCALE));

	// --- Top Compact Header (28px) ---
	header_panel = memnew(PanelContainer);
	header_panel->set_custom_minimum_size(Size2(0, 28) * EDSCALE);
	Ref<StyleBoxFlat> header_sb = make_solid_box(PMDoTThemeTokens::bg_surface(), PMDoTThemeTokens::border_hairline(), 1, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
	header_sb->set_content_margin_individual(8 * EDSCALE, 3 * EDSCALE, 8 * EDSCALE, 3 * EDSCALE);
	header_panel->add_theme_style_override(SceneStringName(panel), header_sb);
	add_child(header_panel);

	HBoxContainer *header_hb = memnew(HBoxContainer);
	header_hb->add_theme_constant_override("separation", Math::round(6 * EDSCALE));
	header_panel->add_child(header_hb);

	scene_title_label = memnew(Label);
	scene_title_label->set_text("Cena: Sem cena");
	scene_title_label->set_h_size_flags(SIZE_EXPAND_FILL);
	scene_title_label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
	scene_title_label->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
	scene_title_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_primary());
	header_hb->add_child(scene_title_label);

	// [HOT-RELOAD] emerald badge
	badge_idle_style = make_solid_box(PMDoTThemeTokens::bg_card(), PMDoTThemeTokens::accent_green().darkened(0.45f), 1, 4);
	badge_idle_style->set_content_margin_individual(6 * EDSCALE, 2 * EDSCALE, 6 * EDSCALE, 2 * EDSCALE);
	badge_active_style = make_solid_box(PMDoTThemeTokens::accent_green().darkened(0.65f), PMDoTThemeTokens::accent_green(), 1, 4);
	badge_active_style->set_content_margin_individual(6 * EDSCALE, 2 * EDSCALE, 6 * EDSCALE, 2 * EDSCALE);

	hot_reload_badge = memnew(PanelContainer);
	hot_reload_badge->add_theme_style_override(SceneStringName(panel), badge_idle_style);
	header_hb->add_child(hot_reload_badge);

	hot_reload_label = memnew(Label);
	hot_reload_label->set_text("HOT-RELOAD");
	hot_reload_label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
	hot_reload_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::accent_green_light());
	hot_reload_badge->add_child(hot_reload_label);

	// [2D ->] jump button
	jump_2d_button = memnew(Button);
	jump_2d_button->set_text(String::utf8("2D \u2197"));
	jump_2d_button->set_focus_mode(FOCUS_NONE);
	jump_2d_button->set_tooltip_text(TTR("Ir para a bancada 2D"));
	{
		Ref<StyleBoxFlat> sb_norm = make_solid_box(PMDoTThemeTokens::bg_card(), PMDoTThemeTokens::border_hairline(), 1, 4);
		sb_norm->set_content_margin_individual(8 * EDSCALE, 2 * EDSCALE, 8 * EDSCALE, 2 * EDSCALE);
		Ref<StyleBoxFlat> sb_hov = make_solid_box(PMDoTThemeTokens::purple_bg_hover(), PMDoTThemeTokens::primary_purple(), 1, 4);
		sb_hov->set_content_margin_individual(8 * EDSCALE, 2 * EDSCALE, 8 * EDSCALE, 2 * EDSCALE);
		jump_2d_button->add_theme_style_override(CoreStringName(normal), sb_norm);
		jump_2d_button->add_theme_style_override("hover", sb_hov);
		jump_2d_button->add_theme_style_override("pressed", sb_hov);
		jump_2d_button->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::primary_purple_light());
		jump_2d_button->add_theme_color_override("font_hover_color", PMDoTThemeTokens::text_white());
	}
	jump_2d_button->connect(SceneStringName(pressed), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_jump_2d_pressed));
	header_hb->add_child(jump_2d_button);

	// [▶ F6] play current scene button
	play_current_button = memnew(Button);
	play_current_button->set_text(String::utf8("\u25B6 F6"));
	play_current_button->set_focus_mode(FOCUS_NONE);
	play_current_button->set_tooltip_text(TTR("Executar cena atual (F6)"));
	{
		Ref<StyleBoxFlat> sb_norm = make_solid_box(PMDoTThemeTokens::accent_green().darkened(0.6f), PMDoTThemeTokens::accent_green(), 1, 4);
		sb_norm->set_content_margin_individual(8 * EDSCALE, 2 * EDSCALE, 8 * EDSCALE, 2 * EDSCALE);
		Ref<StyleBoxFlat> sb_hov = make_solid_box(PMDoTThemeTokens::accent_green(), PMDoTThemeTokens::accent_green_hover(), 1, 4);
		sb_hov->set_content_margin_individual(8 * EDSCALE, 2 * EDSCALE, 8 * EDSCALE, 2 * EDSCALE);
		play_current_button->add_theme_style_override(CoreStringName(normal), sb_norm);
		play_current_button->add_theme_style_override("hover", sb_hov);
		play_current_button->add_theme_style_override("pressed", sb_hov);
		play_current_button->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::accent_green_light());
		play_current_button->add_theme_color_override("font_hover_color", PMDoTThemeTokens::text_on_accent_hover());
	}
	play_current_button->connect(SceneStringName(pressed), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_play_current_pressed));
	header_hb->add_child(play_current_button);

	// --- Center Interactive Preview Viewport ---
	viewport_frame = memnew(PanelContainer);
	viewport_frame->set_v_size_flags(SIZE_EXPAND_FILL);
	viewport_frame->set_h_size_flags(SIZE_EXPAND_FILL);
	Ref<StyleBoxFlat> vp_sb = make_solid_box(PMDoTThemeTokens::bg_base(), PMDoTThemeTokens::primary_purple(), 1, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
	vp_sb->set_content_margin_all(2 * EDSCALE);
	viewport_frame->add_theme_style_override(SceneStringName(panel), vp_sb);
	add_child(viewport_frame);

	preview_texture_rect = memnew(TextureRect);
	preview_texture_rect->set_v_size_flags(SIZE_EXPAND_FILL);
	preview_texture_rect->set_h_size_flags(SIZE_EXPAND_FILL);
	preview_texture_rect->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
	preview_texture_rect->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
	preview_texture_rect->set_texture_filter(CanvasItem::TEXTURE_FILTER_NEAREST);
	viewport_frame->add_child(preview_texture_rect);

	empty_state_label = memnew(Label);
	empty_state_label->set_text(TTR("Abra ou crie uma cena 2D para visualizar o LiveLink."));
	empty_state_label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	empty_state_label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
	empty_state_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	empty_state_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_muted());
	viewport_frame->add_child(empty_state_label);

	// --- Footer Metadata Strip ---
	footer_panel = memnew(PanelContainer);
	Ref<StyleBoxFlat> footer_sb = make_solid_box(PMDoTThemeTokens::bg_card(), PMDoTThemeTokens::border_hairline(), 1, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
	footer_sb->set_content_margin_individual(8 * EDSCALE, 6 * EDSCALE, 8 * EDSCALE, 6 * EDSCALE);
	footer_panel->add_theme_style_override(SceneStringName(panel), footer_sb);
	add_child(footer_panel);

	VBoxContainer *footer_vb = memnew(VBoxContainer);
	footer_vb->add_theme_constant_override("separation", Math::round(3 * EDSCALE));
	footer_panel->add_child(footer_vb);

	root_info_label = memnew(Label);
	root_info_label->set_text("Raiz: - | Filhos: 0");
	root_info_label->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
	root_info_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_primary());
	footer_vb->add_child(root_info_label);

	scripts_info_label = memnew(Label);
	scripts_info_label->set_text("Scripts: Nenhum");
	scripts_info_label->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
	scripts_info_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_secondary());
	footer_vb->add_child(scripts_info_label);

	resolution_info_label = memnew(Label);
	resolution_info_label->set_text(String::utf8("Resolu\u00e7\u00e3o base: 320\u00d7180"));
	resolution_info_label->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_muted());
	footer_vb->add_child(resolution_info_label);
}

PMDoTLiveScenePreviewDock::~PMDoTLiveScenePreviewDock() {
}

void PMDoTLiveScenePreviewDock::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			_connect_editor_signals();
			bool vis = is_visible_in_tree();
			set_process(vis);
			if (vis) {
				refresh_preview();
			}
		} break;

		case NOTIFICATION_VISIBILITY_CHANGED: {
			bool vis = is_visible_in_tree();
			set_process(vis);
			refresh_accumulator = 0.0;
			if (vis) {
				refresh_preview();
			} else {
				_restore_viewport_when_hidden();
			}
		} break;

		case NOTIFICATION_PROCESS: {
			if (!is_visible_in_tree()) {
				set_process(false);
				return;
			}
			double dt = get_process_delta_time();
			if (hot_reload_flash_remaining > 0.0) {
				hot_reload_flash_remaining -= dt;
				if (hot_reload_flash_remaining <= 0.0) {
					hot_reload_flash_remaining = 0.0;
					_update_hot_reload_badge_visual();
				}
			}

			refresh_accumulator += dt;
			if (refresh_accumulator >= 0.5) {
				refresh_accumulator = 0.0;
				refresh_preview();
			}
		} break;

		case NOTIFICATION_EXIT_TREE: {
			set_process(false);
			_restore_viewport_when_hidden();
			_disconnect_editor_signals();
		} break;
	}
}

void PMDoTLiveScenePreviewDock::_connect_editor_signals() {
	if (signals_connected) {
		return;
	}
	signals_connected = true;

	if (EditorFileSystem::get_singleton()) {
		if (!EditorFileSystem::get_singleton()->is_connected(SNAME("filesystem_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_filesystem_changed))) {
			EditorFileSystem::get_singleton()->connect(SNAME("filesystem_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_filesystem_changed));
		}
		if (!EditorFileSystem::get_singleton()->is_connected(SNAME("sources_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_sources_changed))) {
			EditorFileSystem::get_singleton()->connect(SNAME("sources_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_sources_changed));
		}
	}

	if (EditorNode::get_singleton()) {
		if (!EditorNode::get_singleton()->is_connected(SNAME("scene_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_scene_changed))) {
			EditorNode::get_singleton()->connect(SNAME("scene_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_scene_changed));
		}
		if (!EditorNode::get_singleton()->is_connected(SNAME("scene_saved"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_scene_saved))) {
			EditorNode::get_singleton()->connect(SNAME("scene_saved"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_scene_saved));
		}
	}
}

void PMDoTLiveScenePreviewDock::_disconnect_editor_signals() {
	if (!signals_connected) {
		return;
	}
	signals_connected = false;

	if (EditorFileSystem::get_singleton()) {
		if (EditorFileSystem::get_singleton()->is_connected(SNAME("filesystem_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_filesystem_changed))) {
			EditorFileSystem::get_singleton()->disconnect(SNAME("filesystem_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_filesystem_changed));
		}
		if (EditorFileSystem::get_singleton()->is_connected(SNAME("sources_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_sources_changed))) {
			EditorFileSystem::get_singleton()->disconnect(SNAME("sources_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_sources_changed));
		}
	}

	if (EditorNode::get_singleton()) {
		if (EditorNode::get_singleton()->is_connected(SNAME("scene_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_scene_changed))) {
			EditorNode::get_singleton()->disconnect(SNAME("scene_changed"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_scene_changed));
		}
		if (EditorNode::get_singleton()->is_connected(SNAME("scene_saved"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_scene_saved))) {
			EditorNode::get_singleton()->disconnect(SNAME("scene_saved"), callable_mp(this, &PMDoTLiveScenePreviewDock::_on_scene_saved));
		}
	}
}

void PMDoTLiveScenePreviewDock::_on_filesystem_changed() {
	_trigger_hot_reload_badge();
	if (is_visible_in_tree()) {
		refresh_preview();
	}
}

void PMDoTLiveScenePreviewDock::_on_sources_changed(bool) {
	_trigger_hot_reload_badge();
	if (is_visible_in_tree()) {
		refresh_preview();
	}
}

void PMDoTLiveScenePreviewDock::_on_scene_changed() {
	if (is_visible_in_tree()) {
		refresh_preview();
	}
}

void PMDoTLiveScenePreviewDock::_on_scene_saved(const String &) {
	_trigger_hot_reload_badge();
	if (is_visible_in_tree()) {
		refresh_preview();
	}
}

void PMDoTLiveScenePreviewDock::_on_jump_2d_pressed() {
	if (EditorNode::get_singleton()) {
		EditorNode::get_singleton()->select_editor_by_name("2D");
	}
}

void PMDoTLiveScenePreviewDock::_on_play_current_pressed() {
	if (EditorRunBar::get_singleton()) {
		EditorRunBar::get_singleton()->play_current_scene();
	}
}

void PMDoTLiveScenePreviewDock::_trigger_hot_reload_badge() {
	if (Time::get_singleton()) {
		last_hot_reload_time = Time::get_singleton()->get_time_string_from_system();
	}
	hot_reload_flash_remaining = 3.0;
	_update_hot_reload_badge_visual();
}

void PMDoTLiveScenePreviewDock::_update_hot_reload_badge_visual() {
	if (!hot_reload_badge || !hot_reload_label) {
		return;
	}

	bool active = hot_reload_flash_remaining > 0.0;
	hot_reload_badge->add_theme_style_override(SceneStringName(panel), active ? badge_active_style : badge_idle_style);

	if (last_hot_reload_time.is_empty()) {
		hot_reload_label->set_text("HOT-RELOAD");
	} else {
		hot_reload_label->set_text("HOT-RELOAD " + last_hot_reload_time);
	}
	hot_reload_label->add_theme_color_override(
			SceneStringName(font_color),
			active ? PMDoTThemeTokens::accent_green_light() : PMDoTThemeTokens::accent_green());
}

void PMDoTLiveScenePreviewDock::_bind_scene_viewport_texture() {
	if (!preview_texture_rect || !EditorNode::get_singleton()) {
		return;
	}
	SubViewport *sr = EditorNode::get_singleton()->get_scene_root();
	if (!sr) {
		preview_texture_rect->set_texture(Ref<Texture2D>());
		return;
	}
	Ref<ViewportTexture> vp_tex = sr->get_texture();
	if (preview_texture_rect->get_texture() != vp_tex) {
		preview_texture_rect->set_texture(vp_tex);
	}
}

void PMDoTLiveScenePreviewDock::_request_viewport_frame_if_needed() {
	if (canvas_editor_active || !EditorNode::get_singleton() || !RenderingServer::get_singleton()) {
		return;
	}
	SubViewport *sr = EditorNode::get_singleton()->get_scene_root();
	Node *edited = (EditorNode::get_editor_data().get_edited_scene() >= 0) ? EditorNode::get_singleton()->get_edited_scene() : nullptr;
	if (!sr || !edited) {
		return;
	}
	RID vp_rid = sr->get_viewport_rid();
	if (vp_rid.is_valid()) {
		RenderingServer::get_singleton()->viewport_set_disable_2d(vp_rid, false);
		RenderingServer::get_singleton()->viewport_set_environment_mode(vp_rid, RS::VIEWPORT_ENVIRONMENT_ENABLED);
		RenderingServer::get_singleton()->viewport_set_update_mode(vp_rid, RS::VIEWPORT_UPDATE_ONCE);
	}
}

void PMDoTLiveScenePreviewDock::_restore_viewport_when_hidden() {
	if (!EditorNode::get_singleton() || !RenderingServer::get_singleton()) {
		return;
	}
	SubViewport *sr = EditorNode::get_singleton()->get_scene_root();
	if (!sr) {
		return;
	}
	RID vp_rid = sr->get_viewport_rid();
	if (vp_rid.is_valid()) {
		RenderingServer::get_singleton()->viewport_set_update_mode(vp_rid, RS::VIEWPORT_UPDATE_WHEN_VISIBLE);
		if (!canvas_editor_active) {
			RenderingServer::get_singleton()->viewport_set_disable_2d(vp_rid, true);
			RenderingServer::get_singleton()->viewport_set_environment_mode(vp_rid, RS::VIEWPORT_ENVIRONMENT_DISABLED);
		}
	}
}

void PMDoTLiveScenePreviewDock::_collect_scene_stats(Node *p_node, int &r_node_count, HashSet<String> &r_script_names) const {
	if (!p_node) {
		return;
	}
	r_node_count++;

	Ref<Script> scr = p_node->get_script();
	if (scr.is_valid()) {
		String spath = scr->get_path();
		if (!spath.is_empty()) {
			String ext = spath.get_extension().to_lower();
			if (ext == "cs" || ext == "cpp" || ext == "h" || ext == "hpp" || !ext.is_empty()) {
				r_script_names.insert(spath.get_file());
			}
		} else {
			r_script_names.insert(scr->get_class());
		}
	}

	for (int i = 0; i < p_node->get_child_count(); i++) {
		_collect_scene_stats(p_node->get_child(i), r_node_count, r_script_names);
	}
}

void PMDoTLiveScenePreviewDock::set_canvas_editor_active(bool p_active) {
	canvas_editor_active = p_active;
	if (canvas_editor_active) {
		if (EditorNode::get_singleton() && RenderingServer::get_singleton()) {
			SubViewport *sr = EditorNode::get_singleton()->get_scene_root();
			if (sr && sr->get_viewport_rid().is_valid()) {
				RenderingServer::get_singleton()->viewport_set_update_mode(sr->get_viewport_rid(), RS::VIEWPORT_UPDATE_WHEN_VISIBLE);
			}
		}
	} else if (is_visible_in_tree()) {
		refresh_preview();
	}
}

void PMDoTLiveScenePreviewDock::refresh_preview() {
	if (!EditorNode::get_singleton()) {
		return;
	}

	int base_w = 320;
	int base_h = 180;
	if (ProjectSettings::get_singleton()) {
		base_w = int(GLOBAL_GET("display/window/size/viewport_width"));
		base_h = int(GLOBAL_GET("display/window/size/viewport_height"));
	}

	Node *edited_scene = (EditorNode::get_editor_data().get_edited_scene() >= 0) ? EditorNode::get_singleton()->get_edited_scene() : nullptr;
	_bind_scene_viewport_texture();

	if (!edited_scene) {
		if (scene_title_label) {
			scene_title_label->set_text(vformat(String::utf8("Cena: Sem cena (%d\u00d7%d)"), base_w, base_h));
		}
		if (empty_state_label) {
			empty_state_label->show();
		}
		if (preview_texture_rect) {
			preview_texture_rect->hide();
		}
		if (root_info_label) {
			root_info_label->set_text("Raiz: Nenhuma | Filhos: 0");
		}
		if (scripts_info_label) {
			scripts_info_label->set_text("Scripts (.cs/.cpp): Nenhum");
		}
		if (resolution_info_label) {
			resolution_info_label->set_text(vformat(String::utf8("Viewport Base: %d\u00d7%d (Nearest)"), base_w, base_h));
		}
		return;
	}

	if (empty_state_label) {
		empty_state_label->hide();
	}
	if (preview_texture_rect) {
		preview_texture_rect->show();
	}

	_request_viewport_frame_if_needed();

	String scene_path = edited_scene->get_scene_file_path();
	String scene_name = scene_path.is_empty() ? String(edited_scene->get_name()) + " (Unsaved)" : scene_path.get_file();

	if (scene_title_label) {
		scene_title_label->set_text(vformat(String::utf8("Cena: %s (%d\u00d7%d)"), scene_name, base_w, base_h));
	}

	int total_nodes = 0;
	HashSet<String> scripts;
	_collect_scene_stats(edited_scene, total_nodes, scripts);
	int child_count = MAX(0, total_nodes - 1);

	if (root_info_label) {
		root_info_label->set_text(vformat("Raiz: %s (%s) | Filhos: %d (%d total)", edited_scene->get_name(), edited_scene->get_class(), child_count, total_nodes));
	}

	if (scripts_info_label) {
		if (scripts.is_empty()) {
			scripts_info_label->set_text("Scripts (.cs/.cpp): Nenhum anexado");
		} else {
			Vector<String> sorted_scripts;
			for (const String &s : scripts) {
				sorted_scripts.push_back(s);
			}
			sorted_scripts.sort();
			String joined = String(", ").join(sorted_scripts);
			scripts_info_label->set_text("Scripts: " + joined);
		}
	}

	if (resolution_info_label) {
		resolution_info_label->set_text(vformat(String::utf8("Viewport Base: %d\u00d7%d | Filtro: Nearest-Neighbor"), base_w, base_h));
	}
}

#endif // TOOLS_ENABLED
