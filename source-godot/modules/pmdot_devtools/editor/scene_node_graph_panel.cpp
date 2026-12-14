#ifdef TOOLS_ENABLED

#include "scene_node_graph_panel.h"

#include "devtools_ui_helpers.h"

#include "editor/editor_data.h"
#include "editor/editor_node.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/pmdot_theme_tokens.h"
#include "scene/2d/physics/collision_object_2d.h"
#include "scene/3d/node_3d.h"
#include "scene/gui/button.h"
#include "scene/gui/check_box.h"
#include "scene/gui/control.h"
#include "scene/gui/graph_edit.h"
#include "scene/gui/graph_node.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/panel_container.h"
#include "scene/main/canvas_item.h"
#include "scene/main/timer.h"

void PMDoTSceneNodeGraphPanel::_bind_methods() {
}

void PMDoTSceneNodeGraphPanel::_notification(int p_what) {
	if (p_what == NOTIFICATION_VISIBILITY_CHANGED) {
		if (is_visible_in_tree() && !initial_loaded) {
			initial_loaded = true;
			rebuild_graph();
		}
	}
}

Color PMDoTSceneNodeGraphPanel::_get_node_family_color(Node *p_node) const {
	// Check Control and CollisionObject2D BEFORE CanvasItem/Node2D because both inherit CanvasItem.
	if (Object::cast_to<Control>(p_node)) {
		return PMDoTThemeTokens::semantic_info(); // #38BDF8
	}
	if (Object::cast_to<CollisionObject2D>(p_node)) {
		return PMDoTThemeTokens::warning_amber(); // #F59E0B
	}
	if (Object::cast_to<CanvasItem>(p_node)) {
		return PMDoTThemeTokens::primary_purple(); // #8B5CF6
	}
	if (Object::cast_to<Node3D>(p_node)) {
		return Color::hex(0xEC4899FF); // #EC4899
	}
	return PMDoTThemeTokens::accent_green(); // #10B981
}

void PMDoTSceneNodeGraphPanel::_collect_scene_entries(
		Node *p_node,
		Node *p_parent,
		int p_depth,
		const String &p_filter,
		Vector<TreeNodeEntry> &r_entries,
		HashMap<Node *, int> &r_node_to_idx,
		int &r_signal_count,
		int &r_script_count,
		int &r_hidden_count) const {
	if (!p_node) {
		return;
	}

	TreeNodeEntry entry;
	entry.node = p_node;
	entry.parent = p_parent;
	entry.depth = p_depth;
	entry.graph_name = StringName(vformat("SceneNode_%d_%s", r_entries.size(), String(p_node->get_name()).validate_node_name()));

	entry.script = p_node->get_script();

	// Inspect persistent editor signal connections.
	List<MethodInfo> signals;
	p_node->get_signal_list(&signals);
	bool signal_matches_filter = false;
	for (const MethodInfo &sig : signals) {
		List<Object::Connection> conns;
		p_node->get_signal_connection_list(sig.name, &conns);
		for (const Object::Connection &conn : conns) {
			if ((conn.flags & Object::CONNECT_PERSIST) == 0) {
				continue;
			}
			Node *target = Object::cast_to<Node>(conn.callable.get_object());
			if (!target) {
				continue;
			}
			PersistentSignalEdge se;
			se.from_node = p_node;
			se.to_node = target;
			se.signal_name = sig.name;
			se.method_name = conn.callable.get_method();
			entry.outgoing_signals.push_back(se);

			if (!p_filter.is_empty()) {
				String sname = String(sig.name).to_lower();
				String mname = String(se.method_name).to_lower();
				String tname = String(target->get_name()).to_lower();
				if (sname.contains(p_filter) || mname.contains(p_filter) || tname.contains(p_filter)) {
					signal_matches_filter = true;
				}
			}
		}
	}

	bool matches = p_filter.is_empty();
	if (!matches) {
		String nname = String(p_node->get_name()).to_lower();
		String nclass = p_node->get_class().to_lower();
		String scr_path = entry.script.is_valid() ? entry.script->get_path().to_lower() : String();
		if (nname.contains(p_filter) || nclass.contains(p_filter) || scr_path.contains(p_filter) || signal_matches_filter) {
			matches = true;
		}
	}

	if (matches) {
		if (r_entries.size() < MAX_VISIBLE_GRAPH_NODES) {
			r_signal_count += entry.outgoing_signals.size();
			if (entry.script.is_valid()) {
				r_script_count++;
			}
			int idx = r_entries.size();
			r_entries.push_back(entry);
			r_node_to_idx[p_node] = idx;
		} else {
			r_hidden_count++;
		}
	}

	for (int i = 0; i < p_node->get_child_count(false); i++) {
		Node *child = p_node->get_child(i, false);
		// Include scene nodes & instanced subscene children owned by edited scene.
		if (child->get_owner() != nullptr || p_node == EditorNode::get_singleton()->get_edited_scene()) {
			_collect_scene_entries(child, p_node, p_depth + 1, p_filter, r_entries, r_node_to_idx, r_signal_count, r_script_count, r_hidden_count);
		}
	}
}

