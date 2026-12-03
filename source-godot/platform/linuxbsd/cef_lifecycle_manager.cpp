#include "cef_lifecycle_manager.h"
#include <cstdlib>
#include "webview_linux.h"

void CEFLifeCycleManager::initialize_cef(int argc, const char* const argv[]){
    CefMainArgs main_args(argc, argv);
    CefRefPtr<CefApp> cef_app;

    int exit_code = CefExecuteProcess(main_args, cef_app, nullptr);

    if (exit_code >= 0) {
        return InitResult::SUBPROCESS_EXIT;
    }

    CefSettings cef_settings;
    cef_settings.multi_threaded_message_loop = false;

    if (!CefInitialize(main_args, cef_settings, cef_app, nullptr)) {
        return InitResult::FAILED;
    }

    return InitResult::SUCCESS;
}

void CEFLifeCycleManager::shutdown_cef(){
    while(MyCefClient::get_active_browser() >= 0){
		CefDoMessageLoopWork();
		usleep(10000); // 10ms to not stop CPU in closure
	}

	CefShutdown();
}