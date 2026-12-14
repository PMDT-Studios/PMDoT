#ifdef LINUXBSD_ENABLED
#include "webview_linux.h"
#include "webview_node.h"
#include "core/input/input_event.h"
#include "core/io/dir_access.h"
#include "core/os/os.h"
#include "core/io/json.h"
#include <cstring>
#include <vector>

//ADD THIS BECAUSE THIS ERR NAME IS USED BY GODOT AND CEF
//SO THIS CAUSES CONFLICT
//THIS IS RENAMED AND AFTER THE INCLUS THE RENAME IS TAKE OF.
//SEE MORE IN https://gcc.gnu.org/onlinedocs/gcc/Push_002fPop-Macro-Pragmas.html?utm_source
//corrige esse ingles ai matheus <3 amo voce -
#define ERR_FILE_NOT_FOUND CEF_ERR_FILE_NOT_FOUND
#define ERR_OUT_OF_MEMORY CEF_ERR_OUT_OF_MEMORY

#include "cef_suporter/cef_client.h"

#undef ERR_FILE_NOT_FOUND
#undef ERR_OUT_OF_MEMORY

static String _resolve_monaco_directory() {
	String exe_dir = OS::get_singleton()->get_executable_path().get_base_dir();
	String packaged = exe_dir.path_join("pmdot_vscode_ide");
	if (DirAccess::exists(packaged)) {
		return packaged;
	}
	String dev_path = exe_dir.get_base_dir().path_join("modules/pmdot_vscode/thirdparty/monaco-editor");
	if (DirAccess::exists(dev_path)) {
		return dev_path;
	}
	String cwd_path = OS::get_singleton()->get_resource_dir().path_join("../source-godot/modules/pmdot_vscode/thirdparty/monaco-editor");
	if (DirAccess::exists(cwd_path)) {
		return cwd_path;
	}
	return dev_path;
}

int pmdot_cef_run_subprocess() {
	std::vector<CharString> storage;
	storage.push_back(OS::get_singleton()->get_executable_path().utf8());
	bool is_child = false;
	for (const String &a : OS::get_singleton()->get_cmdline_args()) {
		if (a.begins_with("--type=")) {
			is_child = true;
		}
		storage.push_back(a.utf8());
	}

	if (!is_child) return -1;

	std::vector<char *> argv;
	for (CharString &s : storage) {
		argv.push_back(const_cast<char *>(s.get_data()));
	}
	argv.push_back(nullptr);

	return PMDOTCefClient::execute_subprocess((int)storage.size(), argv.data());
}

WebViewLinux::WebViewLinux() {
	client = new PMDOTCefClient(); 
	client->AddRef();

	client->on_message = [this](const std::string &msg) {
		if (message_callback) message_callback(String::utf8(msg.c_str()));
	};

	webview_node = memnew(WebViewNode);
    webview_node->set_backend(this);
}

WebViewLinux::~WebViewLinux() {
	shutdown();
	if (!client) return;
	client->Release();
	client->on_message = nullptr;
	client = nullptr;
}

bool WebViewLinux::initialize(int64_t p_native_window_handle, const Rect2i &p_bounds) {
	std::vector<CharString> storage;
	storage.push_back(OS::get_singleton()->get_executable_path().utf8());
	for (const String &a : OS::get_singleton()->get_cmdline_args()) {
		storage.push_back(a.utf8());
	}

	std::vector<char *> argv;
	for (CharString &s : storage) {
		argv.push_back(const_cast<char *>(s.get_data()));
	}
	argv.push_back(nullptr);

	if (!PMDOTCefClient::initialize_cef((int)storage.size(), argv.data())) {
		return false;
	}

	String url = "file://" + _resolve_monaco_directory().path_join("index.html");
	return client->create_browser(p_bounds.size.x, p_bounds.size.y, url.utf8().get_data());
}

void WebViewLinux::do_process(){
	if (!client) return;

	PMDOTCefClient::cef_do_work();

	if (!ready && client->is_browser_saved()) {
		ready = true;
		Vector2 sz = webview_node->get_size();
		client->set_view_rect(sz.x, sz.y); 
	}

	if (ready) {
		webview_node->_update_texture();
	}
}

bool WebViewLinux::take_frame(std::vector<uint8_t> &frame, int &w, int &h){
	return client->take_frame(frame, w, h);
}

void WebViewLinux::set_bounds(const Rect2i &p_bounds) {
	if (!client) return;
	client->set_view_rect(p_bounds.size.x, p_bounds.size.y);
}

void WebViewLinux::set_visible(bool p_visible) {
	if(!client) return;
	webview_node->set_visible(p_visible);
	client->set_visible(p_visible);
}

void WebViewLinux::set_focus(bool p_focus){
	if(!client) return;
	client->set_focus(p_focus);
}

void WebViewLinux::navigate(const String &p_url) {
	CharString url = p_url.utf8();
	client->load_url(url.get_data());
}

void WebViewLinux::set_view_client_rect(int w, int h){
	if(!client) return;
	client->set_view_rect(w, h);
}

void WebViewLinux::set_message_callback(MessageCallback p_callback) {
	message_callback = p_callback;
}


void WebViewLinux::execute_script(const String &p_js) {
	if (!client) return;
	client->execute_script(p_js.utf8().get_data());
}

void WebViewLinux::post_message(const String &p_json) {
	Ref<JSON> json;
	json.instantiate();
	ERR_FAIL_COND_MSG(json->parse(p_json) != OK, "post_message: JSON invalido.");
	execute_script("window.chrome.webview.dispatch(" + p_json + ");");
}

// ----------------------

void WebViewLinux::shutdown() {
	ready = false;
	if (!client) return;
	client->close_browser();
}

WebViewBackend *WebViewBackend::create() {
	return memnew(WebViewLinux);
}


// MOUSE ANB KEYBOARD

void WebViewLinux::send_mouse_move(int x, int y, bool mouse_leave, int mods) {
    if (!client) return;
    client->send_mouse_move(x, y, mouse_leave, mods);
}

void WebViewLinux::send_mouse_click(int x, int y, int button, bool mouse_up, int click_count, int mods) {
    if (!client) return;
    client->send_mouse_click(x, y, button, mouse_up, click_count, mods);
}

void WebViewLinux::send_mouse_wheel(int x, int y, int delta_x, int delta_y, int mods) {
    if (!client) return;
    client->send_mouse_wheel(x, y, delta_x, delta_y, mods);
}

void WebViewLinux::send_key(int type, int key_code, int physical_key_code, unsigned int character, int mods) {
    if (!client) return;
    client->send_key(type, key_code, physical_key_code, character, mods);
}

Control *WebViewLinux::get_view_node() {
    return webview_node;
}

#endif // LINUXBSD_ENABLED