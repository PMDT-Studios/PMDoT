#ifdef TOOLS_ENABLED

#include "git_graph_panel.h"

#include "devtools_ui_helpers.h"

#include "core/config/project_settings.h"
#include "core/input/input_event.h"
#include "core/os/os.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/pmdot_theme_tokens.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/check_box.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/option_button.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/scroll_container.h"
#include "scene/gui/text_edit.h"
#include "scene/gui/tree.h"

namespace {

Vector<PMDoTGitGraphPanel::GitStatusItem> parse_porcelain_status(const String &p_raw, String &r_branch) {
	Vector<PMDoTGitGraphPanel::GitStatusItem> items;
	r_branch = "HEAD";
	PackedStringArray lines = p_raw.split("\n", false);
	for (int i = 0; i < lines.size(); i++) {
		String line = lines[i];
		if (line.ends_with("\r")) {
			line = line.substr(0, line.length() - 1);
		}
		if (line.begins_with("## ")) {
			String b = line.substr(3).strip_edges();
			int dots = b.find("...");
			r_branch = dots >= 0 ? b.substr(0, dots) : b;
			if (r_branch.begins_with("No commits yet on ")) {
				r_branch = r_branch.substr(18);
			}
		} else if (line.length() >= 4) {
			String idx = line.substr(0, 1);
			String wt = line.substr(1, 1);
			String rel = line.substr(3).strip_edges();
			if (rel.begins_with("\"") && rel.ends_with("\"") && rel.length() >= 2) {
				rel = rel.substr(1, rel.length() - 2).c_unescape();
			}
			// Handle rename format `old -> new`.
			int arrow = rel.find(" -> ");
			if (arrow >= 0) {
				rel = rel.substr(arrow + 4);
			}

			PMDoTGitGraphPanel::GitStatusItem item;
			item.index_status = idx;
			item.worktree_status = wt;
			item.path = rel;
			item.staged = (idx != " " && idx != "?");
			items.push_back(item);
		}
	}
	return items;
}

} // namespace

// --- PMDoTGitGraphCanvas ---

void PMDoTGitGraphCanvas::_bind_methods() {
	ADD_SIGNAL(MethodInfo("commit_selected", PropertyInfo(Variant::STRING, "hash")));
}

float PMDoTGitGraphCanvas::_get_row_height() const {
	return Math::round(28.0f * EDSCALE);
}

Color PMDoTGitGraphCanvas::_get_conventional_badge_color(const String &p_type) const {
	if (p_type == "feat") {
		return PMDoTThemeTokens::accent_green();
	}
	if (p_type == "fix") {
		return PMDoTThemeTokens::danger_red();
	}
	if (p_type == "perf" || p_type == "refactor") {
		return PMDoTThemeTokens::primary_purple();
	}
	if (p_type == "docs" || p_type == "style") {
		return PMDoTThemeTokens::semantic_info();
	}
	if (p_type == "test" || p_type == "build") {
		return PMDoTThemeTokens::warning_amber();
	}
	return PMDoTThemeTokens::text_muted();
}

void PMDoTGitGraphCanvas::_draw_pill(const Ref<Font> &p_font, int p_font_size, float &r_x, float p_center_y, const String &p_text, const Color &p_bg, const Color &p_border, const Color &p_fg) {
	if (p_text.is_empty() || p_font.is_null()) {
		return;
	}
	Size2 text_sz = p_font->get_string_size(p_text, HORIZONTAL_ALIGNMENT_LEFT, -1, p_font_size);
	float pad_x = 6.0f * EDSCALE;
	float h = Math::round(18.0f * EDSCALE);
	float w = text_sz.x + pad_x * 2.0f;
	Rect2 rect(r_x, p_center_y - h * 0.5f, w, h);
	draw_rect(rect, p_bg, true);
	draw_rect(rect, p_border, false, 1.0f);
	float baseline = p_center_y + p_font->get_ascent(p_font_size) * 0.4f;
	draw_string(p_font, Vector2(r_x + pad_x, baseline), p_text, HORIZONTAL_ALIGNMENT_LEFT, -1, p_font_size, p_fg);
	r_x += w + 5.0f * EDSCALE;
}

