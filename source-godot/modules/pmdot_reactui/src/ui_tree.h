#ifdef UI_TREE_H
#define UI_TREE_H
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct UINode {
    int id = 0;
    std::string type;
    std::string props;
    std::string text;
    UINode *parent = nullptr;
    std::vector<UINode *> children;
    virtual ~UINode() = default;
};

class UITree {
    std::unordered_map<int, std::unique_ptr<UINode>> nodes;
    UINode *find(int id);
    void detach(UINode *node);
    void destroy(UINode *node);

public:
    UINode root; // id 0
    bool dirty = false;

    void create_element(int id, const char *type, const char *props);
    void create_text(int id, const char *text);
    void append_child(int parent, int child);
    void insert_before(int parent, int child, int before);
    void remove_child(int parent, int child);
    void update_element(int id, const char *props);
    void update_text(int id, const char *text);
    void commit();
    void clear();
};

#endif