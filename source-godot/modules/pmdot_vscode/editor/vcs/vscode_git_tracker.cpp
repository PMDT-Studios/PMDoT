#ifdef TOOLS_ENABLED

#include "vscode_git_tracker.h"

#include "../vscode_async_helper.h"
#include "../vscode_bridge.h"
#include "core/config/project_settings.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/os/os.h"

VSCodeGitTracker::~VSCodeGitTracker() {
	detach();
}

void VSCodeGitTracker::attach(WebViewBackend *p_backend) {
	backend = p_backend;
	if (!*alive_token) {
		alive_token = std::make_shared<std::atomic<bool>>(true);
	}
}

void VSCodeGitTracker::detach() {
	backend = nullptr;
	*alive_token = false;
}

String VSCodeGitTracker::_get_project_root() const {
	if (ProjectSettings::get_singleton()) {
		return ProjectSettings::get_singleton()->globalize_path("res://");
	}
	return ".";
}

String VSCodeGitTracker::_run_git_in_dir(const String &p_project_root, const List<String> &p_args, int *r_exit_code) {
	List<String> args;
	args.push_back("-C");
	args.push_back(p_project_root);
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

String VSCodeGitTracker::_run_git(const List<String> &p_args, int *r_exit_code) const {
	return _run_git_in_dir(_get_project_root(), p_args, r_exit_code);
}

void VSCodeGitTracker::_post_json_payload(const String &p_method, const Dictionary &p_params) {
	if (!backend || !backend->is_ready()) {
		return;
	}
	Dictionary msg;
	msg["method"] = p_method;
	msg["params"] = p_params;
	backend->post_message(JSON::stringify(msg));
}

Dictionary VSCodeGitTracker::_collect_status_params(const String &p_project_root) {
	List<String> args;
	args.push_back("status");
	args.push_back("--porcelain");
	args.push_back("-b");
	String out = _run_git_in_dir(p_project_root, args);

	String branch = "HEAD";
	Array changes;
	PackedStringArray lines = out.split("\n", false);
	for (const String &line : lines) {
		if (line.begins_with("## ")) {
			String b = line.substr(3).strip_edges();
			int dots = b.find("...");
			branch = dots >= 0 ? b.substr(0, dots) : b;
		} else if (line.length() >= 4) {
			String rel_path = line.substr(3).strip_edges();
			if (rel_path.begins_with("\"") && rel_path.ends_with("\"") && rel_path.length() >= 2) {
				rel_path = rel_path.substr(1, rel_path.length() - 2).c_unescape();
			}
			Dictionary item;
			item["index"] = line.substr(0, 1);
			item["worktree"] = line.substr(1, 1);
			item["path"] = rel_path;
			changes.push_back(item);
		}
	}

	Dictionary params;
	params["branch"] = branch;
	params["changes"] = changes;
	return params;
}

Dictionary VSCodeGitTracker::_collect_graph_params(const String &p_project_root) {
	List<String> args;
	args.push_back("log");
	args.push_back("--all");
	args.push_back("--topo-order");
	args.push_back("-n");
	args.push_back("120");
	args.push_back("--pretty=format:%h%x1f%p%x1f%D%x1f%an%x1f%ar%x1f%s");
	String out = _run_git_in_dir(p_project_root, args);

	Array commits;
	const String sep = String::chr(0x1f);
	PackedStringArray lines = out.split("\n", false);
	for (const String &line : lines) {
		String clean_line = line.trim_suffix("\r");
		PackedStringArray cols = clean_line.split(sep);
		if (cols.size() >= 6) {
			Dictionary c;
			c["hash"] = cols[0];
			c["parents"] = cols[1];
			c["refs"] = cols[2];
			c["author"] = cols[3];
			c["date"] = cols[4];
			c["message"] = cols[5];
			commits.push_back(c);
		}
	}

	Dictionary params;
	params["commits"] = commits;
	return params;
}

Vector<VSCodeGitTracker::GutterHunk> VSCodeGitTracker::parse_unified_diff_hunks(const String &p_diff_text) {
	Vector<GutterHunk> result;
	PackedStringArray lines = p_diff_text.split("\n");
	for (const String &line : lines) {
		if (!line.begins_with("@@ ")) {
			continue;
		}
		int plus_idx = line.find("+");
		int end_idx = line.find(" @@", plus_idx);
		if (plus_idx < 0 || end_idx < 0) {
			continue;
		}
		String new_range = line.substr(plus_idx + 1, end_idx - plus_idx - 1);
		int comma_idx = new_range.find(",");
		int start = comma_idx >= 0 ? new_range.substr(0, comma_idx).to_int() : new_range.to_int();
		int count = comma_idx >= 0 ? new_range.substr(comma_idx + 1).to_int() : 1;

		int minus_idx = line.find(" -");
		int old_count = 1;
		if (minus_idx >= 0 && minus_idx < plus_idx) {
			String old_range = line.substr(minus_idx + 2, plus_idx - (minus_idx + 2)).strip_edges();
			int old_comma = old_range.find(",");
			if (old_comma >= 0) {
				old_count = old_range.substr(old_comma + 1).to_int();
			}
		}

		GutterHunk hunk;
		hunk.start_line = MAX(1, start);
		if (count == 0) {
			hunk.type = CHANGE_DELETED;
			hunk.end_line = hunk.start_line;
		} else {
			hunk.type = (old_count == 0) ? CHANGE_ADDED : CHANGE_MODIFIED;
			hunk.end_line = hunk.start_line + count - 1;
		}
		result.push_back(hunk);
	}
	return result;
}

void VSCodeGitTracker::push_gutter_hunks(const String &p_path, const Vector<GutterHunk> &p_hunks) {
	if (!backend || !backend->is_ready()) {
		return;
	}
	Array items;
	for (const GutterHunk &h : p_hunks) {
		Dictionary d;
		d["startLine"] = h.start_line;
		d["endLine"] = h.end_line;
		d["type"] = int(h.type);
		items.push_back(d);
	}
	Dictionary params;
	params["path"] = p_path;
	params["hunks"] = items;

	_post_json_payload("git_gutter_update", params);
}

void VSCodeGitTracker::open_side_by_side_diff(const String &p_path, const String &p_original, const String &p_modified, const String &p_language) {
	if (!backend || !backend->is_ready()) {
		return;
	}
	Dictionary params;
	params["path"] = p_path;
	params["original"] = p_original;
	params["modified"] = p_modified;
	params["language"] = p_language;

	_post_json_payload("git_open_diff", params);
}

void VSCodeGitTracker::refresh_status() {
	if (!backend || !backend->is_ready()) {
		return;
	}
	String root = _get_project_root();
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	VSCodeAsync::run_async([this, root, token]() {
		if (!*token) {
			return;
		}
		Dictionary params = _collect_status_params(root);
		if (!*token) {
			return;
		}
		VSCodeAsync::post_to_main_thread([this, token, params]() {
			if (!*token) {
				return;
			}
			_post_json_payload("git_status_update", params);
		});
	},
			"PMDoTGitStatus");
}

void VSCodeGitTracker::refresh_graph() {
	if (!backend || !backend->is_ready()) {
		return;
	}
	String root = _get_project_root();
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	VSCodeAsync::run_async([this, root, token]() {
		if (!*token) {
			return;
		}
		Dictionary params = _collect_graph_params(root);
		if (!*token) {
			return;
		}
		VSCodeAsync::post_to_main_thread([this, token, params]() {
			if (!*token) {
				return;
			}
			_post_json_payload("git_graph_update", params);
		});
	},
			"PMDoTGitGraph");
}

void VSCodeGitTracker::stage_file(const String &p_rel_path) {
	String root = _get_project_root();
	String rel_path = p_rel_path;
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	VSCodeAsync::run_async([this, root, rel_path, token]() {
		if (!*token) {
			return;
		}
		List<String> args;
		args.push_back("add");
		args.push_back("--");
		args.push_back(rel_path);
		_run_git_in_dir(root, args);
		if (!*token) {
			return;
		}
		Dictionary params = _collect_status_params(root);
		if (!*token) {
			return;
		}
		VSCodeAsync::post_to_main_thread([this, token, params]() {
			if (!*token) {
				return;
			}
			_post_json_payload("git_status_update", params);
		});
	},
			"PMDoTGitStage");
}

void VSCodeGitTracker::unstage_file(const String &p_rel_path) {
	String root = _get_project_root();
	String rel_path = p_rel_path;
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	VSCodeAsync::run_async([this, root, rel_path, token]() {
		if (!*token) {
			return;
		}
		List<String> args;
		args.push_back("reset");
		args.push_back("HEAD");
		args.push_back("--");
		args.push_back(rel_path);
		_run_git_in_dir(root, args);
		if (!*token) {
			return;
		}
		Dictionary params = _collect_status_params(root);
		if (!*token) {
			return;
		}
		VSCodeAsync::post_to_main_thread([this, token, params]() {
			if (!*token) {
				return;
			}
			_post_json_payload("git_status_update", params);
		});
	},
			"PMDoTGitUnstage");
}

void VSCodeGitTracker::commit_changes(const String &p_message) {
	if (p_message.strip_edges().is_empty()) {
		return;
	}
	String root = _get_project_root();
	String message = p_message;
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	VSCodeAsync::run_async([this, root, message, token]() {
		if (!*token) {
			return;
		}
		List<String> args;
		args.push_back("commit");
		args.push_back("-m");
		args.push_back(message);
		_run_git_in_dir(root, args);
		if (!*token) {
			return;
		}
		Dictionary status_params = _collect_status_params(root);
		if (!*token) {
			return;
		}
		Dictionary graph_params = _collect_graph_params(root);
		if (!*token) {
			return;
		}
		VSCodeAsync::post_to_main_thread([this, token, status_params, graph_params]() {
			if (!*token) {
				return;
			}
			_post_json_payload("git_status_update", status_params);
			_post_json_payload("git_graph_update", graph_params);
		});
	},
			"PMDoTGitCommit");
}

void VSCodeGitTracker::open_file_diff(const String &p_rel_path) {
	if (!backend || !backend->is_ready() || p_rel_path.is_empty()) {
		return;
	}
	String clean_rel = p_rel_path.replace("\\", "/").strip_edges();
	if (clean_rel.is_absolute_path() || clean_rel.begins_with("/") || clean_rel.begins_with("..") || clean_rel.contains("/../") || clean_rel.ends_with("/..")) {
		return;
	}
	String root = _get_project_root();
	String rel_path = clean_rel;
	String language = VSCodeBridge::detect_language_id(p_rel_path);
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	VSCodeAsync::run_async([this, root, rel_path, language, token]() {
		if (!*token) {
			return;
		}
		List<String> args;
		args.push_back("show");
		args.push_back("HEAD:" + rel_path);
		int code = 0;
		String original = _run_git_in_dir(root, args, &code);
		if (code != 0) {
			original = "";
		}
		if (!*token) {
			return;
		}
		String full_path = root.path_join(rel_path);
		String modified = FileAccess::get_file_as_string(full_path);
		if (!*token) {
			return;
		}
		VSCodeAsync::post_to_main_thread([this, token, rel_path, original, modified, language]() {
			if (!*token) {
				return;
			}
			open_side_by_side_diff(rel_path, original, modified, language);
		});
	},
			"PMDoTGitDiff");
}

#endif // TOOLS_ENABLED