void PMDoTGitGraphCanvas::_draw_lane_edges(const GitCommitLayoutRow &p_row, float p_y0, float p_y_mid, float p_y1, float p_left_pad, float p_lane_w, Vector<Point2> &r_bezier_scratch) {
	for (int l = 0; l < p_row.pass_through_lanes.size(); l++) {
		int c_idx = p_row.pass_through_lanes[l];
		if (c_idx >= 0) {
			float lx = p_left_pad + l * p_lane_w;
			draw_line(Vector2(lx, p_y0), Vector2(lx, p_y1), PMDoTDevToolsUI::lane_color_for_index(c_idx), 2.0f * EDSCALE, true);
		}
	}

	float cx = p_left_pad + p_row.lane * p_lane_w;
	Color node_col = PMDoTDevToolsUI::lane_color_for_index(p_row.color_idx);
	if (p_row.has_incoming_line) {
		draw_line(Vector2(cx, p_y0), Vector2(cx, p_y_mid), node_col, 2.0f * EDSCALE, true);
	}

	constexpr int BEZIER_STEPS = 10;
	if (r_bezier_scratch.size() != BEZIER_STEPS + 1) {
		r_bezier_scratch.resize(BEZIER_STEPS + 1);
	}
	for (int e = 0; e < p_row.edges_to_parents.size(); e++) {
		const GitLaneEdge &edge = p_row.edges_to_parents[e];
		float fx = p_left_pad + edge.from_lane * p_lane_w;
		float tx = p_left_pad + edge.to_lane * p_lane_w;
		Color ecol = PMDoTDevToolsUI::lane_color_for_index(edge.color_idx);
		if (edge.from_lane == edge.to_lane) {
			draw_line(Vector2(fx, p_y_mid), Vector2(tx, p_y1), ecol, 2.0f * EDSCALE, true);
			continue;
		}
		Vector2 p0(fx, p_y_mid);
		Vector2 p1(fx, p_y_mid + (p_y1 - p_y_mid) * 0.65f);
		Vector2 p2(tx, p_y_mid + (p_y1 - p_y_mid) * 0.35f);
		Vector2 p3(tx, p_y1);
		for (int s = 0; s <= BEZIER_STEPS; s++) {
			float t = float(s) / float(BEZIER_STEPS);
			float u = 1.0f - t;
			r_bezier_scratch.write[s] = u * u * u * p0 + 3.0f * u * u * t * p1 + 3.0f * u * t * t * p2 + t * t * t * p3;
		}
		draw_polyline(r_bezier_scratch, ecol, 2.0f * EDSCALE, true);
	}
}

void PMDoTGitGraphCanvas::_draw_row_labels(const Ref<Font> &p_font, int p_font_size, int p_small_font_size, const GitCommitLayoutRow &p_row, float p_y_mid, float p_graph_area_w, float p_width, float p_right_meta_w) {
	float x_cursor = p_graph_area_w;
	const Vector<GitRefBadge> &refs = p_row.parsed_refs;
	for (int r = 0; r < refs.size(); r++) {
		const GitRefBadge &rb = refs[r];
		Color bg = PMDoTThemeTokens::bg_card();
		Color border = PMDoTThemeTokens::border_hover();
		Color fg = PMDoTThemeTokens::text_primary();
		String label = rb.label;
		if (rb.is_head) {
			bg = PMDoTThemeTokens::purple_bg_hover();
			border = PMDoTThemeTokens::primary_purple();
			fg = PMDoTThemeTokens::primary_purple_light();
			label = (rb.label == "HEAD") ? "HEAD" : ("HEAD -> " + rb.label);
		} else if (rb.is_tag) {
			bg = Color(PMDoTThemeTokens::warning_amber(), 0.14f);
			border = PMDoTThemeTokens::warning_amber();
			fg = PMDoTThemeTokens::warning_amber();
		} else if (rb.is_remote) {
			bg = Color(PMDoTThemeTokens::semantic_info(), 0.12f);
			border = Color(PMDoTThemeTokens::semantic_info(), 0.65f);
			fg = PMDoTThemeTokens::semantic_info();
		}
		_draw_pill(p_font, p_small_font_size, x_cursor, p_y_mid, label, bg, border, fg);
	}

	const ConventionalCommitInfo &cc = p_row.parsed_subject;
	String subject_text = p_row.record.subject;
	if (cc.valid) {
		Color ccol = _get_conventional_badge_color(cc.type);
		String badge_lbl = cc.type;
		if (!cc.scope.is_empty()) {
			badge_lbl += "(" + cc.scope + ")";
		}
		if (cc.breaking) {
			badge_lbl += "!";
		}
		_draw_pill(p_font, p_small_font_size, x_cursor, p_y_mid, badge_lbl, Color(ccol, 0.16f), Color(ccol, 0.7f), ccol);
		subject_text = cc.description;
	}

	float subject_max_w = MAX(60.0f * EDSCALE, p_width - x_cursor - p_right_meta_w - 10.0f * EDSCALE);
	float baseline = p_y_mid + p_font->get_ascent(p_font_size) * 0.38f;
	draw_string(p_font, Vector2(x_cursor, baseline), subject_text, HORIZONTAL_ALIGNMENT_LEFT, subject_max_w, p_font_size, PMDoTThemeTokens::text_primary());

	String short_hash = p_row.record.hash.substr(0, MIN(7, p_row.record.hash.length()));
	String meta = p_row.record.author + " • " + p_row.record.rel_date + " • " + short_hash;
	float meta_x = MAX(x_cursor + subject_max_w + 8.0f * EDSCALE, p_width - p_right_meta_w);
	draw_string(p_font, Vector2(meta_x, baseline), meta, HORIZONTAL_ALIGNMENT_RIGHT, p_right_meta_w - 10.0f * EDSCALE, p_small_font_size, PMDoTThemeTokens::text_muted());
}

