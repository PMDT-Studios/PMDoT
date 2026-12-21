#include "react_ui.h"
#include "js_bindings.h"
#include "core/config/engine.h"
#include "core/config/project_settings.h"
#include "core/string/print_string.h"
#include "core/variant/variant.h"
#include "esbuild.h"

/**
 * PMDOT DOC.
 *
 * This class is registered as a Control in Godot.
 * When it enters the scene, it starts the JS runtime (QuickJS) using the pmdot bundle as a base.
 *
 * The first ready to run is the one from the module, and the second one is from the game creator's code, which is attached to this node.
 *
 * This way he can set the path of his .tsx file and load the scene.
 * 
 */

// THIS 2 FIRST FUNCTIONS AND LOAD_CODE IS JUST TO .TSX OF GAME CREATOR
void ReactUI::set_scene_tsx_path(const String &p_path) {
    scene_tsx_path = p_path;
}

String ReactUI::get_scene_tsx_path() const {
    return scene_tsx_path;
}

bool ReactUI::build_bundle_to_disk(const String &p_entry, const String &p_out) {
    String entry = ProjectSettings::get_singleton()->globalize_path(p_entry);
    String out = ProjectSettings::get_singleton()->globalize_path(p_out);

    CharString entry_utf8 = entry.utf8();
    CharString out_utf8 = out.utf8();

    return BuildBundleInDisc(
            const_cast<char *>(entry_utf8.get_data()),
            const_cast<char *>(out_utf8.get_data()));
}

void ReactUI::build_bundle_to_memory(const String &p_entry) {
    source = String();

    String entry = ProjectSettings::get_singleton()->globalize_path(p_entry);
    CharString entry_utf8 = entry.utf8();

    char *result = BuildBundleToMemory(const_cast<char *>(entry_utf8.get_data()));
    if (!result) {
        return String();
    }

    source = String::utf8(result);
    FreeString(result);
}

void ReactUI::load_code() {
    if (!runtime) initialize();

    if (scene_tsx_path.is_empty()) {
        ERR_PRINT("scene_tsx_path is empty!");
        return;
    }

    BuildBundleToMemory(scene_tsx_path);
    if(source.is_empty()){
        ERR_PRINT("Source generate by esbuild is empty");
        return;
    }

    CharString code = source.utf8();
    runtime->load_scene(code.get_data(), code.length());
}

void ReactUI::on_click(int id) {
    if (runtime && runtime->get_context()) runtime->js_on_click(runtime->get_context(), id);
}

void ReactUI::call_function(int id) {
    if (runtime && runtime->get_context()) runtime->js_call_function(runtime->get_context(), id);
}

void ReactUI::_notification(int p_what) {
    if (Engine::get_singleton()->is_editor_hint()) return;

    switch (p_what) {
        case NOTIFICATION_READY:
            initialize();
            set_process(true);
            break;
        case NOTIFICATION_PROCESS:
            if(runtime) runtime->run_pending_jobs();
            // yoga here
            break;
    }
}

// CREATES PMDOT BASE BUNDLE.
void ReactUI::initialize(){
    if(runtime) return;

    pmdot_base_bundle = std::make_unique<PmdotBaseBundle>();
    ui_tree = std::make_unique<UITree>();
    runtime = std::make_unique<JSRuntimeHost>();

    runtime->init(pmdot_base_bundle->get_code(), pmdot_base_bundle->get_length());
    runtime->set_ui_tree(ui_tree);
}

void ReactUI::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_scene_tsx_path", "path"), &ReactUI::set_scene_tsx_path);
    ClassDB::bind_method(D_METHOD("get_scene_tsx_path"), &ReactUI::get_scene_tsx_path);
    ClassDB::bind_method(D_METHOD("build_bundle_to_disk", "entry", "out"), &ReactUI::build_bundle_to_disk);
    ClassDB::bind_method(D_METHOD("on_click", "id"), &ReactUI::on_click);
    ClassDB::bind_method(D_METHOD("call_function", "id"), &ReactUI::call_function);
    ClassDB::bind_method(D_METHOD("load_code"), &ReactUI::load_code);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "scene_tsx_path", PROPERTY_HINT_FILE, "*.tsx"),
            "set_scene_tsx_path", "get_scene_tsx_path");
}