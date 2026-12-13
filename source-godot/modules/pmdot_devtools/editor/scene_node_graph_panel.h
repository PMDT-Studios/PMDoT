#ifndef PMDOT_DEVTOOLS_SCENE_NODE_GRAPH_PANEL_H
#define PMDOT_DEVTOOLS_SCENE_NODE_GRAPH_PANEL_H

#ifdef TOOLS_ENABLED

#include "core/object/script_language.h"
#include "core/templates/hash_map.h"
#include "scene/gui/box_container.h"
#include "scene/resources/style_box_flat.h"

class Button;
class CheckBox;
class GraphEdit;
class GraphNode;
class Label;
class LineEdit;
class Node;
class Timer;

class PMDoTSceneNodeGraphPanel : public VBoxContainer {
	GDCLASS(PMDoTSceneNodeGraphPanel, VBoxContainer);

	struct PersistentSignalEdge {
		Node *from_node = nullptr;
		Node *to_node = nullptr;
		StringName signal_name;
		StringName method_name;
	};

	struct TreeNodeEntry {
		Node *node = nullptr;
		Node *parent = nullptr;
		StringName graph_name;
		int depth = 0;
		float y_units = 0.0f;
		Vector<PersistentSignalEdge> outgoing_signals;
		Ref<Script> script;
	};

	struct CachedNodeStyles {
		Ref<StyleBoxFlat> panel;
		Ref<StyleBoxFlat> panel_selected;
		Ref<StyleBoxFlat> titlebar;
		Ref<StyleBoxFlat> titlebar_selected;
	};

	static constexpr int MAX_VISIBLE_GRAPH_NODES = 300;

	Button *refresh_btn = nullptr;
	LineEdit *filter_edit = nullptr;
	CheckBox *hierarchy_toggle = nullptr;
	CheckBox *signals_toggle = nullptr;
	CheckBox *scripts_toggle = nullptr;
	Label *stats_label = nullptr;
	GraphEdit *graph_edit = nullptr;
	Timer *filter_debounce_timer = nullptr;

	HashMap<StringName, ObjectID> graph_to_scene_node;
	HashMap<uint32_t, CachedNodeStyles> node_style_cache;
	Ref<StyleBoxFlat> script_btn_normal_style;
	Ref<StyleBoxFlat> script_btn_hover_style;
	bool initial_loaded = false;

	Color _get_node_family_color(Node *p_node) const;
	void _apply_cached_node_style(GraphNode *p_gn, const Color &p_accent);
	GraphNode *_create_scene_graph_node(const TreeNodeEntry &p_entry, Node *p_root, bool p_show_scripts);
	void _collect_scene_entries(Node *p_node, Node *p_parent, int p_depth, const String &p_filter, Vector<TreeNodeEntry> &r_entries, HashMap<Node *, int> &r_node_to_idx, int &r_signal_count, int &r_script_count, int &r_hidden_count) const;
	float _assign_subtree_y(int p_idx, const Vector<Vector<int>> &p_children, Vector<TreeNodeEntry> &r_entries, float &r_next_leaf_y) const;

	void _on_refresh_pressed();
	void _on_filter_changed(const String &p_text);
	void _on_toggle_changed(bool p_pressed);
	void _on_graph_node_selected(Node *p_graph_node);
	void _on_script_button_pressed(const Ref<Script> &p_script);

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void rebuild_graph();
	void on_edited_scene_changed();

	PMDoTSceneNodeGraphPanel();
};

#endif // TOOLS_ENABLED

#endif // PMDOT_DEVTOOLS_SCENE_NODE_GRAPH_PANEL_H