float PMDoTSceneNodeGraphPanel::_assign_subtree_y(int p_idx, const Vector<Vector<int>> &p_children, Vector<TreeNodeEntry> &r_entries, float &r_next_leaf_y) const {
	const Vector<int> &kids = p_children[p_idx];
	if (kids.is_empty()) {
		r_entries.write[p_idx].y_units = r_next_leaf_y;
		r_next_leaf_y += 1.0f;
		return r_entries[p_idx].y_units;
	}
	float first_y = 0.0f;
	float last_y = 0.0f;
	for (int i = 0; i < kids.size(); i++) {
		float cy = _assign_subtree_y(kids[i], p_children, r_entries, r_next_leaf_y);
		if (i == 0) {
			first_y = cy;
		}
		last_y = cy;
	}
	r_entries.write[p_idx].y_units = (first_y + last_y) * 0.5f;
	return r_entries[p_idx].y_units;
}

void PMDoTSceneNodeGraphPanel::_apply_cached_node_style(GraphNode *p_gn, const Color &p_accent) {
	if (!p_gn) {
		return;
	}
	const uint32_t key = p_accent.to_rgba32();
	CachedNodeStyles *cached = node_style_cache.getptr(key);
	if (!cached) {
		CachedNodeStyles styles;
		styles.panel.instantiate();
		styles.panel->set_bg_color(PMDoTThemeTokens::bg_card());
		styles.panel->set_border_color(PMDoTThemeTokens::border_hairline());
		styles.panel->set_border_width_all(1);
		styles.panel->set_corner_radius_individual(0, 0, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
		styles.panel->set_content_margin_individual(10 * EDSCALE, 8 * EDSCALE, 10 * EDSCALE, 8 * EDSCALE);

		styles.panel_selected = styles.panel->duplicate();
		styles.panel_selected->set_border_color(p_accent);
		styles.panel_selected->set_border_width_all(2);

		styles.titlebar.instantiate();
		styles.titlebar->set_bg_color(p_accent.lerp(PMDoTThemeTokens::bg_surface(), 0.72f));
		styles.titlebar->set_border_color(p_accent);
		styles.titlebar->set_border_width(SIDE_TOP, 3);
		styles.titlebar->set_border_width(SIDE_LEFT, 1);
		styles.titlebar->set_border_width(SIDE_RIGHT, 1);
		styles.titlebar->set_border_width(SIDE_BOTTOM, 1);
		styles.titlebar->set_corner_radius_individual(PMDoTThemeTokens::DEFAULT_CORNER_RADIUS, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS, 0, 0);
		styles.titlebar->set_content_margin_individual(10 * EDSCALE, 5 * EDSCALE, 10 * EDSCALE, 5 * EDSCALE);

		styles.titlebar_selected = styles.titlebar->duplicate();
		styles.titlebar_selected->set_bg_color(p_accent.lerp(PMDoTThemeTokens::bg_selected(), 0.55f));
		styles.titlebar_selected->set_border_width(SIDE_LEFT, 2);
		styles.titlebar_selected->set_border_width(SIDE_RIGHT, 2);

		node_style_cache[key] = styles;
		cached = node_style_cache.getptr(key);
	}

	p_gn->add_theme_style_override("panel", cached->panel);
	p_gn->add_theme_style_override("panel_selected", cached->panel_selected);
	p_gn->add_theme_style_override("titlebar", cached->titlebar);
	p_gn->add_theme_style_override("titlebar_selected", cached->titlebar_selected);
	p_gn->add_theme_constant_override("separation", int(4 * EDSCALE));
}

GraphNode *PMDoTSceneNodeGraphPanel::_create_scene_graph_node(const TreeNodeEntry &p_entry, Node *p_root, bool p_show_scripts) {
	GraphNode *gn = memnew(GraphNode);
	gn->set_name(p_entry.graph_name);
	gn->set_title(p_entry.node->get_name());
	gn->set_position_offset(Vector2(p_entry.depth * 280.0f * EDSCALE, p_entry.y_units * 130.0f * EDSCALE));
	gn->set_custom_minimum_size(Size2(220.0f * EDSCALE, 0));

	_apply_cached_node_style(gn, _get_node_family_color(p_entry.node));

	VBoxContainer *slot0_box = memnew(VBoxContainer);
	gn->add_child(slot0_box);

	Label *cls_lbl = memnew(Label);
	cls_lbl->set_text(p_entry.node->get_class());
	cls_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::text_secondary());
	slot0_box->add_child(cls_lbl);

	if (!p_entry.node->get_scene_file_path().is_empty() && p_entry.node != p_root) {
		Label *sub_lbl = memnew(Label);
		sub_lbl->set_text("⬡ " + p_entry.node->get_scene_file_path().get_file());
		sub_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::semantic_info());
		slot0_box->add_child(sub_lbl);
	}
	gn->set_slot(0, true, 0, PMDoTThemeTokens::primary_purple_light(), true, 0, PMDoTThemeTokens::primary_purple_light());

	HBoxContainer *slot1_box = memnew(HBoxContainer);
	slot1_box->set_h_size_flags(SIZE_EXPAND_FILL);
	gn->add_child(slot1_box);

	if (p_show_scripts && p_entry.script.is_valid()) {
		if (script_btn_normal_style.is_null()) {
			script_btn_normal_style = PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::purple_bg_hover(), PMDoTThemeTokens::primary_purple(), 4, 1, 6, 3);
			script_btn_hover_style = PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::purple_bg_hover_pressed(), PMDoTThemeTokens::primary_purple_hover(), 4, 1, 6, 3);
		}
		Button *scr_btn = memnew(Button);
		String scr_name = p_entry.script->get_path().is_empty() ? "Script (embutido)" : p_entry.script->get_path().get_file();
		scr_btn->set_text("📜 " + scr_name);
		scr_btn->set_h_size_flags(SIZE_EXPAND_FILL);
		scr_btn->set_tooltip_text("Abrir script no Code: " + p_entry.script->get_path());
		scr_btn->add_theme_style_override("normal", script_btn_normal_style);
		scr_btn->add_theme_style_override("hover", script_btn_hover_style);
		scr_btn->connect("pressed", callable_mp(this, &PMDoTSceneNodeGraphPanel::_on_script_button_pressed).bind(p_entry.script));
		slot1_box->add_child(scr_btn);
	} else {
		Label *sig_lbl = memnew(Label);
		if (p_entry.outgoing_signals.size() > 0) {
			sig_lbl->set_text(vformat("⚡ %d sinais", p_entry.outgoing_signals.size()));
			sig_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::warning_amber());
		} else {
			sig_lbl->set_text("Sinais");
			sig_lbl->add_theme_color_override("font_color", PMDoTThemeTokens::text_muted());
		}
		slot1_box->add_child(sig_lbl);
	}

	gn->set_slot(1, true, 1, PMDoTThemeTokens::accent_green(), true, 1, PMDoTThemeTokens::warning_amber());
	return gn;
}

