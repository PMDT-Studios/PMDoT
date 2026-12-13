#ifdef TOOLS_ENABLED

#include "code_flowchart_panel.h"

#include "devtools_ui_helpers.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/resource_loader.h"
#include "editor/editor_file_system.h"
#include "editor/editor_node.h"
#include "editor/plugins/script_editor_plugin.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/pmdot_theme_tokens.h"
#include "scene/gui/button.h"
#include "scene/gui/graph_edit.h"
#include "scene/gui/graph_node.h"
#include "scene/gui/label.h"
#include "scene/gui/option_button.h"

void PMDoTCodeFlowchartPanel::_bind_methods() {
}

void PMDoTCodeFlowchartPanel::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (!fs_signal_connected && EditorFileSystem::get_singleton()) {
				EditorFileSystem::get_singleton()->connect("filesystem_changed", callable_mp(this, &PMDoTCodeFlowchartPanel::_on_filesystem_changed), CONNECT_DEFERRED);
				fs_signal_connected = true;
			}
		} break;
		case NOTIFICATION_VISIBILITY_CHANGED: {
			if (is_visible_in_tree() && !initial_loaded) {
				initial_loaded = true;
				refresh_scripts();
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (fs_signal_connected && EditorFileSystem::get_singleton()) {
				EditorFileSystem::get_singleton()->disconnect("filesystem_changed", callable_mp(this, &PMDoTCodeFlowchartPanel::_on_filesystem_changed));
				fs_signal_connected = false;
			}
		} break;
	}
}

void PMDoTCodeFlowchartPanel::_collect_scripts_recursive(EditorFileSystemDirectory *p_dir, Vector<String> &r_paths) const {
	if (!p_dir) {
		return;
	}
	for (int i = 0; i < p_dir->get_file_count(); i++) {
		String path = p_dir->get_file_path(i);
		String ext = path.get_extension().to_lower();
		if (ext == "cs" || ext == "cpp" || ext == "cc" || ext == "cxx" || ext == "h" || ext == "hpp") {
			r_paths.push_back(path);
		}
	}
	for (int i = 0; i < p_dir->get_subdir_count(); i++) {
		_collect_scripts_recursive(p_dir->get_subdir(i), r_paths);
	}
}

void PMDoTCodeFlowchartPanel::_scan_dir_scripts_recursive(const String &p_dir, Vector<String> &r_paths, int p_depth) const {
	if (p_depth > 32) {
		return;
	}
	Ref<DirAccess> da = DirAccess::open(p_dir);
	if (da.is_null()) {
		return;
	}
	da->list_dir_begin();
	String name = da->get_next();
	while (!name.is_empty()) {
		if (name.begins_with(".") || name == "bin" || name == "obj" || name == "node_modules") {
			name = da->get_next();
			continue;
		}
		String full = p_dir.ends_with("/") ? (p_dir + name) : (p_dir + "/" + name);
		if (da->current_is_dir()) {
			_scan_dir_scripts_recursive(full, r_paths, p_depth + 1);
		} else {
			String ext = name.get_extension().to_lower();
			if (ext == "cs" || ext == "cpp" || ext == "cc" || ext == "cxx" || ext == "h" || ext == "hpp") {
				r_paths.push_back(full);
			}
		}
		name = da->get_next();
	}
	da->list_dir_end();
}

Color PMDoTCodeFlowchartPanel::_get_flow_kind_color(PMDoTFlowchartParser::FlowNodeKind p_kind) const {
	switch (p_kind) {
		case PMDoTFlowchartParser::FLOW_ENTRY:
			return PMDoTThemeTokens::accent_green(); // #10B981
		case PMDoTFlowchartParser::FLOW_BRANCH:
			return PMDoTThemeTokens::warning_amber(); // #F59E0B
		case PMDoTFlowchartParser::FLOW_LOOP:
			return PMDoTThemeTokens::primary_purple(); // #8B5CF6
		case PMDoTFlowchartParser::FLOW_CALL:
			return PMDoTThemeTokens::semantic_info(); // #38BDF8
		case PMDoTFlowchartParser::FLOW_RETURN:
			return PMDoTThemeTokens::danger_red(); // #EF4444
	}
	return PMDoTThemeTokens::semantic_info();
}

