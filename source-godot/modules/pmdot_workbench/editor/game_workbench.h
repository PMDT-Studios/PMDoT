#ifndef PMDOT_GAME_WORKBENCH_H
#define PMDOT_GAME_WORKBENCH_H

#ifdef TOOLS_ENABLED

#include "editor/plugins/editor_plugin.h"
#include "scene/gui/box_container.h"

class AspectRatioContainer;
class Button;
class Label;
class PanelContainer;
class StyleBoxFlat;
class TextureRect;

class PMDoTTelemetryChart : public Control {
	GDCLASS(PMDoTTelemetryChart, Control);

public:
	static constexpr int MAX_SAMPLES = 60;

private:
	Vector<float> fps_samples;
	Vector<float> frame_ms_samples;

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	void push_sample(float p_fps, float p_frame_ms);
	void clear_samples();
	int get_sample_count() const { return fps_samples.size(); }

	PMDoTTelemetryChart();
};

class PMDoTGameWorkbench : public VBoxContainer {
	GDCLASS(PMDoTGameWorkbench, VBoxContainer);

public:
	struct PixelPreset {
		String id;
		String label;
		int base_width = 320;
		int base_height = 180;
		int integer_scale = 4;
	};

	struct PresetMetrics {
		int base_width = 0;
		int base_height = 0;
		int integer_scale = 1;
		int window_width = 0;
		int window_height = 0;
		float aspect_ratio = 1.0f;
	};

private:
	// Card 1: Runtime & QA Execution Bar
	Button *btn_play_project = nullptr;
	Button *btn_play_current = nullptr;
	Button *btn_pause = nullptr;
	Button *btn_stop = nullptr;
	PanelContainer *status_pill = nullptr;
	Label *status_pill_label = nullptr;
	Label *running_scene_label = nullptr;

	Ref<StyleBoxFlat> pill_running_style;
	Ref<StyleBoxFlat> pill_paused_style;
	Ref<StyleBoxFlat> pill_stopped_style;

	// Card 2: Pixel Art Scale & Resolution Simulator
	Vector<PixelPreset> presets;
	Vector<Button *> preset_buttons;
	int selected_preset_index = 2; // Default px320 (320x180 • 4x)
	Ref<StyleBoxFlat> preset_active_style;
	Ref<StyleBoxFlat> preset_inactive_style;

	AspectRatioContainer *preview_aspect_container = nullptr;
	TextureRect *preview_texture_rect = nullptr;
	Label *preview_empty_label = nullptr;
	Label *simulator_details_label = nullptr;
	Label *project_settings_status_label = nullptr;
	Button *btn_apply_project_settings = nullptr;

	// Card 3: Real-time Telemetry & Performance
	PMDoTTelemetryChart *telemetry_chart = nullptr;
	Label *metric_fps_val = nullptr;
	Label *metric_frametime_val = nullptr;
	Label *metric_ram_val = nullptr;
	Label *metric_objects_val = nullptr;
	Label *metric_draw_calls_val = nullptr;
	Label *metric_primitives_val = nullptr;
	Label *metric_orphans_val = nullptr;

	double telemetry_accumulator = 0.0;
	int last_exec_state = -1;
	bool last_pause_disabled = false;
	String last_playing_scene;

	void _build_ui();
	void _build_execution_card(VBoxContainer *p_root);
	void _build_simulator_card(VBoxContainer *p_root);
	void _build_telemetry_card(VBoxContainer *p_root);
	Label *_create_metric_card(Control *p_parent, const String &p_title, const Color &p_accent);

	void _on_play_project_pressed();
	void _on_play_current_pressed();
	void _on_pause_pressed();
	void _on_stop_pressed();

	void _on_preset_selected(int p_index);
	void _on_apply_project_settings_pressed();

	void _refresh_execution_state();
	void _refresh_simulator_preview();
	void _sample_telemetry();

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	static Vector<PixelPreset> get_default_presets();
	static PresetMetrics compute_preset_metrics(int p_base_w, int p_base_h, int p_scale);

	PMDoTGameWorkbench();
	~PMDoTGameWorkbench();
};

class PMDoTGameWorkbenchPlugin : public EditorPlugin {
	GDCLASS(PMDoTGameWorkbenchPlugin, EditorPlugin);

private:
	PMDoTGameWorkbench *game_workbench = nullptr;

protected:
	static void _bind_methods();

public:
	virtual String get_name() const override { return "Game"; }
	virtual const Ref<Texture2D> get_icon() const override;
	virtual bool has_main_screen() const override { return true; }
	virtual void make_visible(bool p_visible) override;
	virtual void edit(Object *p_object) override {}
	virtual bool handles(Object *p_object) const override { return false; }

	PMDoTGameWorkbenchPlugin();
	~PMDoTGameWorkbenchPlugin();
};

#endif // TOOLS_ENABLED

#endif // PMDOT_GAME_WORKBENCH_H
