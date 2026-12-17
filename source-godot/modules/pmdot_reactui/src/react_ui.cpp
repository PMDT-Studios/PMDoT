#include "react_ui.h"
#include "js_bindings.h"
#include "core/config/engine.h"
#include "core/io/file_access.h"
#include "core/string/print_string.h"
#include "core/variant/variant.h"
#include "core/object/ref_counted.h"

// THIS 3 FIRST FUNCTIONS IS JUST FO .TSX OF GAME CREATOR
void ReactUI::set_bundle_path(const String &p_path) {
    bundle_path = p_path;
}

String ReactUI::get_bundle_path() const {
    return bundle_path;
}

void ReactUI::load_code() {
    Ref<FileAccess> file = FileAccess::open(bundle_path, FileAccess::READ);

    if(file.is_null()){
        ERR_PRINT("Could not open your .tsx file");
        return;
    }

    String source = file->get_as_text();
    CharString code = source.utf8();

    runtime.load_scene(code.get_data(), code.length());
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