void PMDoTCodeFlowchartPanel::refresh_scripts() {
	if (!script_option) {
		return;
	}

	String prev_path = current_script_path;
	script_paths.clear();
	script_option->clear();

	EditorFileSystem *efs = EditorFileSystem::get_singleton();
	if (efs && efs->get_filesystem()) {
		_collect_scripts_recursive(efs->get_filesystem(), script_paths);
	}
	if (script_paths.is_empty()) {
		_scan_dir_scripts_recursive("res://", script_paths, 0);
	}
	script_paths.sort();

	if (script_paths.is_empty()) {
		current_script_path = String();
		current_source = String();
		current_methods.clear();
		if (method_option) {
			method_option->clear();
		}
		if (info_label) {
			info_label->set_text("Nenhum arquivo .cs / .cpp / .h encontrado.");
		}
		_rebuild_flowchart_graph();
		return;
	}

	int restore_idx = 0;
	for (int i = 0; i < script_paths.size(); i++) {
		String label = script_paths[i].trim_prefix("res://");
		script_option->add_item(label, i);
		if (script_paths[i] == prev_path) {
			restore_idx = i;
		}
	}
	script_option->select(restore_idx);
	_on_script_selected(restore_idx);
}

void PMDoTCodeFlowchartPanel::_rebuild_method_list() {
	if (!method_option) {
		return;
	}
	String prev_method;
	if (method_option->get_selected() >= 0 && method_option->get_selected() < current_methods.size()) {
		prev_method = current_methods[method_option->get_selected()].name;
	}

	method_option->clear();
	current_methods.clear();
	if (current_source.is_empty()) {
		_rebuild_flowchart_graph();
		return;
	}

	String ext = current_script_path.get_extension().to_lower();
	String hint = (ext == "cs") ? "cs" : "cpp";
	current_methods = PMDoTFlowchartParser::extract_methods(current_source, hint);

	if (current_methods.is_empty()) {
		if (info_label) {
			info_label->set_text("Nenhum método detectado em " + current_script_path.get_file());
		}
		_rebuild_flowchart_graph();
		return;
	}

	int restore_idx = 0;
	for (int i = 0; i < current_methods.size(); i++) {
		const auto &m = current_methods[i];
		method_option->add_item(vformat("%s() [L%d]", m.name, m.start_line), i);
		if (m.name == prev_method) {
			restore_idx = i;
		}
	}
	method_option->select(restore_idx);
	_on_method_selected(restore_idx);
}

