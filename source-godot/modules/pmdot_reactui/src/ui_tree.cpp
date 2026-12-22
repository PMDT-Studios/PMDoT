#include "ui_tree.h"
#include "core/string/print_string.h"
#include "core/variant/variant.h"
using namespace std;

UINode *UITree::find(int id) {
	if (id == 0) return &root;	
	auto it = nodes.find(id);
	return it == nodes.end() ? nullptr : it->second.get();
}

void UITree::detach(UINode *node) {
    if (!node->parent) return;
    auto &list = node->parent->children;
    list.erase(remove(list.begin(), list.end(), node), list.end());
    node->parent = nullptr;
}

void UITree::destroy(UINode *node){
    for (UINode *child : node->children) destroy(child);
    nodes.erase(node->id);
}

static Dictionary parse_props(const char *json) {
    return JSON::parse_string(String::utf8(json));
}

void UITree::create_element(int id, const char *type, const char *props) {
	if (nodes.contains(id)) return;

	const string type_str = type;
	unique_ptr<UINode> node;

	if (type_str == "ui-view") {
		node = make_unique<UIView>();
	} else if (type_str == "ui-text") {
		node = make_unique<UIText>();
	} else if (type_str == "ui-scroll") {
		node = make_unique<UIScroll>();
	} else if (type_str == "ui-image") {
		node = make_unique<UIImage>();
	} else if (type_str == "ui-custom-shader") {
		node = make_unique<UICustomShader>();
	} else {
		ERR_PRINT(vformat("Does not exist for the type \n 
			FUNCTION: create_element \n"));
		return;
	}

	node->id = id;
	node->fill_props(parse_props(props));
	nodes[id] = move(node);
}

void UITree::append_child(int parent, int child){
	UINode *parent_node = find(parent);

	if(!parent_node){
		ERR_PRINT(vformat("Parent node doesn't exist! \n 
			FUNCTION: append_child \n 
			Parent ID: %d \n
			Child ID: %d \n", parent, child));
		return;
	}

	UINode *child_node = find(child);

    if (!child_node) {
        ERR_PRINT(vformat("Child node doesn't exist! \n 
			FUNCTION: append_child \n 
			Parent ID: %d \n
			Child ID: %d \n", parent, child));
        return;
    }

    detach(child_node);
    child_node->parent = parent_node;
	parent_node->children.push_back(child_node);
}


void UITree::insert_before(int parent, int child, int before){
	UINode *parent_node = find(parent);
	if(!parent_node){
		ERR_PRINT(vformat("Parent node doesn't exist! \n 
			FUNCTION: insert_before \n 
			Parent ID: %d \n
			Child ID: %d \n
			Before Node ID: %d", parent, child, before));
		return;
	}

	UINode *child_node = find(child);
	if(!child_node){
		ERR_PRINT(vformat("Child node doesn't exist! \n 
			FUNCTION: insert_before \n 
			Parent ID: %d \n
			Child ID: %d \n
			Before Node ID: %d", parent, child, before));
		return;
	}

	UINode *before_node = find(before);
	if(!child_node){
		ERR_PRINT(vformat("before node doesn't exist! \n 
			FUNCTION: insert_before \n 
			Parent ID: %d \n
			Child ID: %d \n
			Before Node ID: %d", parent, child, before));
		return;
	}

	detach(child_node);
	child_node->parent = parent_node;

	auto &children = parent_node->children;

	children.insert(std::find(children.begin(), children.end(), before_node), child_node);
}

void UITree::remove_child(int parent, int child){
	UINode *parent_node = find(parent);

	if(!parent_node){
		ERR_PRINT(vformat("Parent node doesn't exist! \n 
			FUNCTION: remove_child \n 
			Parent ID: %d \n
			Child ID: %d \n", parent, child));
		return;
	}

	UINode *child_node = find(child);

    if (!child_node || child_node == &root) {
        ERR_PRINT(vformat("Child node doesn't exist! \n 
			FUNCTION: remove_child \n 
			Parent ID: %d \n
			Child ID: %d \n", parent, child));
        return;
    }

	detach(child_node);
	destroy(child_node);
}

void UITree::update_element(int id, const char *props){
	UINode *node = find(id);

	if(!node){
		ERR_PRINT(vformat("Node doesn't exist! \n 
			FUNCTION: update_element \n"));
		return;
	}

	node->fill_props(parse_props(props));
}

// NOT USED -> TEXT IS CREATE IN CREATE_ELEMENT
void UITree::create_text(int id, const char *text) {}

// NOT USED -> UPDATE ELEMENT UPDATE THIS
void UITree::update_text(int id, const char *text) {}

void UITree::commit(){
	dirty = true;
	print_tree();
}

void UITree::clear(){
	root.children.clear();
	nodes.clear();
	disty = true;
}


void print_tree() const {
    for (const auto& [id, node_ptr] : nodes) {
        print_line("Key (ID): ", id);
    }
}