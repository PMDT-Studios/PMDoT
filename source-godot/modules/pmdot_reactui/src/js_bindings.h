#ifndef JS_BINDINGS_H
#define JS_BINDINGS_H

#include "quickjs.h"
#include "ui_tree.h"

#include <memory>

class JSBindings{
private:
    UITree *ui_tree = nullptr;

public:
    void register_bindings(JSContext *ctx, UITree *tree);
    void js_on_click(JSContext *ctx, int id);
    void js_call_function(JSContext *ctx, int id);
    ~JSBindings();
};

#endif