void PMDoTCodeFlowchartPanel::_rebuild_flowchart_graph() {
	if (!graph_edit) {
		return;
	}

	graph_edit->clear_connections();
	for (int i = graph_edit->get_child_count() - 1; i >= 0; i--) {
		Node *child = graph_edit->get_child(i);
		if (Object::cast_to<GraphElement>(child)) {
			graph_edit->remove_child(child);
			memdelete(child);
		}
	}
	graph_node_lines.clear();

	if (!method_option || current_methods.is_empty()) {
		return;
	}
	int m_idx = method_option->get_selected();
	if (m_idx < 0 || m_idx >= current_methods.size()) {
		return;
	}

	const PMDoTFlowchartParser::MethodInfo &method = current_methods[m_idx];
	PMDoTFlowchartParser::FlowchartGraph cfg = PMDoTFlowchartParser::build_flowchart(current_source, method);

	if (info_label) {
		info_label->set_text(vformat("%d blocos • %d fluxos", cfg.nodes.size(), cfg.edges.size()));
	}

	Vector<StringName> node_names;
	node_names.resize(cfg.nodes.size());

	for (int i = 0; i < cfg.nodes.size(); i++) {
		const PMDoTFlowchartParser::FlowNode &fn = cfg.nodes[i];
		StringName gn_name = StringName(vformat("FlowNode_%d", fn.id));
		node_names.write[i] = gn_name;

		GraphNode *gn = memnew(GraphNode);
		gn->set_name(gn_name);
		gn->set_position_offset(Vector2(fn.col * 310.0f * EDSCALE, fn.row * 145.0f * EDSCALE));
		gn->set_custom_minimum_size(Size2(240.0f * EDSCALE, 0));

		String kind_tag;
		switch (fn.kind) {
			case PMDoTFlowchartParser::FLOW_ENTRY:
				kind_tag = "ENTRY";
				break;
			case PMDoTFlowchartParser::FLOW_BRANCH:
				kind_tag = "BRANCH";
				break;
			case PMDoTFlowchartParser::FLOW_LOOP:
				kind_tag = "LOOP";
				break;
			case PMDoTFlowchartParser::FLOW_CALL:
				kind_tag = "STEP";
				break;
			case PMDoTFlowchartParser::FLOW_RETURN:
				kind_tag = "RETURN";
				break;
		}
		gn->set_title(vformat("%s • %s (L%d)", kind_tag, fn.title, fn.line));
		Color accent = _get_flow_kind_color(fn.kind);
		PMDoTDevToolsUI::style_graph_node(gn, accent);

		// Build slots so output/input port indices align 1:1 with FlowEdge::from_port / to_port.
		if (fn.kind == PMDoTFlowchartParser::FLOW_BRANCH) {
			HBoxContainer *s0 = memnew(HBoxContainer);
			gn->add_child(s0);

			Label *cond_lbl = memnew(Label);
			cond_lbl->set_text(fn.detail.is_empty() ? "(cond)" : fn.detail);
			cond_lbl->set_h_size_flags(SIZE_EXPAND_FILL);
			cond_lbl->set_clip_text(true);
			cond_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::text_primary());
			s0->add_child(cond_lbl);

			Label *true_lbl = memnew(Label);
			true_lbl->set_text("True →");
			true_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::accent_green());
			s0->add_child(true_lbl);

			gn->set_slot(0, true, 0, accent, true, 0, PMDoTThemeTokens::accent_green());

			HBoxContainer *s1 = memnew(HBoxContainer);
			gn->add_child(s1);
			Label *false_lbl = memnew(Label);
			false_lbl->set_text("False →");
			false_lbl->set_h_size_flags(SIZE_EXPAND_FILL);
			false_lbl->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_RIGHT);
			false_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::warning_amber());
			s1->add_child(false_lbl);

			gn->set_slot(1, false, 0, Color(1, 1, 1), true, 0, PMDoTThemeTokens::warning_amber());
		} else if (fn.kind == PMDoTFlowchartParser::FLOW_LOOP) {
			HBoxContainer *s0 = memnew(HBoxContainer);
			gn->add_child(s0);

			Label *hdr_lbl = memnew(Label);
			hdr_lbl->set_text(fn.detail.is_empty() ? "(loop)" : fn.detail);
			hdr_lbl->set_h_size_flags(SIZE_EXPAND_FILL);
			hdr_lbl->set_clip_text(true);
			hdr_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::text_primary());
			s0->add_child(hdr_lbl);

			Label *body_lbl = memnew(Label);
			body_lbl->set_text("Body →");
			body_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::primary_purple_light());
			s0->add_child(body_lbl);

			gn->set_slot(0, true, 0, accent, true, 0, PMDoTThemeTokens::primary_purple());

			HBoxContainer *s1 = memnew(HBoxContainer);
			gn->add_child(s1);
			Label *exit_lbl = memnew(Label);
			exit_lbl->set_text("Exit →");
			exit_lbl->set_h_size_flags(SIZE_EXPAND_FILL);
			exit_lbl->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_RIGHT);
			exit_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::accent_green());
			s1->add_child(exit_lbl);

			gn->set_slot(1, false, 0, Color(1, 1, 1), true, 0, PMDoTThemeTokens::accent_green());
		} else {
			Label *detail_lbl = memnew(Label);
			detail_lbl->set_text(fn.detail.is_empty() ? fn.title : fn.detail);
			detail_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::text_primary());
			gn->add_child(detail_lbl);

			bool enable_left = (fn.kind != PMDoTFlowchartParser::FLOW_ENTRY);
			bool enable_right = (fn.kind != PMDoTFlowchartParser::FLOW_RETURN);
			gn->set_slot(0, enable_left, 0, accent, enable_right, 0, accent);
		}

		graph_edit->add_child(gn);
		graph_node_lines[gn_name] = fn.line;
	}

	for (int i = 0; i < cfg.edges.size(); i++) {
		const PMDoTFlowchartParser::FlowEdge &e = cfg.edges[i];
		if (e.from_id >= 0 && e.from_id < node_names.size() && e.to_id >= 0 && e.to_id < node_names.size()) {
			graph_edit->connect_node(node_names[e.from_id], e.from_port, node_names[e.to_id], e.to_port);
		}
	}

	selected_line = method.start_line;
	_update_open_button_label();
}

void PMDoTCodeFlowchartPanel::_update_open_button_label() {
	if (!open_code_btn) {
		return;
	}
	open_code_btn->set_text(vformat("Abrir Linha L%d no Code ↗", MAX(1, selected_line)));
	open_code_btn->set_disabled(current_script_path.is_empty());
}

void PMDoTCodeFlowchartPanel::_on_script_selected(int p_idx) {
	if (p_idx < 0 || p_idx >= script_paths.size()) {
		return;
	}
	current_script_path = script_paths[p_idx];
	current_source = FileAccess::get_file_as_string(current_script_path);
	selected_line = 1;
	_update_open_button_label();
	_rebuild_method_list();
}

void PMDoTCodeFlowchartPanel::_on_method_selected(int p_idx) {
	if (p_idx >= 0 && p_idx < current_methods.size()) {
		selected_line = current_methods[p_idx].start_line;
	}
	_update_open_button_label();
	_rebuild_flowchart_graph();
}

