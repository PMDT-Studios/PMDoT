#ifdef TOOLS_ENABLED

#include "vscode_test_runner.h"

#include "../vscode_async_helper.h"
#include "core/io/dir_access.h"
#include "core/io/json.h"
#include "core/os/os.h"
#include "core/templates/list.h"

void VSCodeTestRunner::attach(WebViewBackend *p_backend) {
	backend = p_backend;
	if (!alive_token || !alive_token->load()) {
		alive_token = std::make_shared<std::atomic<bool>>(true);
	}
}

void VSCodeTestRunner::detach() {
	if (alive_token) {
		alive_token->store(false);
	}
	backend = nullptr;
}

void VSCodeTestRunner::_discover_dir_tests(const String &p_dir, Array &r_tests, const std::atomic<bool> *p_alive) {
	if (p_alive && !p_alive->load()) {
		return;
	}
	Ref<DirAccess> da = DirAccess::open(p_dir);
	if (da.is_null()) {
		return;
	}
	da->list_dir_begin();
	String name = da->get_next();
	while (!name.is_empty()) {
		if (p_alive && !p_alive->load()) {
			break;
		}
		if (name.begins_with(".") || name == "bin" || name == "obj") {
			name = da->get_next();
			continue;
		}
		String full = p_dir.ends_with("/") ? (p_dir + name) : (p_dir + "/" + name);
		if (da->current_is_dir()) {
			_discover_dir_tests(full, r_tests, p_alive);
		} else {
			String lower = name.to_lower();
			if (lower.contains("test") && (lower.ends_with(".cs") || lower.ends_with(".cpp") || lower.ends_with(".tscn"))) {
				Dictionary t;
				t["id"] = full;
				t["name"] = name;
				t["type"] = lower.ends_with(".tscn") ? "integration" : "unit";
				t["status"] = "idle";
				r_tests.push_back(t);
			}
		}
		name = da->get_next();
	}
	da->list_dir_end();
}

void VSCodeTestRunner::discover_tests() {
	if (!backend || !backend->is_ready()) {
		return;
	}
	std::shared_ptr<std::atomic<bool>> token = alive_token;
	VSCodeAsync::run_async([this, token]() {
		if (!*token) {
			return;
		}
		Array tests;
		_discover_dir_tests("res://", tests, token.get());
		if (!*token) {
			return;
		}

		Dictionary engine_unit;
		engine_unit["id"] = "engine://doctest";
		engine_unit["name"] = "PMDoT C++ Core & Module Unit Tests";
		engine_unit["type"] = "unit";
		engine_unit["status"] = "idle";
		tests.push_back(engine_unit);

		VSCodeAsync::post_to_main_thread([this, token, tests]() {
			if (!*token || !backend || !backend->is_ready()) {
				return;
			}
			Dictionary params;
			params["tests"] = tests;
			Dictionary msg;
			msg["method"] = "tests_discovered";
			msg["params"] = params;
			backend->post_message(JSON::stringify(msg));
		});
	},
			"PMDoTDiscoverTests");
}

void VSCodeTestRunner::run_tests(const String &p_suite_filter) {
	if (!backend || !backend->is_ready()) {
		return;
	}
	bool expected = false;
	if (!running.compare_exchange_strong(expected, true)) {
		return;
	}

	String filter = p_suite_filter;
	String exe_path = OS::get_singleton()->get_executable_path();
	std::shared_ptr<std::atomic<bool>> token = alive_token;

	VSCodeAsync::run_async([this, filter, exe_path, token]() {
		String output;
		int exit_code = 0;

		if (*token && (filter == "unit" || filter == "all" || filter == "engine://doctest")) {
			List<String> args;
			args.push_back("--test");
			args.push_back("--headless");
			args.push_back("--test-case=[PMDoT]*");
			OS::get_singleton()->execute(exe_path, args, &output, &exit_code, true);
		}

		VSCodeAsync::post_to_main_thread([this, token, filter, output, exit_code]() {
			running.store(false);
			if (!*token || !backend || !backend->is_ready()) {
				return;
			}
			Dictionary params;
			params["filter"] = filter;
			params["passed"] = (exit_code == 0);
			params["output"] = output.is_empty() ? String("Test run finished with exit code " + itos(exit_code)) : output;
			Dictionary msg;
			msg["method"] = "tests_finished";
			msg["params"] = params;
			backend->post_message(JSON::stringify(msg));
		});
	},
			"PMDoTRunTests");
}

#endif // TOOLS_ENABLED
