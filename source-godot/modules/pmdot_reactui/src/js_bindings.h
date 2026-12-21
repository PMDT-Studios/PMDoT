
#ifndef JS_BINDINGS_H
#define JS_BINDINGS_H

#include "quickjs.h"
#include "ui_tree.h"

#include <cstdint>

class JSBindings {
private:
    UITree *ui_tree = nullptr;

    static JSBindings *get_instance(JSContext *ctx, JSValue *func_data);

    bool create_element(int id, const char *type, const char *props);
    bool create_text(int id, const char *text);
    bool append_child(int parent, int child);
    bool insert_before(int parent, int child, int before);
    bool remove_child(int parent, int child);
    bool update_element(int id, const char *props);
    bool update_text(int id, const char *text);
    bool commit();

    static JSValue js_create_element(JSContext *, JSValueConst, int, JSValueConst *, int, JSValue *);
    static JSValue js_create_text(JSContext *, JSValueConst, int, JSValueConst *, int, JSValue *);
    static JSValue js_append_child(JSContext *, JSValueConst, int, JSValueConst *, int, JSValue *);
    static JSValue js_insert_before(JSContext *, JSValueConst, int, JSValueConst *, int, JSValue *);
    static JSValue js_remove_child(JSContext *, JSValueConst, int, JSValueConst *, int, JSValue *);
    static JSValue js_update_element(JSContext *, JSValueConst, int, JSValueConst *, int, JSValue *);
    static JSValue js_update_text(JSContext *, JSValueConst, int, JSValueConst *, int, JSValue *);
    static JSValue js_commit(JSContext *, JSValueConst, int, JSValueConst *, int, JSValue *);

public:
    void register_bindings(JSContext *ctx, UITree *p_tree);
    ~JSBindings();
};

#endif
