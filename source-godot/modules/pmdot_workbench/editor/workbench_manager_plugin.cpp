#ifdef TOOLS_ENABLED

#include "workbench_manager_plugin.h"

#include "core/config/project_settings.h"
#include "core/input/input_event.h"
#include "core/io/file_access.h"
#include "core/object/callable_method_pointer.h"
#include "core/object/class_db.h"
#include "core/os/keyboard.h"
#include "editor/editor_dock_manager.h"
#include "editor/editor_file_system.h"
#include "editor/editor_node.h"
#include "editor/editor_settings.h"
#include "editor/filesystem_dock.h"
#include "editor/gui/editor_title_bar.h"
#include "editor/import_dock.h"
#include "editor/inspector_dock.h"
#include "editor/node_dock.h"
#include "editor/scene_tree_dock.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/pmdot_theme_tokens.h"
#include "live_scene_preview_dock.h"
#include "scene/2d/node_2d.h"
#include "scene/3d/node_3d.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/control.h"
#include "scene/main/viewport.h"
#include "scene/resources/style_box_flat.h"

void PMDoTWorkbenchPlugin::_bind_methods() {
}

PMDoTWorkbenchPlugin::PMDoTWorkbenchPlugin() {
	workbench_layouts.instantiate();

	ED_SHORTCUT("pmdot/workbench_scene", TTR("Bancada Cena (2D/3D)"), KeyModifierMask::ALT | Key::KEY_1);
	ED_SHORTCUT("pmdot/workbench_code", TTR("Bancada Code"), KeyModifierMask::ALT | Key::KEY_2);
	ED_SHORTCUT("pmdot/workbench_pixel", TTR("Bancada Pixel (Aseprite)"), KeyModifierMask::ALT | Key::KEY_3);
	ED_SHORTCUT("pmdot/workbench_game", TTR("Bancada Game (QA)"), KeyModifierMask::ALT | Key::KEY_4);

	live_preview_dock = memnew(PMDoTLiveScenePreviewDock);
	live_preview_dock->set_name("PMDoTLivePreview");

	if (EditorDockManager::get_singleton()) {
		EditorDockManager::get_singleton()->add_dock(
				live_preview_dock,
				TTR("Live 2D"),
				EditorDockManager::DOCK_SLOT_RIGHT_UL,
				nullptr,
				SNAME("2D"));
		EditorDockManager::get_singleton()->close_dock(live_preview_dock);
	}
}

PMDoTWorkbenchPlugin::~PMDoTWorkbenchPlugin() {
}

void PMDoTWorkbenchPlugin::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			set_process_shortcut_input(true);
		} break;

		case NOTIFICATION_READY: {
			_connect_signals();
			_queue_adaptive_refresh();
			if (current_workbench.is_empty() && EditorNode::get_singleton() && EditorNode::get_singleton()->get_editor_plugin_screen()) {
				_on_main_screen_changed(EditorNode::get_singleton()->get_editor_plugin_screen()->get_name());
			}
		} break;

		case NOTIFICATION_EXIT_TREE: {
			set_process_shortcut_input(false);
			_disconnect_signals();

			bool editor_exiting = EditorNode::get_singleton() && EditorNode::get_singleton()->is_exiting();
			if (!editor_exiting) {
				if (live_preview_dock && EditorDockManager::get_singleton()) {
					EditorDockManager::get_singleton()->remove_dock(live_preview_dock);
					memdelete(live_preview_dock);
					live_preview_dock = nullptr;
				}
				if (reveal_dim_button) {
					reveal_dim_button->queue_free();
					reveal_dim_button = nullptr;
				}
			}
		} break;
	}
}

