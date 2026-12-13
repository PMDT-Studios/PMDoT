#include "register_types.h"

#ifdef TOOLS_ENABLED
#include "editor/code_flowchart_panel.h"
#include "editor/devtools_plugin.h"
#include "editor/git_graph_panel.h"
#include "editor/plugins/editor_plugin.h"
#include "editor/scene_node_graph_panel.h"
#endif

void initialize_pmdot_devtools_module(ModuleInitializationLevel p_level) {
#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		GDREGISTER_CLASS(PMDoTGitGraphCanvas);
		GDREGISTER_CLASS(PMDoTGitGraphPanel);
		GDREGISTER_CLASS(PMDoTSceneNodeGraphPanel);
		GDREGISTER_CLASS(PMDoTCodeFlowchartPanel);
		GDREGISTER_CLASS(PMDoTDevToolsPlugin);
		EditorPlugins::add_by_type<PMDoTDevToolsPlugin>();
	}
#endif
}

void uninitialize_pmdot_devtools_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		// Panel & plugin lifecycles are managed by EditorNode / EditorBottomPanel.
	}
}
