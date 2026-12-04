#ifdef TOOLS_ENABLED

#include "vscode_editor_dock.h"

#include "core/io/dir_access.h"
#include "core/object/callable_method_pointer.h"
#include "core/object/script_language.h"
#include "editor/editor_file_system.h"
#include "editor/editor_node.h"
#include "scene/gui/label.h"
#include "scene/main/window.h"
#include "servers/display_server.h"

void VSCodeEditorDock::_bind_methods() {
}

void VSCodeEditorDock::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (!fs_signal_connected && EditorFileSystem::get_singleton()) {
				EditorFileSystem::get_singleton()->connect("filesystem_changed", callable_mp(this, &VSCodeEditorDock::_on_filesystem_changed), CONNECT_DEFERRED);
				fs_signal_connected = true;
			}
		} break;
		case NOTIFICATION_READY: {
			set_process(false);
		} break;
		case NOTIFICATION_PROCESS: {
			perf_profiler.poll_and_push(bridge.get_active_file_path(), is_visible_in_tree());
		} break;
		case NOTIFICATION_RESIZED:
		case NOTIFICATION_MOVED_IN_PARENT: {
			_sync_bounds();
		} break;
		case NOTIFICATION_VISIBILITY_CHANGED: {
			bool vis = is_visible_in_tree();
			set_process(vis);
			if (vis) {
				_ensure_backend_initialized();
				callable_mp(this, &VSCodeEditorDock::_sync_bounds).call_deferred();
				if (backend && bridge.is_js_ready()) {
					bridge.refresh_project_tree();
				}
			}
			if (backend) {
				backend->set_visible(vis);
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (fs_signal_connected && EditorFileSystem::get_singleton()) {
				EditorFileSystem::get_singleton()->disconnect("filesystem_changed", callable_mp(this, &VSCodeEditorDock::_on_filesystem_changed));
				fs_signal_connected = false;
			}
			set_process(false);
			bridge.detach();
			git_tracker.detach();
			devex_hub.detach();
			if (backend) {
				backend->shutdown();
			}
		} break;
	}
}

void VSCodeEditorDock::_on_filesystem_changed() {
	if (backend && bridge.is_js_ready()) {
		bridge.refresh_project_tree();
	}
}

void VSCodeEditorDock::_ensure_backend_initialized() {
	if (backend || !is_inside_tree()) {
		return;
	}

	backend = WebViewBackend::create();
	backend = WebViewBackend::create();

	if (!backend) {
	    return;
	}

	Rect2 rect = webview_container->get_global_rect();
	Rect2i bounds(
	        rect.position.x,
	        rect.position.y,
	        MAX(1, int(rect.size.x)),
	        MAX(1, int(rect.size.y)));

	int64_t native_handle = 0;

	#ifdef WINDOWS_ENABLED

	Window *win = get_window();
	if (win) {
	    native_handle = DisplayServer::get_singleton()->window_get_native_handle(
	            DisplayServer::WINDOW_HANDLE,
	            win->get_window_id());
	}

	#endif

	#ifdef LINUXBSD_ENABLED

	if (Control *view = backend->get_view_node()) {
	    webview_container->add_child(view);
	    view->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	}

	#endif

	if (!backend->initialize(native_handle, bounds)) {
	    backend->shutdown();
	    memdelete(backend);
	    backend = nullptr;
	    return;
	}

	backend->set_visible(is_visible_in_tree());
	bridge.attach(backend);
	lsp_manager.attach(backend);
	dap_client.attach(backend);
	test_runner.attach(backend);
	diagnostic_hub.attach(backend);
	perf_profiler.attach(backend);
	git_tracker.attach(backend);
	devex_hub.attach(backend);

	bridge.set_custom_handler([this](const String &p_method, const Dictionary &p_params) {
		if (p_method == "dap_toggle_breakpoint") {
			dap_client.toggle_breakpoint(p_params.get("path", ""), int(p_params.get("line", 1)));
		} else if (p_method == "dap_command") {
			String cmd = p_params.get("command", "");
			if (cmd == "continue") dap_client.continue_execution();
			else if (cmd == "step_over") dap_client.step_over();
			else if (cmd == "step_into") dap_client.step_into();
			else if (cmd == "step_out") dap_client.step_out();
		} else if (p_method == "test_discover_req") {
			test_runner.discover_tests();
		} else if (p_method == "test_run_req") {
			test_runner.run_tests(p_params.get("filter", "all"));
		} else if (p_method == "git_status_req") {
			git_tracker.refresh_status();
		} else if (p_method == "git_graph_req") {
			git_tracker.refresh_graph();
		} else if (p_method == "git_stage_req") {
			git_tracker.stage_file(p_params.get("path", ""));
		} else if (p_method == "git_unstage_req") {
			git_tracker.unstage_file(p_params.get("path", ""));
		} else if (p_method == "git_commit_req") {
			git_tracker.commit_changes(p_params.get("message", ""));
		} else if (p_method == "git_diff_req") {
			git_tracker.open_file_diff(p_params.get("path", ""));
		} else if (p_method == "open_url_req") {
			devex_hub.open_external_url(p_params.get("url", ""));
		} else if (p_method == "scene_graph_req") {
			devex_hub.scan_scene_bindings();
		} else if (p_method == "todos_req") {
			devex_hub.scan_todos();
		} else if (p_method == "logs_clear_req") {
			devex_hub.clear_logs();
		}
	});

	bridge.set_ready_callback([this]() {
		lsp_manager.apply_editor_settings();
		git_tracker.refresh_status();
	});

	bridge.set_dirty_callback([this](const String &p_path, bool p_dirty) {
		if (status_label) {
			String marker = p_dirty ? " *" : "";
			status_label->set_text("PMDoT VS Code IDE | " + p_path + marker);
		}
	});
	
	prewarmed = true;
}

