#ifndef PMDOT_DEVTOOLS_GIT_GRAPH_PANEL_H
#define PMDOT_DEVTOOLS_GIT_GRAPH_PANEL_H

#ifdef TOOLS_ENABLED

#include "../devtools_git_lanes.h"
#include "scene/gui/split_container.h"

#include <atomic>
#include <memory>

class Button;
class CheckBox;
class Label;
class LineEdit;
class OptionButton;
class ScrollContainer;
class TextEdit;
class Tree;

class PMDoTGitGraphCanvas : public Control {
	GDCLASS(PMDoTGitGraphCanvas, Control);

	Vector<GitCommitLayoutRow> rows;
	Vector<int> visible_indices;
	int max_lanes = 1;
	bool filtered_mode = false;
	int hovered_row = -1;
	int selected_row = -1;

	float _get_row_height() const;
	Color _get_conventional_badge_color(const String &p_type) const;
	void _draw_pill(const Ref<Font> &p_font, int p_font_size, float &r_x, float p_center_y, const String &p_text, const Color &p_bg, const Color &p_border, const Color &p_fg);
	void _draw_lane_edges(const GitCommitLayoutRow &p_row, float p_y0, float p_y_mid, float p_y1, float p_left_pad, float p_lane_w, Vector<Point2> &r_bezier_scratch);
	void _draw_row_labels(const Ref<Font> &p_font, int p_font_size, int p_small_font_size, const GitCommitLayoutRow &p_row, float p_y_mid, float p_graph_area_w, float p_width, float p_right_meta_w);

protected:
	void _notification(int p_what);
	static void _bind_methods();
	virtual void gui_input(const Ref<InputEvent> &p_ev) override;

public:
	virtual Size2 get_minimum_size() const override;

	void set_graph_data(const Vector<GitCommitLayoutRow> &p_rows, const String &p_filter);
	int get_selected_row_index() const;
	String get_selected_commit_hash() const;

	PMDoTGitGraphCanvas();
};

class PMDoTGitGraphPanel : public HSplitContainer {
	GDCLASS(PMDoTGitGraphPanel, HSplitContainer);

public:
	struct GitStatusItem {
		String index_status;
		String worktree_status;
		String path;
		bool staged = false;
	};

private:
	std::shared_ptr<std::atomic<bool>> alive_token = std::make_shared<std::atomic<bool>>(true);

	// Left/Center Graph side.
	LineEdit *filter_edit = nullptr;
	Button *refresh_btn = nullptr;
	Label *branch_badge_label = nullptr;
	ScrollContainer *graph_scroll = nullptr;
	PMDoTGitGraphCanvas *graph_canvas = nullptr;
	TextEdit *commit_detail_view = nullptr;

	// Right Conventional Commits Composer side.
	OptionButton *type_option = nullptr;
	LineEdit *scope_edit = nullptr;
	CheckBox *breaking_check = nullptr;
	LineEdit *desc_edit = nullptr;
	Label *preview_label = nullptr;
	Tree *changes_tree = nullptr;
	Button *stage_all_btn = nullptr;
	Button *commit_btn = nullptr;
	Label *composer_status_label = nullptr;

	Vector<GitCommitLayoutRow> all_rows;
	Vector<GitStatusItem> status_items;
	String current_branch = "HEAD";
	bool initial_loaded = false;
	bool refreshing = false;
	bool git_write_busy = false;
	std::shared_ptr<std::atomic<uint64_t>> detail_request_seq = std::make_shared<std::atomic<uint64_t>>(0);

	String _get_project_root() const;
	static String _run_git_in_dir(const String &p_root, const List<String> &p_args, int *r_exit_code = nullptr);

	void _apply_log_and_status(const Vector<GitCommitLayoutRow> &p_rows, const String &p_branch, const Vector<GitStatusItem> &p_items, int p_log_exit, const String &p_error);
	void _rebuild_changes_tree();
	void _update_commit_preview();
	void _update_commit_button_state();

	void _on_filter_changed(const String &p_text);
	void _on_refresh_pressed();
	void _on_commit_selected(const String &p_hash);
	void _on_composer_text_changed(const String &p_unused);
	void _on_composer_toggled(bool p_unused);
	void _on_composer_item_selected(int p_unused);
	void _on_changes_item_edited();
	void _on_stage_all_pressed();
	void _on_commit_pressed();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void refresh_all();

	PMDoTGitGraphPanel();
	~PMDoTGitGraphPanel();
};

#endif // TOOLS_ENABLED

#endif // PMDOT_DEVTOOLS_GIT_GRAPH_PANEL_H
