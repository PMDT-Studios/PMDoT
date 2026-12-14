#include "cef_client.h"
#include <unistd.h>
#include "include/cef_browser.h"


bool PMDOTCefClient::initialize_cef(int argc, char **argv) {
	if (cef_initialized) {
		return true;
	}

	CefMainArgs main_args(argc, argv);
	CefSettings settings;
	settings.windowless_rendering_enabled = true;
	settings.multi_threaded_message_loop = false;
	settings.no_sandbox = true;

	cef_initialized = CefInitialize(main_args, settings, nullptr, nullptr);
	return cef_initialized;
}

void PMDOTCefClient::shutdown_cef() {
	if (!cef_initialized) return;
	while(active_browser > 0){
		CefDoMessageLoopWork();
		usleep(10000);
	}

	CefShutdown();
	cef_initialized = false;
}

void PMDOTCefClient::cef_do_work() {
	if (cef_initialized) {
		CefDoMessageLoopWork();
	}
}

void PMDOTCefClient::OnAfterCreated(CefRefPtr<CefBrowser> p_browser) {
	active_browser++;
	browser = p_browser;
}

void PMDOTCefClient::OnBeforeClose(CefRefPtr<CefBrowser> p_browser) {
	if (browser && browser->IsSame(p_browser)) {
		active_browser--;
		browser = nullptr;
	}
}

void PMDOTCefClient::GetViewRect(CefRefPtr<CefBrowser> p_browser, CefRect &rect) {
	rect = view_rect;
}

void PMDOTCefClient::OnPaint(
		CefRefPtr<CefBrowser> p_browser,
		PaintElementType type,
		const RectList &dirtyRects,
		const void *buffer,
		int width,
		int height) {
	if (type != PET_VIEW || !buffer || width <= 0 || height <= 0) {
		return;
	}

	const size_t pixel_count = (size_t)width * (size_t)height;
	frame.resize(pixel_count * 4);

	const uint8_t *src = static_cast<const uint8_t *>(buffer);
	uint8_t *dst = frame.data();
	for (size_t i = 0; i < pixel_count; i++) { // BGRA -> RGBA
		dst[i * 4 + 0] = src[i * 4 + 2];
		dst[i * 4 + 1] = src[i * 4 + 1];
		dst[i * 4 + 2] = src[i * 4 + 0];
		dst[i * 4 + 3] = src[i * 4 + 3];
	}

	frame_w = width;
	frame_h = height;
	new_frame = true;
}

bool PMDOTCefClient::create_browser(int width, int height, const char *url) {
	view_rect = CefRect(0, 0, width > 0 ? width : 1, height > 0 ? height : 1);

	CefWindowInfo window_info;
	window_info.SetAsWindowless(0);

	CefBrowserSettings browser_settings;
	browser_settings.windowless_frame_rate = 60;

	return CefBrowserHost::CreateBrowser(
			window_info,
			this,
			CefString(url),
			browser_settings,
			nullptr,
			nullptr);
}

void PMDOTCefClient::load_url(const char *p_url) {
	if (!browser) return;
	page_loaded = false;
	browser->GetMainFrame()->LoadURL(CefString(p_url));
}

void PMDOTCefClient::set_focus(bool focus) {
	if (!browser) return;
	browser->GetHost()->SetFocus(focus);
}

void PMDOTCefClient::set_visible(bool p_visible){
	if(!browser) return;
	browser->GetHost()->WasHidden(!p_visible);
}

void PMDOTCefClient::close_browser() {
	if (!browser) return;
	browser->GetHost()->CloseBrowser(true);
}

void PMDOTCefClient::set_view_rect(int width, int height) {
	view_rect = CefRect(0, 0, width > 0 ? width : 1, height > 0 ? height : 1);
	if (!browser) return;
	browser->GetHost()->WasResized();
}

bool PMDOTCefClient::take_frame(std::vector<uint8_t> &r_data, int &r_width, int &r_height) {
	if (!new_frame) return false;

	r_data.swap(frame);
	r_width = frame_w;
	r_height = frame_h;
	new_frame = false;
	return true;
}

static CefMouseEvent _make_mouse_event(int x, int y, int modifiers) {
	CefMouseEvent e;
	e.x = x;
	e.y = y;
	e.modifiers = modifiers;
	return e;
}

void PMDOTCefClient::send_mouse_move(int x, int y, bool mouse_leave, int modifiers) {
	if (!browser) return;
	browser->GetHost()->SendMouseMoveEvent(_make_mouse_event(x, y, modifiers), mouse_leave);
}

void PMDOTCefClient::send_mouse_click(int x, int y, int button, bool mouse_up, int click_count, int modifiers) {
	if (!browser) return;
	
	browser->GetHost()->SendMouseClickEvent(
			_make_mouse_event(x, y, modifiers),
			static_cast<CefBrowserHost::MouseButtonType>(button),
			mouse_up,
			click_count);
}

void PMDOTCefClient::send_mouse_wheel(int x, int y, int delta_x, int delta_y, int modifiers) {
	if (!browser) return;
	browser->GetHost()->SendMouseWheelEvent(_make_mouse_event(x, y, modifiers), delta_x, delta_y);
}

void PMDOTCefClient::send_key(int type, int key_code, int native_key_code, unsigned int character, int modifiers) {
	if (!browser)return;

	CefKeyEvent e;
	e.type = static_cast<cef_key_event_type_t>(type);
	e.windows_key_code = key_code;
	e.native_key_code = native_key_code;
	e.character = character;
	e.unmodified_character = character;
	e.modifiers = modifiers;

	browser->GetHost()->SendKeyEvent(e);
}

void PMDOTCefClient::execute_script(const char *js) {
	if (!browser || !page_loaded) {
		queued_scripts.push_back(js);
		return;
	}
	CefRefPtr<CefFrame> f = browser->GetMainFrame();
	f->ExecuteJavaScript(js, f->GetURL(), 0);
}

void PMDOTCefClient::OnLoadStart(CefRefPtr<CefBrowser> p_browser, CefRefPtr<CefFrame> p_frame, TransitionType p_type) {
	if (p_frame->IsMain()) page_loaded = false;
}

void PMDOTCefClient::OnLoadEnd(CefRefPtr<CefBrowser> p_browser, CefRefPtr<CefFrame> p_frame, int p_status) {
	if (!p_frame->IsMain()) return;
	page_loaded = true;
	for (const std::string &js : queued_scripts) {
		p_frame->ExecuteJavaScript(js, p_frame->GetURL(), 0);
	}
	queued_scripts.clear();
}

bool PMDOTCefClient::OnConsoleMessage(CefRefPtr<CefBrowser> p_browser, cef_log_severity_t level,
		const CefString &message, const CefString &source, int line) {
	const std::string text = message.ToString();
	const std::string prefix = "__PMDOT__";
	if (text.rfind(prefix, 0) != 0) return false;
	if (on_message) on_message(text.substr(prefix.size()));
	return true;
}

void PMDOTCefClient::resize_browser(int width, int height){
	if(!browser) return;

	view_rect = CefRect(
        0,
        0,
        width > 0 ? width : 1,
        height > 0 ? height : 1
    );

	browser->GetHost()->WasResized();
}

int PMDOTCefClient::execute_subprocess(int argc, char **argv) {
	CefMainArgs args(argc, argv);
	return CefExecuteProcess(args, nullptr, nullptr);
}