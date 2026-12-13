#include "register_types.h"

#include "core/object/class_db.h"
#include "pmdot_pixel_pipeline.h"
#include "editor/pixel_art_presets.h"
#include "editor/aseprite_workspace.h"

#ifdef TOOLS_ENABLED
#include "editor/editor_node.h"
#include "editor/plugins/editor_plugin.h"
#endif

void initialize_pmdot_aseprite_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_SCENE) {
		PMREGISTER_CLASS(PMDoTPixelPipeline);
		PMREGISTER_CLASS(PMDoTPixelArtPresets);
	}

#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		PMREGISTER_INTERNAL_CLASS(EditorAsepriteWorkspace);
		PMREGISTER_INTERNAL_CLASS(AsepriteEditorPlugin);
		EditorPlugins::add_by_type<AsepriteEditorPlugin>();
	}
#endif
}

void uninitialize_pmdot_aseprite_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_SCENE) {
		// Clean up scene level resources if needed
	}
}