void PMDoTGitGraphCanvas::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_MOUSE_EXIT: {
			if (hovered_row != -1) {
				hovered_row = -1;
				queue_redraw();
			}
		} break;
		case NOTIFICATION_DRAW: {
			Ref<Font> font = get_theme_font("font", "Label");
			int font_size = get_theme_font_size("font_size", "Label");
			int small_font_size = MAX(9, int(font_size * 0.85f));
			float width = get_size().x;
			float row_h = _get_row_height();
			float lane_w = 16.0f * EDSCALE;
			float left_pad = 14.0f * EDSCALE;

			draw_rect(Rect2(Vector2(), get_size()), PMDoTThemeTokens::bg_base(), true);

			if (visible_indices.is_empty()) {
				if (font.is_valid()) {
					draw_string(font, Vector2(16.0f * EDSCALE, 32.0f * EDSCALE), "Nenhum commit encontrado neste repositório.", HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, PMDoTThemeTokens::text_muted());
				}
				return;
			}

			// Viewport row culling when hosted inside ScrollContainer (renders only visible rows).
			int first_v = 0;
			int last_v = visible_indices.size() - 1;
			if (ScrollContainer *sc = Object::cast_to<ScrollContainer>(get_parent())) {
				float scroll_y = static_cast<float>(sc->get_v_scroll());
				float view_h = sc->get_size().y;
				if (view_h > 0.0f && row_h > 0.0f) {
					first_v = MAX(0, int(scroll_y / row_h) - 1);
					last_v = MIN(visible_indices.size() - 1, int((scroll_y + view_h) / row_h) + 1);
				}
			}

			int lane_cols = filtered_mode ? 1 : MAX(1, max_lanes);
			float graph_area_w = left_pad + lane_cols * lane_w + 10.0f * EDSCALE;
			float right_meta_w = 210.0f * EDSCALE;
			Vector<Point2> bezier_scratch;

			for (int v = first_v; v <= last_v; v++) {
				const GitCommitLayoutRow &row = rows[visible_indices[v]];
				float y0 = v * row_h;
				float y_mid = y0 + row_h * 0.5f;
				float y1 = y0 + row_h;

				if (v == selected_row) {
					draw_rect(Rect2(0, y0, width, row_h), PMDoTThemeTokens::bg_selected(), true);
				} else if (v == hovered_row) {
					draw_rect(Rect2(0, y0, width, row_h), PMDoTThemeTokens::bg_hover(), true);
				}
				draw_line(Vector2(0, y1 - 1.0f), Vector2(width, y1 - 1.0f), Color(PMDoTThemeTokens::border_hairline(), 0.45f), 1.0f);

				if (!filtered_mode) {
					_draw_lane_edges(row, y0, y_mid, y1, left_pad, lane_w, bezier_scratch);
				}

				int dot_lane = filtered_mode ? 0 : row.lane;
				float dot_x = left_pad + dot_lane * lane_w;
				Color dot_col = PMDoTDevToolsUI::lane_color_for_index(row.color_idx);
				float radius = (row.record.parents.size() > 1 ? 5.2f : 4.4f) * EDSCALE;
				bool has_head = false;
				for (int r = 0; r < row.parsed_refs.size(); r++) {
					if (row.parsed_refs[r].is_head) {
						has_head = true;
						break;
					}
				}
				if (has_head) {
					draw_circle(Vector2(dot_x, y_mid), radius + 3.0f * EDSCALE, Color(dot_col, 0.35f));
				}
				draw_circle(Vector2(dot_x, y_mid), radius, dot_col);
				if (row.record.parents.size() > 1) {
					draw_circle(Vector2(dot_x, y_mid), radius * 0.48f, PMDoTThemeTokens::bg_base());
				}

				if (font.is_valid()) {
					_draw_row_labels(font, font_size, small_font_size, row, y_mid, graph_area_w, width, right_meta_w);
				}
			}
		} break;
	}
}

