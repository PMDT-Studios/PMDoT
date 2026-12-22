#ifndef UI_TREE_H
#define UI_TREE_H

#include "core/string/print_string.h"
#include "core/variant/variant.h"
#include "Nodes/ui_nodes.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

class UITree {
    unordered_map<int, unique_ptr<UINode>> nodes;
    UINode *find(int id);
    void detach(UINode *node);
    void destroy(UINode *node);

public:
    UINode root;
    bool dirty = false;

    void create_element(int id, const char *type, const char *props);
    void create_text(int id, const char *text);
    void append_child(int parent, int child);
    void insert_before(int parent, int child, int before);
    void remove_child(int parent, int child);
    void update_element(int id, const char *props);
    void update_text(int id, const char *text);
    void print_tree_for_debug();
    void commit();
    void clear();
};

#endif