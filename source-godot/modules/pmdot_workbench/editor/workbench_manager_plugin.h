#ifndef PMDOT_WORKBENCH_MANAGER_PLUGIN_H
#define PMDOT_WORKBENCH_MANAGER_PLUGIN_H

#ifdef TOOLS_ENABLED

#include "core/io/config_file.h"
#include "core/templates/hash_map.h"
#include "core/templates/hash_set.h"
#include "editor/plugins/editor_plugin.h"

class Button;
class EditorFileSystemDirectory;
class HBoxContainer;
class Node;
class PMDoTLiveScenePreviewDock;

class PMDoTWorkbenchPlugin : public EditorPlugin {
	GDCLASS(PMDoTWorkbenchPlugin, EditorPlugin);

public:
	enum SceneDimensionFlags {
		DIM_NONE = 0,
		DIM_2D = 1 << 0,
		DIM_3D = 1 << 1,
	};

	struct AdaptiveVisibilityDecision {
		bool show_2d = true;
		bool show_3d = true;
		bool show_reveal_3d = false;
		bool show_reveal_2d = false;
	};

private:
	PMDoTLiveScenePreviewDock *live_preview_dock = nullptr;

	Ref<ConfigFile> workbench_layouts;
	HashSet<String> initialized_workbenches;
	String current_workbench;
	String last_screen_name;

	struct CachedTscnDim {
		uint64_t mtime = 0;
		int flags = DIM_NONE;
	};

	Button *reveal_dim_button = nullptr;
	bool force_show_2d = false;
	bool force_show_3d = false;
	bool detected_has_2d = false;
	bool detected_has_3d = false;
	bool signals_connected = false;
	bool scan_queued = false;
	mutable HashMap<String, CachedTscnDim> tscn_dim_cache;

	HBoxContainer *_find_main_editor_buttons_hb() const;
	Button *_find_main_screen_button(const String &p_name) const;
	void _ensure_reveal_button(HBoxContainer *p_hb);

	void _connect_signals();
	void _disconnect_signals();

	void _on_filesystem_changed();
	void _on_scene_changed();
	void _on_scene_saved(const String &p_path);
	void _on_reveal_dim_pressed();
	void _on_main_screen_changed(const String &p_screen_name);

	void _queue_adaptive_refresh();
	void _refresh_adaptive_visibility();
	void _scan_node_tree_dimensions(Node *p_node, bool &r_has_2d, bool &r_has_3d) const;
	void _scan_filesystem_dimensions(EditorFileSystemDirectory *p_dir, bool &r_has_2d, bool &r_has_3d, int &r_budget) const;

	static String _screen_to_workbench(const String &p_screen_name);
	void _apply_default_workbench_layout(const String &p_workbench);
	void _safe_open_dock(Control *p_dock, bool p_set_current = true);
	void _safe_close_dock(Control *p_dock);
	void _switch_to_workbench(int p_slot);

protected:
	static void _bind_methods();
	void _notification(int p_what);
	virtual void shortcut_input(const Ref<InputEvent> &p_event) override;

public:
	static int classify_node_class(const StringName &p_class_name);
	static int classify_tscn_header(const String &p_tscn_text);
	static AdaptiveVisibilityDecision resolve_adaptive_visibility(bool p_has_2d, bool p_has_3d, bool p_force_show_2d, bool p_force_show_3d);

	virtual String get_name() const override { return "PMDoTWorkbench"; }
	virtual bool has_main_screen() const override { return false; }

	PMDoTWorkbenchPlugin();
	~PMDoTWorkbenchPlugin();
};

#endif // TOOLS_ENABLED

#endif // PMDOT_WORKBENCH_MANAGER_PLUGIN_H
