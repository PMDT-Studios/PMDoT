#include "register_types.h"

#include <unistd.h>

#ifdef TOOLS_ENABLED
#include "editor/editor_node.h"
#include "editor/plugins/editor_plugin.h"
#include "editor/vscode_editor_dock.h"
#endif

#ifdef LINUXBSD_ENABLED
int pmdot_cef_run_subprocess();
#endif

void initialize_pmdot_vscode_module(ModuleInitializationLevel p_level) {
#ifdef LINUXBSD_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_CORE) {
		int code = pmdot_cef_run_subprocess();
		if (code >= 0) {
			_exit(code);
		}
		return;
	}
#endif

#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		PMREGISTER_INTERNAL_CLASS(VSCodeEditorDock);
		PMREGISTER_INTERNAL_CLASS(PMDoTVSCodeEditorPlugin);
		EditorPlugins::add_by_type<PMDoTVSCodeEditorPlugin>();
	}
#endif
}

void uninitialize_pmdot_vscode_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		// Dock lifecycle is managed by EditorNode tree.
	}
}
