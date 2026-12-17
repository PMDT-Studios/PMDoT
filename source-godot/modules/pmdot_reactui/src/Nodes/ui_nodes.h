#ifndef UI_NODES_H
#define UI_NODES_H

#include "core/math/color.h"
#include "core/string/ustring.h"
#include "core/variant/dictionary.h"
#include <vector>


using namespace std;

class UINode{
public:

	int id = 0;
	bool has_call_function = false;
	UINode *parent = nullptr;
	vector<UINode *> childrens;

	virtual void fill_props(const Dictionary &p) {
		has_call_function = p.has("callFunction");
	}

	virtual ~UINode() = default;

}


class UIView : public UINode{
public:
	int width = -1;
	int height = -1;
	Color color = Color(0, 0, 0, 0);
	int padding = 0;
	int margin = 0;
	int gap = 0;
	String direction = "column";
	String align = "start;"
	String justify = "start";
	bool disable = false;
	bool has_on_click = false;
}


class UIText : public UINode{
private:
	String text;
	Color color = Color(0, 0, 0, 0);
	String text;
	int fontSize = 16;
	String fontFamily = "";
	String fontWeight = "normal";
	String fontAlign = "left";

	String get_full_text() const;

	void fill_props(const Dictionary &p) override;
}


class UIScroll : public UINode{
private:
	int width = -1;
	int height = -1;
	String direction = "vertical";
	int scroll_x = 0;
	int scroll_y = 0;
	bool scrollBarVisible = false;

	void fill_props(const Dictionary &p) override;
}


class UIImage : public UINode{
private:
	String source = "";
	int width = -1;
	int height = -1;
	String fit = "contain";
	int opacity = 1;

	void fill_props(const Dictionary &p) override;
}


class UICustomShader : public UINode{
private:
	String shader = "";
	Dictionary uniforms;

	void fill_props(const Dictionary &p) override;
}



#endif