#ifndef PMDOT_DEVTOOLS_CODE_FLOWCHART_PANEL_H
#define PMDOT_DEVTOOLS_CODE_FLOWCHART_PANEL_H

#ifdef TOOLS_ENABLED

#include "../devtools_flowchart_parser.h"
#include "core/templates/hash_map.h"
#include "scene/gui/box_container.h"

class Button;
class EditorFileSystemDirectory;
class GraphEdit;
class Label;
class OptionButton;

class PMDoTCodeFlowchartPanel : public VBoxContainer {
	GDCLASS(PMDoTCodeFlowchartPanel, VBoxContainer);

	OptionButton *script_option = nullptr;
	OptionButton *method_option = nullptr;
	Button *refresh_btn = nullptr;
	Button *open_code_btn = nullptr;
	Label *info_label = nullptr;
	GraphEdit *graph_edit = nullptr;

	Vector<String> script_paths;
	Vector<PMDoTFlowchartParser::MethodInfo> current_methods;
	String current_source;
	String current_script_path;
	int selected_line = 1;
	HashMap<StringName, int> graph_node_lines;
	bool initial_loaded = false;
	bool fs_signal_connected = false;

	void _collect_scripts_recursive(EditorFileSystemDirectory *p_dir, Vector<String> &r_paths) const;
	void _scan_dir_scripts_recursive(const String &p_dir, Vector<String> &r_paths, int p_depth = 0) const;
	Color _get_flow_kind_color(PMDoTFlowchartParser::FlowNodeKind p_kind) const;
	void _rebuild_method_list();
	void _rebuild_flowchart_graph();
	void _update_open_button_label();

	void _on_script_selected(int p_idx);
	void _on_method_selected(int p_idx);
	void _on_refresh_pressed();
	void _on_open_code_pressed();
	void _on_graph_node_selected(Node *p_graph_node);
	void _on_filesystem_changed();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void refresh_scripts();

	PMDoTCodeFlowchartPanel();
};

#endif // TOOLS_ENABLED

#endif // PMDOT_DEVTOOLS_CODE_FLOWCHART_PANEL_H