void VSCodeEditorDock::_sync_bounds() {
	if (!backend || !webview_container || !is_visible_in_tree()) {
		return;
	}
	Rect2 rect = webview_container->get_global_rect();
	Rect2i bounds(rect.position.x, rect.position.y, MAX(1, int(rect.size.x)), MAX(1, int(rect.size.y)));
	backend->set_bounds(bounds);
}

void VSCodeEditorDock::prewarm() {
	if (prewarmed) {
		return;
	}
	_ensure_backend_initialized();
}

void VSCodeEditorDock::set_ide_visible(bool p_visible) {
	const bool was_visible = is_visible();
	set_visible(p_visible);
	set_process(p_visible && is_visible_in_tree());
	if (p_visible) {
		_ensure_backend_initialized();
		callable_mp(this, &VSCodeEditorDock::_sync_bounds).call_deferred();
	}
	// Avoid redundant backend->set_visible() (double TrySuspend/Resume) when set_visible() already fired NOTIFICATION_VISIBILITY_CHANGED.
	if (backend && was_visible == p_visible) {
		backend->set_visible(p_visible);
	}
}

bool VSCodeEditorDock::open_script(const String &p_res_path) {
	_ensure_backend_initialized();
	if (status_label) {
		status_label->set_text("PMDoT VS Code IDE | " + p_res_path);
	}
	return bridge.open_file(p_res_path);
}

VSCodeEditorDock::VSCodeEditorDock() {
	set_v_size_flags(SIZE_EXPAND_FILL);
	set_h_size_flags(SIZE_EXPAND_FILL);

	webview_container = memnew(Control);
	webview_container->set_v_size_flags(SIZE_EXPAND_FILL);
	webview_container->set_h_size_flags(SIZE_EXPAND_FILL);
	add_child(webview_container);

	status_label = memnew(Label);
	status_label->set_text("PMDoT VS Code IDE (Monaco) | Ready");
	add_child(status_label);
}

VSCodeEditorDock::~VSCodeEditorDock() {
	bridge.detach();
	git_tracker.detach();
	devex_hub.detach();
	test_runner.detach();
	if (backend) {
		backend->shutdown();
		memdelete(backend);
		backend = nullptr;
	}
}

PMDoTVSCodeEditorPlugin::PMDoTVSCodeEditorPlugin() {
	VSCodeLSPManager::register_editor_settings();
	if (EditorNode::get_singleton() && EditorNode::get_singleton()->get_main_screen_control()) {
		dock = memnew(VSCodeEditorDock);
		dock->hide();
		EditorNode::get_singleton()->get_main_screen_control()->add_child(dock);
	}
}

PMDoTVSCodeEditorPlugin::~PMDoTVSCodeEditorPlugin() {
}

bool PMDoTVSCodeEditorPlugin::handles(Object *p_object) const {
	return Object::cast_to<Script>(p_object) != nullptr;
}

void PMDoTVSCodeEditorPlugin::edit(Object *p_object) {
	Script *scr = Object::cast_to<Script>(p_object);
	if (scr && dock && !scr->get_path().is_empty()) {
		dock->open_script(scr->get_path());
	}
}

void PMDoTVSCodeEditorPlugin::make_visible(bool p_visible) {
	if (dock) {
		dock->set_ide_visible(p_visible);
	}
}

#endif // TOOLS_ENABLED
