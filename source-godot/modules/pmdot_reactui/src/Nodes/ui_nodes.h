#ifndef UI_NODES_H
#define UI_NODES_H

#include "core/math/color.h"
#include "core/string/ustring.h"
#include "core/variant/dictionary.h"
#include "core/variant/variant.h"
#include <vector>

using namespace std;

class UINode {
public:
	int id = 0;
	bool has_call_function = false;
	UINode *parent = nullptr;
	vector<UINode *> children;

	virtual void fill_props(const Dictionary &p) {
		has_call_function = p.has("callFunction");
	}

	virtual ~UINode() = default;
};

class UIView : public UINode {
public:
	int width = -1;
	int height = -1;
	Color color = Color(0, 0, 0, 0);
	int padding = 0;
	int margin = 0;
	int gap = 0;
	String direction = "column";
	String align = "start";
	String justify = "start";
	bool disable = false;
	bool has_on_click = false;

	void fill_props(const Dictionary &p) override;
};

class UIText : public UINode {
public:
	String text;
	Color color = Color(0, 0, 0, 0);
	int font_size = 16;
	String font_family = "";
	String font_weight = "normal";
	String text_align = "left";

	void fill_props(const Dictionary &p) override;
};

class UIScroll : public UINode {
public:
	int width = -1;
	int height = -1;
	String direction = "vertical";
	int scroll_x = 0;
	int scroll_y = 0;
	bool scrollbar_visible = false;

	void fill_props(const Dictionary &p) override;
};

class UIImage : public UINode {
public:
	String source = "";
	int width = -1;
	int height = -1;
	String fit = "contain";
	float opacity = 1.0f;

	void fill_props(const Dictionary &p) override;
};

class UICustomShader : public UINode {
public:
	String shader = "";
	Dictionary uniforms;

	void fill_props(const Dictionary &p) override;
};

#endif // UI_NODES_H