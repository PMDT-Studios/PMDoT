#ifndef PMDOT_VSCODE_TEST_RUNNER_H
#define PMDOT_VSCODE_TEST_RUNNER_H

#ifdef TOOLS_ENABLED

#include "../platform/webview_backend.h"
#include "core/templates/vector.h"
#include "core/variant/array.h"
#include "core/variant/dictionary.h"

#include <atomic>
#include <memory>

class VSCodeTestRunner {
private:
	WebViewBackend *backend = nullptr;
	std::shared_ptr<std::atomic<bool>> alive_token = std::make_shared<std::atomic<bool>>(true);
	std::atomic<bool> running{ false };

	static void _discover_dir_tests(const String &p_dir, Array &r_tests, const std::atomic<bool> *p_alive);

public:
	~VSCodeTestRunner() { detach(); }
	void attach(WebViewBackend *p_backend);
	void detach();
	void discover_tests();
	void run_tests(const String &p_suite_filter);
	bool is_running() const { return running.load(); }
};

#endif // TOOLS_ENABLED

#endif // PMDOT_VSCODE_TEST_RUNNER_H