void PMDoTWorkbenchPlugin::shortcut_input(const Ref<InputEvent> &p_event) {
	if (p_event.is_null() || !EditorSettings::get_singleton()) {
		return;
	}

	if (ED_IS_SHORTCUT("pmdot/workbench_scene", p_event)) {
		_switch_to_workbench(1);
		if (get_viewport()) {
			get_viewport()->set_input_as_handled();
		}
		return;
	}
	if (ED_IS_SHORTCUT("pmdot/workbench_code", p_event)) {
		_switch_to_workbench(2);
		if (get_viewport()) {
			get_viewport()->set_input_as_handled();
		}
		return;
	}
	if (ED_IS_SHORTCUT("pmdot/workbench_pixel", p_event)) {
		_switch_to_workbench(3);
		if (get_viewport()) {
			get_viewport()->set_input_as_handled();
		}
		return;
	}
	if (ED_IS_SHORTCUT("pmdot/workbench_game", p_event)) {
		_switch_to_workbench(4);
		if (get_viewport()) {
			get_viewport()->set_input_as_handled();
		}
		return;
	}
}

void PMDoTWorkbenchPlugin::_switch_to_workbench(int p_slot) {
	if (!EditorNode::get_singleton()) {
		return;
	}

	switch (p_slot) {
		case 1: {
			Button *b2d = _find_main_screen_button("2D");
			Button *b3d = _find_main_screen_button("3D");
			if (b2d && b2d->is_visible()) {
				EditorNode::get_singleton()->select_editor_by_name("2D");
			} else if (b3d && b3d->is_visible()) {
				EditorNode::get_singleton()->select_editor_by_name("3D");
			} else if (b2d) {
				b2d->set_visible(true);
				EditorNode::get_singleton()->select_editor_by_name("2D");
			}
		} break;
		case 2: {
			if (_find_main_screen_button("Code")) {
				EditorNode::get_singleton()->select_editor_by_name("Code");
			} else if (_find_main_screen_button("Script")) {
				EditorNode::get_singleton()->select_editor_by_name("Script");
			}
		} break;
		case 3: {
			if (_find_main_screen_button("Aseprite")) {
				EditorNode::get_singleton()->select_editor_by_name("Aseprite");
			} else if (_find_main_screen_button("Pixel")) {
				EditorNode::get_singleton()->select_editor_by_name("Pixel");
			}
		} break;
		case 4: {
			if (_find_main_screen_button("Game")) {
				EditorNode::get_singleton()->select_editor_by_name("Game");
			}
		} break;
	}
}