void PMDoTSceneNodeGraphPanel::rebuild_graph() {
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
	graph_to_scene_node.clear();

	Node *root = (EditorNode::get_singleton() && EditorNode::get_editor_data().get_edited_scene() >= 0) ? EditorNode::get_singleton()->get_edited_scene() : nullptr;
	if (!root) {
		if (stats_label) {
			stats_label->set_text("Nenhuma cena aberta");
		}
		return;
	}

	String filter = filter_edit ? filter_edit->get_text().strip_edges().to_lower() : String();
	bool show_hierarchy = !hierarchy_toggle || hierarchy_toggle->is_pressed();
	bool show_signals = !signals_toggle || signals_toggle->is_pressed();
	bool show_scripts = !scripts_toggle || scripts_toggle->is_pressed();

	Vector<TreeNodeEntry> entries;
	HashMap<Node *, int> node_to_idx;
	int signal_count = 0;
	int script_count = 0;
	int hidden_count = 0;
	_collect_scene_entries(root, nullptr, 0, filter, entries, node_to_idx, signal_count, script_count, hidden_count);

	if (stats_label) {
		String stats = vformat("%d nós • %d sinais • %d scripts", entries.size(), signal_count, script_count);
		if (hidden_count > 0) {
			stats += vformat(" (+%d ocultos)", hidden_count);
		}
		stats_label->set_text(stats);
	}

	if (entries.is_empty()) {
		return;
	}

	// Build parent -> visible children adjacency for clean non-overlapping tree layout.
	Vector<Vector<int>> children_map;
	children_map.resize(entries.size());
	Vector<int> roots;
	for (int i = 0; i < entries.size(); i++) {
		Node *p = entries[i].parent;
		if (p && node_to_idx.has(p)) {
			children_map.write[node_to_idx[p]].push_back(i);
		} else {
			roots.push_back(i);
		}
	}

	float next_leaf_y = 0.0f;
	for (int i = 0; i < roots.size(); i++) {
		_assign_subtree_y(roots[i], children_map, entries, next_leaf_y);
	}

	for (int i = 0; i < entries.size(); i++) {
		const TreeNodeEntry &e = entries[i];
		GraphNode *gn = _create_scene_graph_node(e, root, show_scripts);
		graph_edit->add_child(gn);
		graph_to_scene_node[e.graph_name] = e.node->get_instance_id();
	}

	// Wire Hierarchy (port 0) and Persistent Signals (port 1).
	for (int i = 0; i < entries.size(); i++) {
		const TreeNodeEntry &e = entries[i];
		if (show_hierarchy && e.parent && node_to_idx.has(e.parent)) {
			const TreeNodeEntry &parent_entry = entries[node_to_idx[e.parent]];
			graph_edit->connect_node(parent_entry.graph_name, 0, e.graph_name, 0);
		}
		if (show_signals) {
			for (int s = 0; s < e.outgoing_signals.size(); s++) {
				const PersistentSignalEdge &se = e.outgoing_signals[s];
				if (node_to_idx.has(se.to_node)) {
					const TreeNodeEntry &target_entry = entries[node_to_idx[se.to_node]];
					graph_edit->connect_node(e.graph_name, 1, target_entry.graph_name, 1);
				}
			}
		}
	}
}

