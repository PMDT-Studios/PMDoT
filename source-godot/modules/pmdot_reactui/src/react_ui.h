#ifndef REACT_UI_H
#define REACT_UI_H
#include "scene/gui/control.h"
#include "js_runtime.h"
#include "ui_tree.h"
#include <memory>

class ReactUI : public Control {
    GDCLASS(ReactUI, Control);

private:
    String scene_tsx_path;
    String source;   // JS gerado pelo esbuild, em memória

    std::unique_ptr<PmdotBaseBundle> pmdot_base_bundle;
    std::unique_ptr<UITree> ui_tree;
    std::unique_ptr<JSRuntimeHost> runtime;

    void build_bundle_to_memory(const String &p_entry);

protected:
    static void _bind_methods();
    void _notification(int p_what);

public:
    void set_scene_tsx_path(const String &p_path);
    String get_scene_tsx_path() const;
    bool build_bundle_to_disk(const String &p_entry, const String &p_out);
    void on_click(int id);
    void call_function(int id);
    void load_code();
    void initialize();
};

#endif