void PMDoTWorkbenchPlugin::_connect_signals() {
	if (signals_connected) {
		return;
	}
	signals_connected = true;

	if (!is_connected(SNAME("main_screen_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_main_screen_changed))) {
		connect(SNAME("main_screen_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_main_screen_changed));
	}

	if (EditorFileSystem::get_singleton()) {
		if (!EditorFileSystem::get_singleton()->is_connected(SNAME("filesystem_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_filesystem_changed))) {
			EditorFileSystem::get_singleton()->connect(SNAME("filesystem_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_filesystem_changed));
		}
	}
	if (EditorNode::get_singleton()) {
		if (!EditorNode::get_singleton()->is_connected(SNAME("scene_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_scene_changed))) {
			EditorNode::get_singleton()->connect(SNAME("scene_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_scene_changed));
		}
		if (!EditorNode::get_singleton()->is_connected(SNAME("scene_saved"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_scene_saved))) {
			EditorNode::get_singleton()->connect(SNAME("scene_saved"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_scene_saved));
		}
	}
}

void PMDoTWorkbenchPlugin::_disconnect_signals() {
	if (!signals_connected) {
		return;
	}
	signals_connected = false;

	if (is_connected(SNAME("main_screen_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_main_screen_changed))) {
		disconnect(SNAME("main_screen_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_main_screen_changed));
	}

	if (EditorFileSystem::get_singleton()) {
		if (EditorFileSystem::get_singleton()->is_connected(SNAME("filesystem_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_filesystem_changed))) {
			EditorFileSystem::get_singleton()->disconnect(SNAME("filesystem_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_filesystem_changed));
		}
	}
	if (EditorNode::get_singleton()) {
		if (EditorNode::get_singleton()->is_connected(SNAME("scene_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_scene_changed))) {
			EditorNode::get_singleton()->disconnect(SNAME("scene_changed"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_scene_changed));
		}
		if (EditorNode::get_singleton()->is_connected(SNAME("scene_saved"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_scene_saved))) {
			EditorNode::get_singleton()->disconnect(SNAME("scene_saved"), callable_mp(this, &PMDoTWorkbenchPlugin::_on_scene_saved));
		}
	}
}

void PMDoTWorkbenchPlugin::_on_filesystem_changed() {
	_queue_adaptive_refresh();
}

void PMDoTWorkbenchPlugin::_on_scene_changed() {
	_queue_adaptive_refresh();
}

void PMDoTWorkbenchPlugin::_on_scene_saved(const String &) {
	_queue_adaptive_refresh();
}

void PMDoTWorkbenchPlugin::_on_reveal_dim_pressed() {
	if (detected_has_2d && !detected_has_3d) {
		force_show_3d = !force_show_3d;
	} else if (!detected_has_2d && detected_has_3d) {
		force_show_2d = !force_show_2d;
	}
	_refresh_adaptive_visibility();
}

void PMDoTWorkbenchPlugin::_queue_adaptive_refresh() {
	if (scan_queued || !is_inside_tree()) {
		return;
	}
	scan_queued = true;
	callable_mp(this, &PMDoTWorkbenchPlugin::_refresh_adaptive_visibility).call_deferred();
}

HBoxContainer *PMDoTWorkbenchPlugin::_find_main_editor_buttons_hb() const {
	if (!EditorNode::get_singleton()) {
		return nullptr;
	}
	EditorTitleBar *title_bar = EditorNode::get_title_bar();
	if (!title_bar) {
		return nullptr;
	}

	for (int i = 0; i < title_bar->get_child_count(); i++) {
		HBoxContainer *hb = Object::cast_to<HBoxContainer>(title_bar->get_child(i));
		if (!hb) {
			continue;
		}
		for (int j = 0; j < hb->get_child_count(); j++) {
			Button *btn = Object::cast_to<Button>(hb->get_child(j));
			if (btn && (btn->get_text() == "2D" || btn->get_text() == "3D")) {
				return hb;
			}
		}
	}
	return nullptr;
}

Button *PMDoTWorkbenchPlugin::_find_main_screen_button(const String &p_name) const {
	HBoxContainer *hb = _find_main_editor_buttons_hb();
	if (!hb) {
		return nullptr;
	}
	for (int i = 0; i < hb->get_child_count(); i++) {
		Button *btn = Object::cast_to<Button>(hb->get_child(i));
		if (btn && btn != reveal_dim_button && btn->get_text() == p_name) {
			return btn;
		}
	}
	return nullptr;
}

void PMDoTWorkbenchPlugin::_ensure_reveal_button(HBoxContainer *p_hb) {
	if (!p_hb) {
		return;
	}
	if (!reveal_dim_button) {
		reveal_dim_button = memnew(Button);
		reveal_dim_button->set_name("PMDoTRevealDimensionButton");
		reveal_dim_button->set_focus_mode(Control::FOCUS_NONE);
		reveal_dim_button->set_flat(false);
		reveal_dim_button->set_custom_minimum_size(Size2(0, 22) * EDSCALE);

		Ref<StyleBoxFlat> sb_norm;
		sb_norm.instantiate();
		sb_norm->set_bg_color(PMDoTThemeTokens::bg_card());
		sb_norm->set_border_width_all(1);
		sb_norm->set_border_color(PMDoTThemeTokens::border_hairline());
		sb_norm->set_corner_radius_all(4);
		sb_norm->set_content_margin_individual(6 * EDSCALE, 1 * EDSCALE, 6 * EDSCALE, 1 * EDSCALE);

		Ref<StyleBoxFlat> sb_hov = sb_norm->duplicate();
		sb_hov->set_bg_color(PMDoTThemeTokens::purple_bg_hover());
		sb_hov->set_border_color(PMDoTThemeTokens::primary_purple());

		reveal_dim_button->add_theme_style_override(CoreStringName(normal), sb_norm);
		reveal_dim_button->add_theme_style_override("hover", sb_hov);
		reveal_dim_button->add_theme_style_override("pressed", sb_hov);
		reveal_dim_button->add_theme_color_override(SceneStringName(font_color), PMDoTThemeTokens::text_muted());
		reveal_dim_button->add_theme_color_override("font_hover_color", PMDoTThemeTokens::primary_purple_light());

		reveal_dim_button->connect(SceneStringName(pressed), callable_mp(this, &PMDoTWorkbenchPlugin::_on_reveal_dim_pressed));
		p_hb->add_child(reveal_dim_button);
	} else if (reveal_dim_button->get_parent() == p_hb) {
		reveal_dim_button->move_to_front();
	}
}

int PMDoTWorkbenchPlugin::classify_node_class(const StringName &p_class_name) {
	if (p_class_name == StringName()) {
		return DIM_NONE;
	}

	String s = String(p_class_name);
	if (s == "Node3D" || s == "Spatial" || ClassDB::is_parent_class(p_class_name, SNAME("Node3D"))) {
		return DIM_3D;
	}
	if (s == "Node2D" || s == "Control" || s == "CanvasItem" ||
			ClassDB::is_parent_class(p_class_name, SNAME("Node2D")) ||
			ClassDB::is_parent_class(p_class_name, SNAME("Control")) ||
			ClassDB::is_parent_class(p_class_name, SNAME("CanvasItem"))) {
		return DIM_2D;
	}
	return DIM_NONE;
}

int PMDoTWorkbenchPlugin::classify_tscn_header(const String &p_tscn_text) {
	int flags = DIM_NONE;
	Vector<String> lines = p_tscn_text.split("\n");
	int checked_nodes = 0;

	for (int i = 0; i < lines.size(); i++) {
		String line = lines[i].strip_edges();
		if (!line.begins_with("[node ")) {
			continue;
		}
		int type_pos = line.find("type=\"");
		if (type_pos != -1) {
			int start = type_pos + 6;
			int end = line.find("\"", start);
			if (end > start) {
				String type_name = line.substr(start, end - start);
				flags |= classify_node_class(StringName(type_name));
			}
		}
		checked_nodes++;
		if (checked_nodes >= 8 || (flags == (DIM_2D | DIM_3D))) {
			break;
		}
	}
	return flags;
}

PMDoTWorkbenchPlugin::AdaptiveVisibilityDecision PMDoTWorkbenchPlugin::resolve_adaptive_visibility(
		bool p_has_2d,
		bool p_has_3d,
		bool p_force_show_2d,
		bool p_force_show_3d) {
	AdaptiveVisibilityDecision decision;

	if (p_has_2d && !p_has_3d) {
		decision.show_2d = true;
		decision.show_3d = p_force_show_3d;
		decision.show_reveal_3d = true;
		decision.show_reveal_2d = false;
	} else if (!p_has_2d && p_has_3d) {
		decision.show_2d = p_force_show_2d;
		decision.show_3d = true;
		decision.show_reveal_3d = false;
		decision.show_reveal_2d = true;
	} else {
		decision.show_2d = true;
		decision.show_3d = true;
		decision.show_reveal_3d = false;
		decision.show_reveal_2d = false;
	}

	return decision;
}

void PMDoTWorkbenchPlugin::_scan_node_tree_dimensions(Node *p_node, bool &r_has_2d, bool &r_has_3d) const {
	if (!p_node || (r_has_2d && r_has_3d)) {
		return;
	}

	if (Object::cast_to<Node3D>(p_node)) {
		r_has_3d = true;
	} else if (Object::cast_to<Node2D>(p_node) || Object::cast_to<Control>(p_node)) {
		r_has_2d = true;
	}

	for (int i = 0; i < p_node->get_child_count(); i++) {
		_scan_node_tree_dimensions(p_node->get_child(i), r_has_2d, r_has_3d);
		if (r_has_2d && r_has_3d) {
			return;
		}
	}
}

void PMDoTWorkbenchPlugin::_scan_filesystem_dimensions(EditorFileSystemDirectory *p_dir, bool &r_has_2d, bool &r_has_3d, int &r_budget) const {
	if (!p_dir || r_budget <= 0 || (r_has_2d && r_has_3d)) {
		return;
	}

	for (int i = 0; i < p_dir->get_file_count(); i++) {
		if (r_budget <= 0 || (r_has_2d && r_has_3d)) {
			return;
		}
		String path = p_dir->get_file_path(i);
		if (path.get_extension().to_lower() != "tscn") {
			continue;
		}
		r_budget--;

		Ref<FileAccess> fa = FileAccess::open(path, FileAccess::READ);
		if (fa.is_null()) {
			continue;
		}

		String header;
		for (int line_idx = 0; line_idx < 24 && !fa->eof_reached(); line_idx++) {
			header += fa->get_line() + "\n";
		}
		int flags = classify_tscn_header(header);
		if (flags & DIM_2D) {
			r_has_2d = true;
		}
		if (flags & DIM_3D) {
			r_has_3d = true;
		}
	}

	for (int i = 0; i < p_dir->get_subdir_count(); i++) {
		_scan_filesystem_dimensions(p_dir->get_subdir(i), r_has_2d, r_has_3d, r_budget);
		if (r_budget <= 0 || (r_has_2d && r_has_3d)) {
			return;
		}
	}
}

void PMDoTWorkbenchPlugin::_refresh_adaptive_visibility() {
	scan_queued = false;

	HBoxContainer *hb = _find_main_editor_buttons_hb();
	if (!hb) {
		return;
	}

	Button *btn_2d = _find_main_screen_button("2D");
	Button *btn_3d = _find_main_screen_button("3D");
	if (!btn_2d || !btn_3d) {
		return;
	}

	bool has_2d = false;
	bool has_3d = false;

	// 1. Inspect currently edited scene and open scene tabs in memory.
	if (EditorNode::get_singleton()) {
		EditorData &ed_data = EditorNode::get_editor_data();
		if (ed_data.get_edited_scene() >= 0) {
			Node *edited = EditorNode::get_singleton()->get_edited_scene();
			_scan_node_tree_dimensions(edited, has_2d, has_3d);
		}

		for (int i = 0; i < ed_data.get_edited_scene_count(); i++) {
			_scan_node_tree_dimensions(ed_data.get_edited_scene_root(i), has_2d, has_3d);
		}
	}

	// 2. Inspect project scenes in EditorFileSystem (header-only scan, bounded budget).
	if (EditorFileSystem::get_singleton() && EditorFileSystem::get_singleton()->get_filesystem()) {
		int budget = 256;
		_scan_filesystem_dimensions(EditorFileSystem::get_singleton()->get_filesystem(), has_2d, has_3d, budget);
	}

	// 3. Check renderer method hint only when no scenes exist yet? Keep both visible if empty project.
	if (!has_2d && !has_3d && ProjectSettings::get_singleton()) {
		String rendering_method = String(GLOBAL_GET("rendering/renderer/rendering_method")).to_lower();
		if (rendering_method == "gl_compatibility") {
			// Empty compatibility project keeps both 2D and 3D available until scenes are created.
		}
	}

	// Automatically clear manual override if project now natively contains that dimension.
	if (has_3d) {
		force_show_3d = false;
	}
	if (has_2d) {
		force_show_2d = false;
	}

	detected_has_2d = has_2d;
	detected_has_3d = has_3d;

	AdaptiveVisibilityDecision decision = resolve_adaptive_visibility(has_2d, has_3d, force_show_2d, force_show_3d);

	btn_2d->set_visible(decision.show_2d);
	btn_3d->set_visible(decision.show_3d);

	// Switch away safely if the active tab was just hidden.
	if (!decision.show_3d && btn_3d->is_pressed() && decision.show_2d && EditorNode::get_singleton()) {
		EditorNode::get_singleton()->select_editor_by_name("2D");
	} else if (!decision.show_2d && btn_2d->is_pressed() && decision.show_3d && EditorNode::get_singleton()) {
		EditorNode::get_singleton()->select_editor_by_name("3D");
	}

	_ensure_reveal_button(hb);
	if (reveal_dim_button) {
		if (decision.show_reveal_3d) {
			reveal_dim_button->set_text(force_show_3d ? String::utf8("\u22123D") : "+3D");
			reveal_dim_button->set_tooltip_text(force_show_3d ? TTR("Ocultar bancada 3D (projeto apenas 2D)") : TTR("Revelar bancada 3D"));
			reveal_dim_button->show();
		} else if (decision.show_reveal_2d) {
			reveal_dim_button->set_text(force_show_2d ? String::utf8("\u22122D") : "+2D");
			reveal_dim_button->set_tooltip_text(force_show_2d ? TTR("Ocultar bancada 2D (projeto apenas 3D)") : TTR("Revelar bancada 2D"));
			reveal_dim_button->show();
		} else {
			reveal_dim_button->hide();
		}
	}
}

String PMDoTWorkbenchPlugin::_screen_to_workbench(const String &p_screen_name) {
	if (p_screen_name == "2D" || p_screen_name == "3D") {
		return "wb_scene";
	}
	if (p_screen_name == "Code" || p_screen_name == "Script") {
		return "wb_code";
	}
	if (p_screen_name == "Aseprite" || p_screen_name == "Pixel") {
		return "wb_pixel";
	}
	if (p_screen_name == "Game") {
		return "wb_game";
	}
	return "wb_scene";
}

void PMDoTWorkbenchPlugin::_safe_open_dock(Control *p_dock, bool p_set_current) {
	if (p_dock && EditorDockManager::get_singleton()) {
		EditorDockManager::get_singleton()->open_dock(p_dock, p_set_current);
	}
}

void PMDoTWorkbenchPlugin::_safe_close_dock(Control *p_dock) {
	if (p_dock && EditorDockManager::get_singleton()) {
		EditorDockManager::get_singleton()->close_dock(p_dock);
	}
}

void PMDoTWorkbenchPlugin::_apply_default_workbench_layout(const String &p_workbench) {
	if (p_workbench == "wb_code") {
		// Monaco provides Explorer/Outline/SCM; close editor side docks and open Live 2D on right.
		_safe_close_dock(SceneTreeDock::get_singleton());
		_safe_close_dock(ImportDock::get_singleton());
		_safe_close_dock(FileSystemDock::get_singleton());
		_safe_close_dock(InspectorDock::get_singleton());
		_safe_close_dock(NodeDock::get_singleton());
		_safe_open_dock(live_preview_dock, true);
	} else if (p_workbench == "wb_pixel") {
		// Clean maximum pixel canvas + FileSystemDock on the left.
		_safe_close_dock(SceneTreeDock::get_singleton());
		_safe_close_dock(ImportDock::get_singleton());
		_safe_close_dock(InspectorDock::get_singleton());
		_safe_close_dock(NodeDock::get_singleton());
		_safe_close_dock(live_preview_dock);
		_safe_open_dock(FileSystemDock::get_singleton(), true);
	} else {
		// "wb_scene": restore SceneTree, FileSystem, Inspector, Node and close Live 2D preview.
		_safe_close_dock(live_preview_dock);
		_safe_open_dock(SceneTreeDock::get_singleton(), true);
		_safe_open_dock(FileSystemDock::get_singleton(), true);
		_safe_open_dock(InspectorDock::get_singleton(), true);
		_safe_open_dock(NodeDock::get_singleton(), false);
	}
}

void PMDoTWorkbenchPlugin::_on_main_screen_changed(const String &p_screen_name) {
	last_screen_name = p_screen_name;

	if (live_preview_dock) {
		live_preview_dock->set_canvas_editor_active(p_screen_name == "2D");
	}

	EditorDockManager *dock_mgr = EditorDockManager::get_singleton();
	if (!dock_mgr) {
		return;
	}

	String next_wb = _screen_to_workbench(p_screen_name);
	if (next_wb == current_workbench) {
		return;
	}

	// Save current workbench dock state before switching (skip wb_game since docks are hidden there).
	if (!current_workbench.is_empty() && current_workbench != "wb_game") {
		dock_mgr->save_docks_to_config(workbench_layouts, current_workbench);
	}

	if (next_wb == "wb_game") {
		dock_mgr->set_docks_visible(false);
	} else {
		dock_mgr->set_docks_visible(true);
		if (initialized_workbenches.has(next_wb) && workbench_layouts->has_section(next_wb)) {
			dock_mgr->load_docks_from_config(workbench_layouts, next_wb);
		} else {
			_apply_default_workbench_layout(next_wb);
			initialized_workbenches.insert(next_wb);
		}
	}

	current_workbench = next_wb;
	_queue_adaptive_refresh();
}

#endif // TOOLS_ENABLED