void PMDoTCodeFlowchartPanel::_on_refresh_pressed() {
	refresh_scripts();
}

void PMDoTCodeFlowchartPanel::_on_open_code_pressed() {
	if (current_script_path.is_empty()) {
		return;
	}

	Ref<Resource> res = ResourceLoader::load(current_script_path);
	if (res.is_valid()) {
		if (EditorNode::get_singleton()) {
			EditorNode::get_singleton()->edit_resource(res);
		}
		if (ScriptEditor::get_singleton()) {
			ScriptEditor::get_singleton()->edit(res, MAX(0, selected_line - 1), 0, true);
		}
		return;
	}

	// Fallback for C++ (.cpp/.h) source files via ScriptEditor TextFile opener.
	if (ScriptEditor::get_singleton()) {
		Ref<Resource> text_res = ScriptEditor::get_singleton()->open_file(current_script_path);
		if (text_res.is_valid()) {
			ScriptEditor::get_singleton()->edit(text_res, MAX(0, selected_line - 1), 0, true);
			if (EditorNode::get_singleton()) {
				EditorNode::get_singleton()->edit_resource(text_res);
			}
		}
	}
}

void PMDoTCodeFlowchartPanel::_on_graph_node_selected(Node *p_graph_node) {
	GraphNode *gn = Object::cast_to<GraphNode>(p_graph_node);
	if (!gn || !graph_node_lines.has(gn->get_name())) {
		return;
	}
	selected_line = graph_node_lines[gn->get_name()];
	_update_open_button_label();
}

void PMDoTCodeFlowchartPanel::_on_filesystem_changed() {
	if (is_visible_in_tree()) {
		refresh_scripts();
	} else {
		initial_loaded = false;
	}
}

PMDoTCodeFlowchartPanel::PMDoTCodeFlowchartPanel() {
	set_h_size_flags(SIZE_EXPAND_FILL);
	set_v_size_flags(SIZE_EXPAND_FILL);
	set_custom_minimum_size(Size2(0, 260 * EDSCALE));

	HBoxContainer *toolbar = memnew(HBoxContainer);
	toolbar->set_h_size_flags(SIZE_EXPAND_FILL);
	add_child(toolbar);

	script_option = memnew(OptionButton);
	script_option->set_custom_minimum_size(Size2(220 * EDSCALE, 0));
	script_option->set_h_size_flags(SIZE_EXPAND_FILL);
	script_option->set_clip_text(true);
	script_option->connect("item_selected", callable_mp(this, &PMDoTCodeFlowchartPanel::_on_script_selected));
	toolbar->add_child(script_option);

	method_option = memnew(OptionButton);
	method_option->set_custom_minimum_size(Size2(200 * EDSCALE, 0));
	method_option->set_h_size_flags(SIZE_EXPAND_FILL);
	method_option->set_clip_text(true);
	method_option->connect("item_selected", callable_mp(this, &PMDoTCodeFlowchartPanel::_on_method_selected));
	toolbar->add_child(method_option);

	refresh_btn = memnew(Button);
	refresh_btn->set_text("↻ Atualizar");
	refresh_btn->connect("pressed", callable_mp(this, &PMDoTCodeFlowchartPanel::_on_refresh_pressed));
	toolbar->add_child(refresh_btn);

	open_code_btn = memnew(Button);
	open_code_btn->set_text("Abrir Linha no Code ↗");
	open_code_btn->add_theme_style_override("normal", PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::purple_bg_hover(), PMDoTThemeTokens::primary_purple(), 6, 1, 8, 4));
	open_code_btn->add_theme_style_override("hover", PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::purple_bg_hover_pressed(), PMDoTThemeTokens::primary_purple_hover(), 6, 1, 8, 4));
	open_code_btn->connect("pressed", callable_mp(this, &PMDoTCodeFlowchartPanel::_on_open_code_pressed));
	toolbar->add_child(open_code_btn);

	info_label = memnew(Label);
	info_label->set_text("0 blocos");
	info_label->add_theme_color_override("font_color", PMDoTThemeTokens::text_muted());
	toolbar->add_child(info_label);

	graph_edit = memnew(GraphEdit);
	graph_edit->set_h_size_flags(SIZE_EXPAND_FILL);
	graph_edit->set_v_size_flags(SIZE_EXPAND_FILL);
	graph_edit->set_right_disconnects(false);
	graph_edit->add_valid_connection_type(0, 0);
	PMDoTDevToolsUI::style_graph_edit(graph_edit);
	graph_edit->connect("node_selected", callable_mp(this, &PMDoTCodeFlowchartPanel::_on_graph_node_selected));
	add_child(graph_edit);

	_update_open_button_label();
}

#endif // TOOLS_ENABLED