void PMDoTSceneNodeGraphPanel::on_edited_scene_changed() {
	if (is_visible_in_tree()) {
		rebuild_graph();
	} else {
		initial_loaded = false;
	}
}

void PMDoTSceneNodeGraphPanel::_on_refresh_pressed() {
	rebuild_graph();
}

void PMDoTSceneNodeGraphPanel::_on_filter_changed(const String &p_text) {
	(void)p_text;
	if (filter_debounce_timer) {
		filter_debounce_timer->start(0.18);
	} else {
		rebuild_graph();
	}
}

void PMDoTSceneNodeGraphPanel::_on_toggle_changed(bool p_pressed) {
	(void)p_pressed;
	rebuild_graph();
}

void PMDoTSceneNodeGraphPanel::_on_graph_node_selected(Node *p_graph_node) {
	GraphNode *gn = Object::cast_to<GraphNode>(p_graph_node);
	if (!gn || !graph_to_scene_node.has(gn->get_name())) {
		return;
	}
	ObjectID id = graph_to_scene_node[gn->get_name()];
	Node *scene_node = Object::cast_to<Node>(ObjectDB::get_instance(id));
	if (!scene_node || !scene_node->is_inside_tree() || !EditorNode::get_singleton()) {
		return;
	}

	EditorSelection *sel = EditorNode::get_singleton()->get_editor_selection();
	if (sel) {
		sel->clear();
		sel->add_node(scene_node);
	}
	EditorNode::get_singleton()->edit_node(scene_node);
}

