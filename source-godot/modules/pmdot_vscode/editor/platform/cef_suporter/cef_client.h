#ifndef CEF_CLIENT_H
#define CEF_CLIENT_H

#include "include/cef_app.h"
#include "include/cef_client.h"
#include "include/cef_render_handler.h"
#include "include/cef_display_handler.h"
#include "include/cef_load_handler.h"
#include <functional>
#include <string>
#include <vector>

class PMDOTCefClient : public CefDisplayHandler, public CefLoadHandler public CefClient, public CefRenderHandler, public CefLifeSpanHandler{
private:
    CefRefPtr<CefBrowser> browser;
    CefRect view_rect = CefRect(0, 0, 1, 1);

    std::vector<uint8_t> frame;
    int frame_w = 0;
    int frame_h = 0;
    bool new_frame = false;

    bool page_loaded = false;
    std::vector<std::string> queued_scripts;

    //We need browser count to count how many browser we have when close godot
    //In CEF doc in life cicle we have to run CefRunMessageloop
    //But we dont use that, so when we close godot
    //We need to close the browsers that are still open to not crash
    //This we do with while in main();
    static inline int active_browser = 0;
    static inline bool cef_initialized = false;

public:
	PMDOTCefClient() = default;

	static bool initialize_cef(int argc, char **argv);
	static bool is_cef_initialized() { return cef_initialized; }
	static void shutdown_cef();
	static void cef_do_work();

	CefRefPtr<CefRenderHandler> GetRenderHandler() override { return this; }
    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }
    CefRefPtr<CefDisplayHandler> GetCefDisplayHandler() override { return this; }
    CefRefPtr<CefLoadHandler> GetCefLoadHandler() override { return this; }

	virtual void GetViewRect(CefRefPtr<CefBrowser> browser, CefRect &rect) override;
	void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
	void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;
	void OnPaint(
			CefRefPtr<CefBrowser> browser,
			PaintElementType type,
			const RectList &dirtyRects,
			const void *buffer,
			int width,
			int height)
        override;
    bool OnConsoleMessage(CefRefPtr<CefBrowser> p_browser, cef_log_severity_t level,
    						const CefString &message, const CefString &source, int line) override;
    void OnLoadStart(CefRefPtr<CefBrowser> p_browser, CefRefPtr<CefFrame> p_frame, TransitionType p_type) override;
    void OnLoadEnd(CefRefPtr<CefBrowser> p_browser, CefRefPtr<CefFrame> p_frame, int p_status) override;
    std::function<void(const std::string &)> on_message;

	void set_view_rect(int w, int h);
	bool is_browser_saved() const { return browser != nullptr; }

	bool create_browser(int width, int height, const char *url);
	void load_url(const char *url);

	void send_mouse_move(int x, int y, bool mouse_leave, int modifiers);
	void send_mouse_click(int x, int y, int button, bool mouse_up, int click_count, int modifiers);
	void send_mouse_wheel(int x, int y, int delta_x, int delta_y, int modifiers);
	void send_key(int type, int key_code, int native_key_code, unsigned int character, int modifiers);
	void set_focus(bool focus);
	void set_visible(bool p_visible);

	void resize_browser(int width, int height);
	void close_browser();

	bool take_frame(std::vector<uint8_t> &r_data, int &r_width, int &r_height);

	void execute_script(const char *js);

	static int execute_subprocess(int argc, char **argv);

    IMPLEMENT_REFCOUNTING(PMDOTCefClient);
};


#endif