void PMDoTGitGraphCanvas::gui_input(const Ref<InputEvent> &p_ev) {
	Ref<InputEventMouseMotion> mm = p_ev;
	if (mm.is_valid()) {
		int row = int(mm->get_position().y / _get_row_height());
		if (row < 0 || row >= visible_indices.size()) {
			row = -1;
		}
		if (row != hovered_row) {
			hovered_row = row;
			queue_redraw();
		}
		return;
	}

	Ref<InputEventMouseButton> mb = p_ev;
	if (mb.is_valid() && mb->is_pressed() && mb->get_button_index() == MouseButton::LEFT) {
		int row = int(mb->get_position().y / _get_row_height());
		if (row >= 0 && row < visible_indices.size()) {
			selected_row = row;
			queue_redraw();
			emit_signal("commit_selected", rows[visible_indices[row]].record.hash);
		}
	}
}

Size2 PMDoTGitGraphCanvas::get_minimum_size() const {
	float h = MAX(1, visible_indices.size()) * _get_row_height() + 8.0f * EDSCALE;
	float w = 520.0f * EDSCALE + (filtered_mode ? 1 : max_lanes) * 16.0f * EDSCALE;
	return Size2(w, h);
}

void PMDoTGitGraphCanvas::set_graph_data(const Vector<GitCommitLayoutRow> &p_rows, const String &p_filter) {
	rows = p_rows;
	max_lanes = PMDoTGitLaneEngine::compute_max_lanes(rows);
	visible_indices.clear();

	String q = p_filter.strip_edges().to_lower();
	filtered_mode = !q.is_empty();
	for (int i = 0; i < rows.size(); i++) {
		if (!filtered_mode) {
			visible_indices.push_back(i);
		} else {
			const GitCommitRecord &rec = rows[i].record;
			if (rec.hash.to_lower().contains(q) || rec.refs.to_lower().contains(q) ||
					rec.author.to_lower().contains(q) || rec.subject.to_lower().contains(q)) {
				visible_indices.push_back(i);
			}
		}
	}

	selected_row = -1;
	hovered_row = -1;
	update_minimum_size();
	queue_redraw();
}

int PMDoTGitGraphCanvas::get_selected_row_index() const {
	return selected_row;
}

String PMDoTGitGraphCanvas::get_selected_commit_hash() const {
	if (selected_row >= 0 && selected_row < visible_indices.size()) {
		return rows[visible_indices[selected_row]].record.hash;
	}
	return String();
}

PMDoTGitGraphCanvas::PMDoTGitGraphCanvas() {
	set_h_size_flags(SIZE_EXPAND_FILL);
	set_mouse_filter(MOUSE_FILTER_STOP);
}

// --- PMDoTGitGraphPanel ---

void PMDoTGitGraphPanel::_bind_methods() {
}

String PMDoTGitGraphPanel::_get_project_root() const {
	if (ProjectSettings::get_singleton()) {
		return ProjectSettings::get_singleton()->globalize_path("res://");
	}
	return ".";
}

String PMDoTGitGraphPanel::_run_git_in_dir(const String &p_root, const List<String> &p_args, int *r_exit_code) {
	List<String> args;
	args.push_back("-C");
	args.push_back(p_root);
	for (const String &a : p_args) {
		args.push_back(a);
	}
	String out;
	int code = 0;
	OS::get_singleton()->execute("git", args, &out, &code, true);
	if (r_exit_code) {
		*r_exit_code = code;
	}
	return out;
}

void PMDoTGitGraphPanel::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_VISIBILITY_CHANGED: {
			if (is_visible_in_tree() && !initial_loaded) {
				initial_loaded = true;
				refresh_all();
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			*alive_token = false;
		} break;
	}
}

void PMDoTGitGraphPanel::refresh_all() {
	if (refreshing) {
		return;
	}
	refreshing = true;
	if (composer_status_label) {
		composer_status_label->set_text("Atualizando git...");
	}

	String root = _get_project_root();
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	PMDoTDevToolsUI::run_async([this, root, token]() {
		if (!*token) {
			return;
		}

		List<String> log_args;
		log_args.push_back("log");
		log_args.push_back("--all");
		log_args.push_back("--topo-order");
		log_args.push_back("-n");
		log_args.push_back("200");
		log_args.push_back("--pretty=format:%H%x1f%P%x1f%D%x1f%an%x1f%ar%x1f%s");

		int log_code = 0;
		String log_out = _run_git_in_dir(root, log_args, &log_code);

		List<String> status_args;
		status_args.push_back("status");
		status_args.push_back("--porcelain");
		status_args.push_back("-b");
		int status_code = 0;
		String status_out = _run_git_in_dir(root, status_args, &status_code);

		if (!*token) {
			return;
		}

		Vector<GitCommitRecord> records = (log_code == 0) ? PMDoTGitLaneEngine::parse_git_log_output(log_out) : Vector<GitCommitRecord>();
		Vector<GitCommitLayoutRow> layout_rows = PMDoTGitLaneEngine::compute_lanes(records);
		String branch = "HEAD";
		Vector<GitStatusItem> items = (status_code == 0) ? parse_porcelain_status(status_out, branch) : Vector<GitStatusItem>();
		String err_msg = (status_code != 0 && log_code != 0) ? "Repositório Git não encontrado ou git indisponível." : String();

		PMDoTDevToolsUI::post_to_main_thread([this, token, layout_rows, branch, items, log_code, err_msg]() {
			if (!*token) {
				return;
			}
			_apply_log_and_status(layout_rows, branch, items, log_code, err_msg);
		});
	},
			"PMDoTGitGraphRefresh");
}