void PMDoTSceneNodeGraphPanel::_on_script_button_pressed(const Ref<Script> &p_script) {
	if (p_script.is_valid() && EditorNode::get_singleton()) {
		EditorNode::get_singleton()->edit_resource(p_script);
	}
}

PMDoTSceneNodeGraphPanel::PMDoTSceneNodeGraphPanel() {
	set_h_size_flags(SIZE_EXPAND_FILL);
	set_v_size_flags(SIZE_EXPAND_FILL);
	set_custom_minimum_size(Size2(0, 260 * EDSCALE));

	HBoxContainer *toolbar = memnew(HBoxContainer);
	toolbar->set_h_size_flags(SIZE_EXPAND_FILL);
	add_child(toolbar);

	refresh_btn = memnew(Button);
	refresh_btn->set_text("↻ Atualizar da Cena Ativa");
	refresh_btn->connect("pressed", callable_mp(this, &PMDoTSceneNodeGraphPanel::_on_refresh_pressed));
	toolbar->add_child(refresh_btn);

	filter_edit = memnew(LineEdit);
	filter_edit->set_placeholder("Filtrar nós ou sinais...");
	filter_edit->set_h_size_flags(SIZE_EXPAND_FILL);
	filter_edit->set_clear_button_enabled(true);
	filter_edit->connect("text_changed", callable_mp(this, &PMDoTSceneNodeGraphPanel::_on_filter_changed));
	toolbar->add_child(filter_edit);

	hierarchy_toggle = memnew(CheckBox);
	hierarchy_toggle->set_text("Hierarquia");
	hierarchy_toggle->set_pressed(true);
	hierarchy_toggle->connect("toggled", callable_mp(this, &PMDoTSceneNodeGraphPanel::_on_toggle_changed));
	toolbar->add_child(hierarchy_toggle);

	signals_toggle = memnew(CheckBox);
	signals_toggle->set_text("Sinais");
	signals_toggle->set_pressed(true);
	signals_toggle->connect("toggled", callable_mp(this, &PMDoTSceneNodeGraphPanel::_on_toggle_changed));
	toolbar->add_child(signals_toggle);

	scripts_toggle = memnew(CheckBox);
	scripts_toggle->set_text("Scripts");
	scripts_toggle->set_pressed(true);
	scripts_toggle->connect("toggled", callable_mp(this, &PMDoTSceneNodeGraphPanel::_on_toggle_changed));
	toolbar->add_child(scripts_toggle);

	PanelContainer *stats_pill = memnew(PanelContainer);
	stats_pill->add_theme_style_override("panel", PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::bg_card(), PMDoTThemeTokens::border_hairline(), 6, 1, 8, 3));
	toolbar->add_child(stats_pill);

	stats_label = memnew(Label);
	stats_label->set_text("0 nós • 0 sinais • 0 scripts");
	stats_label->add_theme_color_override("font_color", PMDoTThemeTokens::text_secondary());
	stats_pill->add_child(stats_label);

	graph_edit = memnew(GraphEdit);
	graph_edit->set_h_size_flags(SIZE_EXPAND_FILL);
	graph_edit->set_v_size_flags(SIZE_EXPAND_FILL);
	graph_edit->set_right_disconnects(false);
	graph_edit->add_valid_connection_type(0, 0);
	graph_edit->add_valid_connection_type(1, 1);
	PMDoTDevToolsUI::style_graph_edit(graph_edit);
	graph_edit->connect("node_selected", callable_mp(this, &PMDoTSceneNodeGraphPanel::_on_graph_node_selected));
	add_child(graph_edit);

	filter_debounce_timer = memnew(Timer);
	filter_debounce_timer->set_one_shot(true);
	filter_debounce_timer->set_wait_time(0.18);
	filter_debounce_timer->connect("timeout", callable_mp(this, &PMDoTSceneNodeGraphPanel::rebuild_graph));
	add_child(filter_debounce_timer);
}

#endif // TOOLS_ENABLED
