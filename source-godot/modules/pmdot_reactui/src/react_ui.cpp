#include "react_ui.h"
#include "js_bindings.h"
#include "core/config/engine.h"
#include "core/io/file_access.h"

void ReactUI::set_bundle_path(const String &p_path) {
    bundle_path = p_path;
}

String ReactUI::get_bundle_path() const {
    return bundle_path;
}

void ReactUI::load_code() {
    //Implement
}

void ReactUI::on_click(int id) {
    if (runtime.get_context()) js_on_click(runtime.get_context(), id);
}

void ReactUI::call_function(int id) {
    if (runtime.get_context()) js_call_function(runtime.get_context(), id);
}

void ReactUI::_notification(int p_what) {
    if (Engine::get_singleton()->is_editor_hint()) return;

    switch (p_what) {
        case NOTIFICATION_READY:
            load_code();
            set_process(true);
            break;
        case NOTIFICATION_PROCESS:
            runtime.run_pending_jobs();
            // yoga here
            break;
    }
}

void ReactUI::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_bundle_path", "path"), &ReactUI::set_bundle_path);
    ClassDB::bind_method(D_METHOD("get_bundle_path"), &ReactUI::get_bundle_path);
    ClassDB::bind_method(D_METHOD("on_click", "id"), &ReactUI::on_click);
    ClassDB::bind_method(D_METHOD("call_function", "id"), &ReactUI::call_function);
    ClassDB::bind_method(D_METHOD("load_code"), &ReactUI::load_code);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "bundle_path", PROPERTY_HINT_FILE, "*.js"),
            "set_bundle_path", "get_bundle_path");
}