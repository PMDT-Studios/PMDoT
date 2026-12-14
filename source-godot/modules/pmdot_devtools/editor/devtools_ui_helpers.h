#ifndef PMDOT_DEVTOOLS_UI_HELPERS_H
#define PMDOT_DEVTOOLS_UI_HELPERS_H

#ifdef TOOLS_ENABLED

#include "core/object/message_queue.h"
#include "core/object/worker_thread_pool.h"
#include "core/os/memory.h"
#include "core/variant/callable.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/pmdot_theme_tokens.h"
#include "scene/gui/graph_edit.h"
#include "scene/gui/graph_node.h"
#include "scene/resources/style_box_flat.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>

namespace PMDoTDevToolsUI {

class MainThreadLambdaCallable : public CallableCustom {
	std::function<void()> fn;

	static bool _compare_equal(const CallableCustom *p_a, const CallableCustom *p_b) {
		return p_a == p_b;
	}

	static bool _compare_less(const CallableCustom *p_a, const CallableCustom *p_b) {
		return p_a < p_b;
	}

public:
	explicit MainThreadLambdaCallable(std::function<void()> p_fn) : fn(std::move(p_fn)) {}

	virtual uint32_t hash() const override {
		return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(this) & 0xFFFFFFFFu);
	}

	virtual String get_as_text() const override {
		return "PMDoTDevToolsMainThreadTask";
	}

	virtual CompareEqualFunc get_compare_equal_func() const override {
		return &_compare_equal;
	}

	virtual CompareLessFunc get_compare_less_func() const override {
		return &_compare_less;
	}

	virtual bool is_valid() const override {
		return true;
	}

	virtual ObjectID get_object() const override {
		return ObjectID();
	}

	virtual void call(const Variant **p_arguments, int p_argcount, Variant &r_return_value, Callable::CallError &r_call_error) const override {
		r_call_error.error = Callable::CallError::CALL_OK;
		r_return_value = Variant();
		if (fn) {
			fn();
		}
	}
};

struct WorkerTaskPayload {
	std::function<void()> work;
};

inline void _worker_task_entry(void *p_userdata) {
	WorkerTaskPayload *payload = static_cast<WorkerTaskPayload *>(p_userdata);
	if (payload->work) {
		payload->work();
	}
	memdelete(payload);
}

inline void post_to_main_thread(std::function<void()> p_fn) {
	CallQueue *mq = MessageQueue::get_main_singleton();
	if (mq && p_fn) {
		mq->push_callable(Callable(memnew(MainThreadLambdaCallable(std::move(p_fn)))));
	}
}

inline void run_async(std::function<void()> p_work, const String &p_description = String()) {
	WorkerThreadPool *pool = WorkerThreadPool::get_singleton();
	if (pool) {
		WorkerTaskPayload *payload = memnew(WorkerTaskPayload{ std::move(p_work) });
		pool->add_native_task(&_worker_task_entry, payload, false, p_description);
	} else if (p_work) {
		p_work();
	}
}

inline Ref<StyleBoxFlat> make_flat_style(const Color &p_bg, const Color &p_border, int p_radius = PMDoTThemeTokens::DEFAULT_CORNER_RADIUS, int p_border_width = PMDoTThemeTokens::DEFAULT_BORDER_WIDTH, int p_pad_h = 8, int p_pad_v = 5) {
	Ref<StyleBoxFlat> sb;
	sb.instantiate();
	sb->set_bg_color(p_bg);
	sb->set_border_color(p_border);
	sb->set_border_width_all(p_border_width);
	sb->set_corner_radius_all(p_radius);
	sb->set_content_margin_individual(p_pad_h * EDSCALE, p_pad_v * EDSCALE, p_pad_h * EDSCALE, p_pad_v * EDSCALE);
	return sb;
}

