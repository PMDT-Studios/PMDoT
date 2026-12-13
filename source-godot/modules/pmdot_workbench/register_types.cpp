#include "register_types.h"

#ifdef TOOLS_ENABLED
#include "core/object/class_db.h"
#include "editor/editor_node.h"
#include "editor/game_workbench.h"
#include "editor/live_scene_preview_dock.h"
#include "editor/plugins/editor_plugin.h"
#include "editor/workbench_manager_plugin.h"
#endif // TOOLS_ENABLED

void initialize_pmdot_workbench_module(ModuleInitializationLevel p_level) {
#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		PMREGISTER_INTERNAL_CLASS(PMDoTLiveScenePreviewDock);
		PMREGISTER_INTERNAL_CLASS(PMDoTTelemetryChart);
		PMREGISTER_INTERNAL_CLASS(PMDoTGameWorkbench);
		PMREGISTER_INTERNAL_CLASS(PMDoTGameWorkbenchPlugin);
		PMREGISTER_INTERNAL_CLASS(PMDoTWorkbenchPlugin);

		EditorPlugins::add_by_type<PMDoTGameWorkbenchPlugin>();
		EditorPlugins::add_by_type<PMDoTWorkbenchPlugin>();
	}
#endif // TOOLS_ENABLED
}

void uninitialize_pmdot_workbench_module(ModuleInitializationLevel p_level) {
#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		// Plugin and dock lifecycles are managed by EditorNode.
	}
#endif // TOOLS_ENABLED
}
