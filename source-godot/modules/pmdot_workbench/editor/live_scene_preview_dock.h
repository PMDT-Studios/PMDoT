#ifndef PMDOT_LIVE_SCENE_PREVIEW_DOCK_H
#define PMDOT_LIVE_SCENE_PREVIEW_DOCK_H

#ifdef TOOLS_ENABLED

#include "core/templates/hash_set.h"
#include "scene/gui/box_container.h"

class Button;
class Label;
class Node;
class PanelContainer;
class StyleBoxFlat;
class TextureRect;

class PMDoTLiveScenePreviewDock : public VBoxContainer {
	GDCLASS(PMDoTLiveScenePreviewDock, VBoxContainer);

private:
	PanelContainer *header_panel = nullptr;
	Label *scene_title_label = nullptr;
	PanelContainer *hot_reload_badge = nullptr;
	Label *hot_reload_label = nullptr;
	Button *jump_2d_button = nullptr;
	Button *play_current_button = nullptr;

	PanelContainer *viewport_frame = nullptr;
	TextureRect *preview_texture_rect = nullptr;
	Label *empty_state_label = nullptr;

	PanelContainer *footer_panel = nullptr;
	Label *root_info_label = nullptr;
	Label *scripts_info_label = nullptr;
	Label *resolution_info_label = nullptr;

	Ref<StyleBoxFlat> badge_idle_style;
	Ref<StyleBoxFlat> badge_active_style;

	double refresh_accumulator = 0.0;
	double hot_reload_flash_remaining = 0.0;
	bool signals_connected = false;
	bool canvas_editor_active = true;
	String last_hot_reload_time;

	void _connect_editor_signals();
	void _disconnect_editor_signals();

	void _on_filesystem_changed();
	void _on_sources_changed(bool p_exist);
	void _on_scene_changed();
	void _on_scene_saved(const String &p_path);

	void _on_jump_2d_pressed();
	void _on_play_current_pressed();

	void _trigger_hot_reload_badge();
	void _update_hot_reload_badge_visual();
	void _bind_scene_viewport_texture();
	void _request_viewport_frame_if_needed();
	void _restore_viewport_when_hidden();

	void _collect_scene_stats(Node *p_node, int &r_node_count, HashSet<String> &r_script_names) const;

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	void set_canvas_editor_active(bool p_active);
	void refresh_preview();

	PMDoTLiveScenePreviewDock();
	~PMDoTLiveScenePreviewDock();
};

#endif // TOOLS_ENABLED

#endif // PMDOT_LIVE_SCENE_PREVIEW_DOCK_H