inline void style_graph_edit(GraphEdit *p_ge) {
	if (!p_ge) {
		return;
	}
	Ref<StyleBoxFlat> bg_sb = make_flat_style(PMDoTThemeTokens::bg_base(), PMDoTThemeTokens::border_hairline(), 4, 1, 0, 0);
	p_ge->add_theme_style_override("panel", bg_sb);
	p_ge->add_theme_color_override("grid_major", PMDoTThemeTokens::border_hairline());
	p_ge->add_theme_color_override("grid_minor", Color(PMDoTThemeTokens::border_hairline(), 0.45f));
	p_ge->add_theme_color_override("selection_fill", PMDoTThemeTokens::purple_selection());
	p_ge->add_theme_color_override("selection_stroke", PMDoTThemeTokens::primary_purple());
	p_ge->set_minimap_enabled(true);
	p_ge->set_show_grid(true);
	p_ge->set_connection_lines_antialiased(true);
	p_ge->set_connection_lines_curvature(0.55f);
	p_ge->set_connection_lines_thickness(2.5f * EDSCALE);
}

inline void style_graph_node(GraphNode *p_gn, const Color &p_accent) {
	if (!p_gn) {
		return;
	}
	Ref<StyleBoxFlat> panel_sb;
	panel_sb.instantiate();
	panel_sb->set_bg_color(PMDoTThemeTokens::bg_card());
	panel_sb->set_border_color(PMDoTThemeTokens::border_hairline());
	panel_sb->set_border_width_all(1);
	panel_sb->set_corner_radius_individual(0, 0, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
	panel_sb->set_content_margin_individual(10 * EDSCALE, 8 * EDSCALE, 10 * EDSCALE, 8 * EDSCALE);

	Ref<StyleBoxFlat> panel_sel_sb = panel_sb->duplicate();
	panel_sel_sb->set_border_color(p_accent);
	panel_sel_sb->set_border_width_all(2);

	Color title_bg = p_accent.lerp(PMDoTThemeTokens::bg_surface(), 0.72f);
	Ref<StyleBoxFlat> title_sb;
	title_sb.instantiate();
	title_sb->set_bg_color(title_bg);
	title_sb->set_border_color(p_accent);
	title_sb->set_border_width(SIDE_TOP, 3);
	title_sb->set_border_width(SIDE_LEFT, 1);
	title_sb->set_border_width(SIDE_RIGHT, 1);
	title_sb->set_border_width(SIDE_BOTTOM, 1);
	title_sb->set_corner_radius_individual(PMDoTThemeTokens::DEFAULT_CORNER_RADIUS, PMDoTThemeTokens::DEFAULT_CORNER_RADIUS, 0, 0);
	title_sb->set_content_margin_individual(10 * EDSCALE, 5 * EDSCALE, 10 * EDSCALE, 5 * EDSCALE);

	Ref<StyleBoxFlat> title_sel_sb = title_sb->duplicate();
	title_sel_sb->set_bg_color(p_accent.lerp(PMDoTThemeTokens::bg_selected(), 0.55f));
	title_sel_sb->set_border_width(SIDE_LEFT, 2);
	title_sel_sb->set_border_width(SIDE_RIGHT, 2);

	p_gn->add_theme_style_override("panel", panel_sb);
	p_gn->add_theme_style_override("panel_selected", panel_sel_sb);
	p_gn->add_theme_style_override("titlebar", title_sb);
	p_gn->add_theme_style_override("titlebar_selected", title_sel_sb);
	p_gn->add_theme_constant_override("separation", int(4 * EDSCALE));
}

inline Color lane_color_for_index(int p_idx) {
	static const Color COLORS[5] = {
		PMDoTThemeTokens::primary_purple(), // #8B5CF6
		PMDoTThemeTokens::accent_green(),   // #10B981
		PMDoTThemeTokens::semantic_info(),  // #38BDF8
		PMDoTThemeTokens::warning_amber(),  // #F59E0B
		Color::hex(0xEC4899FF),             // #EC4899 Pink
	};
	int safe = ((p_idx % 5) + 5) % 5;
	return COLORS[safe];
}

} // namespace PMDoTDevToolsUI

#endif // TOOLS_ENABLED

#endif // PMDOT_DEVTOOLS_UI_HELPERS_H