void PMDoTGitGraphPanel::_apply_log_and_status(const Vector<GitCommitLayoutRow> &p_rows, const String &p_branch, const Vector<GitStatusItem> &p_items, int p_log_exit, const String &p_error) {
	refreshing = false;
	all_rows = p_rows;
	current_branch = p_branch;
	status_items = p_items;

	if (branch_badge_label) {
		branch_badge_label->set_text("⎇ " + current_branch);
	}
	if (graph_canvas) {
		graph_canvas->set_graph_data(all_rows, filter_edit ? filter_edit->get_text() : String());
	}
	_rebuild_changes_tree();
	_update_commit_button_state();

	if (composer_status_label) {
		if (!p_error.is_empty()) {
			composer_status_label->set_text(p_error);
			composer_status_label->add_theme_color_override("font_color", PMDoTThemeTokens::danger_red());
		} else {
			int staged_count = 0;
			for (int i = 0; i < status_items.size(); i++) {
				if (status_items[i].staged) {
					staged_count++;
				}
			}
			composer_status_label->set_text(vformat("%d commits • %d staged / %d alterados", all_rows.size(), staged_count, status_items.size()));
			composer_status_label->add_theme_color_override("font_color", PMDoTThemeTokens::text_secondary());
		}
	}
	(void)p_log_exit;
}

void PMDoTGitGraphPanel::_rebuild_changes_tree() {
	if (!changes_tree) {
		return;
	}
	changes_tree->clear();
	TreeItem *root = changes_tree->create_item();
	for (int i = 0; i < status_items.size(); i++) {
		const GitStatusItem &it = status_items[i];
		TreeItem *item = changes_tree->create_item(root);
		item->set_cell_mode(0, TreeItem::CELL_MODE_CHECK);
		item->set_checked(0, it.staged);
		item->set_editable(0, true);
		item->set_text(0, it.path);
		item->set_metadata(0, it.path);

		String status_tag = it.staged ? ("S:" + it.index_status) : (it.index_status + it.worktree_status).strip_edges();
		item->set_text(1, status_tag);
		Color tag_col = it.staged ? PMDoTThemeTokens::accent_green() : PMDoTThemeTokens::warning_amber();
		item->set_custom_color(1, tag_col);
	}
}

void PMDoTGitGraphPanel::_update_commit_preview() {
	if (!preview_label || !type_option || !scope_edit || !breaking_check || !desc_edit) {
		return;
	}
	String type_str = type_option->get_item_text(type_option->get_selected());
	String formatted = PMDoTGitLaneEngine::format_conventional_message(
			type_str,
			scope_edit->get_text(),
			breaking_check->is_pressed(),
			desc_edit->get_text());
	preview_label->set_text(formatted);
	_update_commit_button_state();
}

void PMDoTGitGraphPanel::_update_commit_button_state() {
	if (!commit_btn || !desc_edit) {
		return;
	}
	bool has_desc = !desc_edit->get_text().strip_edges().is_empty();
	bool has_staged = false;
	for (int i = 0; i < status_items.size(); i++) {
		if (status_items[i].staged) {
			has_staged = true;
			break;
		}
	}
	commit_btn->set_disabled(!(has_desc && has_staged));
}

void PMDoTGitGraphPanel::_on_filter_changed(const String &p_text) {
	if (graph_canvas) {
		graph_canvas->set_graph_data(all_rows, p_text);
	}
}

void PMDoTGitGraphPanel::_on_refresh_pressed() {
	refresh_all();
}

