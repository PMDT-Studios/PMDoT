#include "ui_nodes.h"

void UIView::fill_props(const Dictionary &p) {
	UINode::fill_props(p);
	width = p.get("width", -1);
	height = p.get("height", -1);
	color = Color::from_string(p.get("backgroundColor", ""), Color(0, 0, 0, 0));
	padding = p.get("padding", 0);
	margin = p.get("margin", 0);
	gap = p.get("gap", 0);
	direction = p.get("direction", "column");
	align = p.get("align", "start");
	justify = p.get("justify", "start");
	disable = p.get("disable", false);
	has_on_click = p.has("onClick");
}

void UIText::fill_props(const Dictionary &p) {
	UINode::fill_props(p);
	text = p.get("text", "");
	color = Color::from_string(p.get("color", ""), Color(1, 1, 1, 1));
	font_size = p.get("fontSize", 16);
	font_family = p.get("fontFamily", "");
	font_weight = p.get("fontWeight", "normal");
	text_align = p.get("textAlign", "left");
}

void UIScroll::fill_props(const Dictionary &p) {
	UINode::fill_props(p);
	width = p.get("width", -1);
	height = p.get("height", -1);
	direction = p.get("direction", "vertical");
	scroll_x = p.get("scrollX", 0);
	scroll_y = p.get("scrollY", 0);
	scrollbar_visible = p.get("scrollbarVisible", true);
}

void UIImage::fill_props(const Dictionary &p) {
	UINode::fill_props(p);
	source = p.get("source", "");
	width = p.get("width", -1);
	height = p.get("height", -1);
	fit = p.get("fit", "contain");
	opacity = p.get("opacity", 1.0f);
}

void UICustomShader::fill_props(const Dictionary &p) {
	UINode::fill_props(p);
	shader = p.get("shader", "");
	uniforms = p.get("uniforms", Dictionary());
}