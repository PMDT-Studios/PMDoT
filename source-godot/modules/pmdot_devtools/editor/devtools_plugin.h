#ifndef PMDOT_DEVTOOLS_PLUGIN_H
#define PMDOT_DEVTOOLS_PLUGIN_H

#ifdef TOOLS_ENABLED

#include "editor/plugins/editor_plugin.h"

class PMDoTCodeFlowchartPanel;
class PMDoTGitGraphPanel;
class PMDoTSceneNodeGraphPanel;

class PMDoTDevToolsPlugin : public EditorPlugin {
	GDCLASS(PMDoTDevToolsPlugin, EditorPlugin);

	ObjectID git_panel_id;
	ObjectID scene_panel_id;
	ObjectID flowchart_panel_id;

	void _cleanup_panels();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	virtual String get_name() const override { return "PMDoTDevTools"; }
	virtual void edited_scene_changed() override;

	PMDoTDevToolsPlugin();
	~PMDoTDevToolsPlugin();
};

#endif // TOOLS_ENABLED

#endif // PMDOT_DEVTOOLS_PLUGIN_H