void PMDoTGitGraphPanel::_on_commit_selected(const String &p_hash) {
	if (p_hash.is_empty() || !commit_detail_view || !p_hash.is_valid_hex_number(false)) {
		return;
	}
	const uint64_t req_id = detail_request_seq->fetch_add(1) + 1;
	commit_detail_view->set_text("Carregando detalhes de " + p_hash.substr(0, 7) + "...");
	String root = _get_project_root();
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	std::shared_ptr<std::atomic<uint64_t>> seq = detail_request_seq;
	PMDoTDevToolsUI::run_async([this, root, p_hash, token, seq, req_id]() {
		if (!*token || seq->load() != req_id) {
			return;
		}
		List<String> args;
		args.push_back("show");
		args.push_back("--stat");
		args.push_back("--oneline");
		args.push_back(p_hash);
		int code = 0;
		String out = _run_git_in_dir(root, args, &code);
		if (!*token || seq->load() != req_id) {
			return;
		}
		PMDoTDevToolsUI::post_to_main_thread([this, token, seq, req_id, out, code]() {
			if (!*token || !commit_detail_view || seq->load() != req_id) {
				return;
			}
			commit_detail_view->set_text(code == 0 ? out.strip_edges() : "Não foi possível carregar detalhes do commit.");
		});
	},
			"PMDoTGitShowCommit");
}

void PMDoTGitGraphPanel::_on_composer_text_changed(const String &p_unused) {
	(void)p_unused;
	_update_commit_preview();
}

void PMDoTGitGraphPanel::_on_composer_toggled(bool p_unused) {
	(void)p_unused;
	_update_commit_preview();
}

void PMDoTGitGraphPanel::_on_composer_item_selected(int p_unused) {
	(void)p_unused;
	_update_commit_preview();
}

void PMDoTGitGraphPanel::_on_changes_item_edited() {
	if (!changes_tree || git_write_busy) {
		return;
	}
	TreeItem *edited = changes_tree->get_edited();
	if (!edited) {
		return;
	}
	bool want_stage = edited->is_checked(0);
	String rel_path = edited->get_metadata(0);
	if (rel_path.is_empty()) {
		return;
	}

	git_write_busy = true;
	String root = _get_project_root();
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	PMDoTDevToolsUI::run_async([this, root, rel_path, want_stage, token]() {
		if (!*token) {
			return;
		}
		List<String> args;
		if (want_stage) {
			args.push_back("add");
			args.push_back("--");
			args.push_back(rel_path);
		} else {
			args.push_back("reset");
			args.push_back("HEAD");
			args.push_back("--");
			args.push_back(rel_path);
		}
		int code = 0;
		String out = _run_git_in_dir(root, args, &code);
		if (!*token) {
			return;
		}
		PMDoTDevToolsUI::post_to_main_thread([this, token, code, out]() {
			if (!*token) {
				return;
			}
			git_write_busy = false;
			if (code != 0 && composer_status_label) {
				composer_status_label->set_text("Erro Git: " + out.strip_edges().substr(0, 80));
			}
			refresh_all();
		});
	},
			"PMDoTGitStageToggle");
}

void PMDoTGitGraphPanel::_on_stage_all_pressed() {
	if (git_write_busy) {
		return;
	}
	git_write_busy = true;
	String root = _get_project_root();
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	PMDoTDevToolsUI::run_async([this, root, token]() {
		if (!*token) {
			return;
		}
		List<String> args;
		args.push_back("add");
		args.push_back("-A");
		int code = 0;
		String out = _run_git_in_dir(root, args, &code);
		if (!*token) {
			return;
		}
		PMDoTDevToolsUI::post_to_main_thread([this, token, code, out]() {
			if (!*token) {
				return;
			}
			git_write_busy = false;
			if (code != 0 && composer_status_label) {
				composer_status_label->set_text("Erro Git: " + out.strip_edges().substr(0, 80));
			}
			refresh_all();
		});
	},
			"PMDoTGitStageAll");
}

void PMDoTGitGraphPanel::_on_commit_pressed() {
	if (!type_option || !scope_edit || !breaking_check || !desc_edit) {
		return;
	}
	String desc = desc_edit->get_text().strip_edges();
	if (desc.is_empty()) {
		return;
	}
	String type_str = type_option->get_item_text(type_option->get_selected());
	String msg = PMDoTGitLaneEngine::format_conventional_message(type_str, scope_edit->get_text(), breaking_check->is_pressed(), desc);

	commit_btn->set_disabled(true);
	if (composer_status_label) {
		composer_status_label->set_text("Executando git commit...");
	}

	String root = _get_project_root();
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	PMDoTDevToolsUI::run_async([this, root, msg, token]() {
		if (!*token) {
			return;
		}
		List<String> args;
		args.push_back("commit");
		args.push_back("-m");
		args.push_back(msg);
		int code = 0;
		String out = _run_git_in_dir(root, args, &code);
		if (!*token) {
			return;
		}
		PMDoTDevToolsUI::post_to_main_thread([this, token, code, out]() {
			if (!*token) {
				return;
			}
			if (code == 0) {
				if (desc_edit) {
					desc_edit->clear();
				}
				if (scope_edit) {
					scope_edit->clear();
				}
				if (breaking_check) {
					breaking_check->set_pressed(false);
				}
				_update_commit_preview();
				if (composer_status_label) {
					composer_status_label->set_text("Commit atômico criado com sucesso.");
					composer_status_label->add_theme_color_override("font_color", PMDoTThemeTokens::accent_green());
				}
				refresh_all();
			} else {
				_update_commit_button_state();
				if (composer_status_label) {
					composer_status_label->set_text("Falha no commit: " + out.strip_edges());
					composer_status_label->add_theme_color_override("font_color", PMDoTThemeTokens::danger_red());
				}
			}
		});
	},
			"PMDoTGitCommit");
}

