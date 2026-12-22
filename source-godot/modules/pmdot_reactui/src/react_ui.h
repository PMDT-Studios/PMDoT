#ifdef REACT_UI_H
#define REACT_UI_H
#include "scene/gui/control.h"
#include "js_runtime.h"
#include "ui_tree.h"

class ReactUI : public Control {
    GDCLASS(ReactUI, Control);

private:
    String bundle_path;
    UITree ui_tree;
    JSRuntimeHost runtime;

protected:
    static void _bind_methods();
    void _notification(int p_what);

public:
    void set_bundle_path(const String &p_path);
    String get_bundle_path() const;
    void on_click(int id);
    void call_function(int id);
    void load_code();
};

#endif