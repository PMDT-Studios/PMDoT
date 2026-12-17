#include "ui_tree.h"
#include "core/string/print_string.h"
using namespace std;

void UITree::detach(UINode *node) {
    if (!node->parent) return;
    auto &list = node->parent->children;
    list.erase(std::remove(list.begin(), list.end(), node), list.end());
    node->parent = nullptr;
}

void UITree::destroy(UINode *node){
    for (UINode *child : node->children) destroy(child);
    nodes.erase(node->id);
}

static Dictionary parse_props(const char *json) {
    return JSON::parse_string(String::utf8(json));
}

void create_element(int id, const char *type, const char *props) {
	if (nodes.contains(id)) return;

	string_view type_str(type);
	UINode *node = nullptr; 

	if (type_str == "ui_view") {
		node = new UIView();
	} else if (type_str == "ui_text") {
		node = new UIText();
	} else if (type_str == "ui_scroll") {
		node = new UIScroll();
	} else if (type_str == "ui_image") {
		node = new UIImage();
	} else if (type_str == "ui_custom_shader") {
		node = new UICustomShader();
	} else {
		print_line("Invalid node");
		return;
	}

	node->id = id;
	node->fill_props(parse_props(props));
	nodes[id] = node;
}

void UITree::append_child(int parent, int child){
	//take the parent node and add child node as a child;
}



// NOT USED -> TEXT IS CREATE IN CREATE_ELEMENT
void UITree::create_text(int id, const char *text) {}

void UITree::update_text(int id, const char *text) {} //Not used, update element update this

void UITree::commit(){
	disty = true;
}