PMDoTGitGraphPanel::PMDoTGitGraphPanel() {
	set_h_size_flags(SIZE_EXPAND_FILL);
	set_v_size_flags(SIZE_EXPAND_FILL);
	set_custom_minimum_size(Size2(0, 260 * EDSCALE));
	set_split_offset(int(-340 * EDSCALE));

	// Left: Graph View + Filter + Commit Detail Drawer.
	VBoxContainer *left_vbox = memnew(VBoxContainer);
	left_vbox->set_h_size_flags(SIZE_EXPAND_FILL);
	left_vbox->set_v_size_flags(SIZE_EXPAND_FILL);
	add_child(left_vbox);

	HBoxContainer *toolbar = memnew(HBoxContainer);
	toolbar->set_h_size_flags(SIZE_EXPAND_FILL);
	left_vbox->add_child(toolbar);

	filter_edit = memnew(LineEdit);
	filter_edit->set_placeholder("Filtrar branch/commit/autor...");
	filter_edit->set_h_size_flags(SIZE_EXPAND_FILL);
	filter_edit->set_clear_button_enabled(true);
	filter_edit->connect("text_changed", callable_mp(this, &PMDoTGitGraphPanel::_on_filter_changed));
	toolbar->add_child(filter_edit);

	refresh_btn = memnew(Button);
	refresh_btn->set_text("↻ Atualizar");
	refresh_btn->connect("pressed", callable_mp(this, &PMDoTGitGraphPanel::_on_refresh_pressed));
	toolbar->add_child(refresh_btn);

	PanelContainer *branch_pill = memnew(PanelContainer);
	branch_pill->add_theme_style_override("panel", PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::purple_bg_hover(), PMDoTThemeTokens::primary_purple(), 6, 1, 8, 3));
	toolbar->add_child(branch_pill);

	branch_badge_label = memnew(Label);
	branch_badge_label->set_text("⎇ HEAD");
	branch_badge_label->add_theme_color_override("font_color", PMDoTThemeTokens::primary_purple_light());
	branch_pill->add_child(branch_badge_label);

	VSplitContainer *graph_and_details = memnew(VSplitContainer);
	graph_and_details->set_v_size_flags(SIZE_EXPAND_FILL);
	graph_and_details->set_h_size_flags(SIZE_EXPAND_FILL);
	graph_and_details->set_split_offset(int(-78 * EDSCALE));
	left_vbox->add_child(graph_and_details);

	graph_scroll = memnew(ScrollContainer);
	graph_scroll->set_h_size_flags(SIZE_EXPAND_FILL);
	graph_scroll->set_v_size_flags(SIZE_EXPAND_FILL);
	graph_and_details->add_child(graph_scroll);

	graph_canvas = memnew(PMDoTGitGraphCanvas);
	graph_canvas->connect("commit_selected", callable_mp(this, &PMDoTGitGraphPanel::_on_commit_selected));
	graph_scroll->add_child(graph_canvas);

	commit_detail_view = memnew(TextEdit);
	commit_detail_view->set_editable(false);
	commit_detail_view->set_placeholder("Selecione um commit no grafo para ver arquivos alterados...");
	commit_detail_view->set_custom_minimum_size(Size2(0, 64 * EDSCALE));
	commit_detail_view->add_theme_style_override("normal", PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::bg_surface(), PMDoTThemeTokens::border_hairline(), 4, 1, 8, 6));
	graph_and_details->add_child(commit_detail_view);

	// Right: Conventional Commits Composer.
	PanelContainer *composer_panel = memnew(PanelContainer);
	composer_panel->set_custom_minimum_size(Size2(320 * EDSCALE, 0));
	composer_panel->set_v_size_flags(SIZE_EXPAND_FILL);
	composer_panel->add_theme_style_override("panel", PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::bg_surface(), PMDoTThemeTokens::border_hairline(), 6, 1, 10, 8));
	add_child(composer_panel);

	VBoxContainer *right_vbox = memnew(VBoxContainer);
	right_vbox->set_h_size_flags(SIZE_EXPAND_FILL);
	right_vbox->set_v_size_flags(SIZE_EXPAND_FILL);
	composer_panel->add_child(right_vbox);

	Label *composer_title = memnew(Label);
	composer_title->set_text("Conventional Commits Composer");
	composer_title->add_theme_color_override("font_color", PMDoTThemeTokens::primary_purple_light());
	right_vbox->add_child(composer_title);

	HBoxContainer *type_row = memnew(HBoxContainer);
	right_vbox->add_child(type_row);

	type_option = memnew(OptionButton);
	static const char *CC_TYPES[] = { "feat", "fix", "perf", "refactor", "style", "test", "docs", "build", "chore" };
	for (const char *t : CC_TYPES) {
		type_option->add_item(t);
	}
	type_option->connect("item_selected", callable_mp(this, &PMDoTGitGraphPanel::_on_composer_item_selected));
	type_row->add_child(type_option);

	scope_edit = memnew(LineEdit);
	scope_edit->set_placeholder("escopo");
	scope_edit->set_h_size_flags(SIZE_EXPAND_FILL);
	scope_edit->connect("text_changed", callable_mp(this, &PMDoTGitGraphPanel::_on_composer_text_changed));
	type_row->add_child(scope_edit);

	breaking_check = memnew(CheckBox);
	breaking_check->set_text("!");
	breaking_check->set_tooltip_text("Breaking change (!)");
	breaking_check->connect("toggled", callable_mp(this, &PMDoTGitGraphPanel::_on_composer_toggled));
	type_row->add_child(breaking_check);

	desc_edit = memnew(LineEdit);
	desc_edit->set_placeholder("Descrição do commit (ex: add player dash)...");
	desc_edit->set_h_size_flags(SIZE_EXPAND_FILL);
	desc_edit->connect("text_changed", callable_mp(this, &PMDoTGitGraphPanel::_on_composer_text_changed));
	right_vbox->add_child(desc_edit);

	PanelContainer *preview_box = memnew(PanelContainer);
	preview_box->add_theme_style_override("panel", PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::bg_base(), PMDoTThemeTokens::border_hairline(), 4, 1, 8, 4));
	right_vbox->add_child(preview_box);

	preview_label = memnew(Label);
	preview_label->set_text("feat: ");
	preview_label->set_clip_text(true);
	preview_label->add_theme_color_override("font_color", PMDoTThemeTokens::accent_green_light());
	preview_box->add_child(preview_label);

	changes_tree = memnew(Tree);
	changes_tree->set_columns(2);
	changes_tree->set_hide_root(true);
	changes_tree->set_column_expand(0, true);
	changes_tree->set_column_expand(1, false);
	changes_tree->set_column_custom_minimum_width(1, int(44 * EDSCALE));
	changes_tree->set_v_size_flags(SIZE_EXPAND_FILL);
	changes_tree->connect("item_edited", callable_mp(this, &PMDoTGitGraphPanel::_on_changes_item_edited));
	right_vbox->add_child(changes_tree);

	HBoxContainer *action_row = memnew(HBoxContainer);
	right_vbox->add_child(action_row);

	stage_all_btn = memnew(Button);
	stage_all_btn->set_text("+ Stage Todos");
	stage_all_btn->connect("pressed", callable_mp(this, &PMDoTGitGraphPanel::_on_stage_all_pressed));
	action_row->add_child(stage_all_btn);

	commit_btn = memnew(Button);
	commit_btn->set_text("✓ Commit Atômico");
	commit_btn->set_h_size_flags(SIZE_EXPAND_FILL);
	commit_btn->add_theme_style_override("normal", PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::purple_bg_pressed(), PMDoTThemeTokens::primary_purple(), 6, 1, 10, 5));
	commit_btn->add_theme_style_override("hover", PMDoTDevToolsUI::make_flat_style(PMDoTThemeTokens::purple_bg_hover_pressed(), PMDoTThemeTokens::primary_purple_hover(), 6, 1, 10, 5));
	commit_btn->connect("pressed", callable_mp(this, &PMDoTGitGraphPanel::_on_commit_pressed));
	action_row->add_child(commit_btn);

	composer_status_label = memnew(Label);
	composer_status_label->set_text("Pronto.");
	composer_status_label->set_clip_text(true);
	composer_status_label->add_theme_color_override("font_color", PMDoTThemeTokens::text_muted());
	right_vbox->add_child(composer_status_label);

	_update_commit_preview();
}

PMDoTGitGraphPanel::~PMDoTGitGraphPanel() {
	*alive_token = false;
}

#endif // TOOLS_ENABLED
