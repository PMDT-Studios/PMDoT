#ifdef TOOLS_ENABLED

#include "devtools_plugin.h"

#include "code_flowchart_panel.h"
#include "git_graph_panel.h"
#include "scene_node_graph_panel.h"

#include "core/input/shortcut.h"
#include "editor/editor_node.h"
#include "editor/gui/editor_bottom_panel.h"

void PMDoTDevToolsPlugin::_bind_methods() {
}

void PMDoTDevToolsPlugin::_cleanup_panels() {
	auto remove_and_free = [this](ObjectID &r_id) {
		if (r_id.is_null()) {
			return;
		}
		Control *ctrl = Object::cast_to<Control>(ObjectDB::get_instance(r_id));
		r_id = ObjectID();
		if (!ctrl) {
			return;
		}
		if (EditorNode::get_singleton() && EditorNode::get_bottom_panel()) {
			remove_control_from_bottom_panel(ctrl);
		}
		if (!ctrl->is_inside_tree()) {
			memdelete(ctrl);
		}
	};

	remove_and_free(git_panel_id);
	remove_and_free(scene_panel_id);
	remove_and_free(flowchart_panel_id);
}

void PMDoTDevToolsPlugin::_notification(int p_what) {
	if (p_what == NOTIFICATION_EXIT_TREE) {
		_cleanup_panels();
	}
}

void PMDoTDevToolsPlugin::edited_scene_changed() {
	if (scene_panel_id.is_valid()) {
		PMDoTSceneNodeGraphPanel *scene_panel = Object::cast_to<PMDoTSceneNodeGraphPanel>(ObjectDB::get_instance(scene_panel_id));
		if (scene_panel) {
			scene_panel->on_edited_scene_changed();
		}
	}
}

PMDoTDevToolsPlugin::PMDoTDevToolsPlugin() {
	PMDoTGitGraphPanel *git_panel = memnew(PMDoTGitGraphPanel);
	git_panel_id = git_panel->get_instance_id();
	add_control_to_bottom_panel(git_panel, TTR("Git Graph"));

	PMDoTSceneNodeGraphPanel *scene_panel = memnew(PMDoTSceneNodeGraphPanel);
	scene_panel_id = scene_panel->get_instance_id();
	add_control_to_bottom_panel(scene_panel, TTR("Nós da Cena"));

	PMDoTCodeFlowchartPanel *flowchart_panel = memnew(PMDoTCodeFlowchartPanel);
	flowchart_panel_id = flowchart_panel->get_instance_id();
	add_control_to_bottom_panel(flowchart_panel, TTR("Fluxograma"));
}

PMDoTDevToolsPlugin::~PMDoTDevToolsPlugin() {
	_cleanup_panels();
}

#endif // TOOLS_ENABLED
