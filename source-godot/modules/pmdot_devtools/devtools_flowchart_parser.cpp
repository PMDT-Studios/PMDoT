#include "devtools_flowchart_parser.h"

#include "core/variant/variant.h"
#include "core/templates/hash_map.h"
#include "core/templates/hash_set.h"
#include "core/templates/local_vector.h"

namespace {

bool is_ident_start(char32_t c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool is_ident_char(char32_t c) {
	return is_ident_start(c) || (c >= '0' && c <= '9');
}

bool is_whitespace_char(char32_t c) {
	return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool is_control_or_non_method_keyword(const String &p_word) {
	static const char *KEYWORDS[] = {
		"if", "else", "for", "foreach", "while", "do", "switch", "case", "default",
		"catch", "try", "finally", "using", "lock", "fixed", "checked", "unchecked",
		"sizeof", "typeof", "nameof", "decltype", "alignof", "return", "throw",
		"new", "delete", "namespace", "class", "struct", "interface", "enum", "union",
		"record", "typedef", "template", "get", "set", "init", "add", "remove",
		"GDCLASS", "SIGNAL", "VARIANT_ENUM_CAST"
	};
	for (const char *kw : KEYWORDS) {
		if (p_word == kw) {
			return true;
		}
	}
	return false;
}

struct StrippedSource {
	Vector<String> raw_lines;
	Vector<String> clean_lines;
};

StrippedSource strip_comments_and_strings(const String &p_source) {
	StrippedSource out;
	String normalized = p_source.replace("\r\n", "\n").replace("\r", "\n");
	out.raw_lines = normalized.split("\n", true);
	out.clean_lines.resize(out.raw_lines.size());

	bool in_block_comment = false;
	bool in_raw_string = false;
	bool in_verbatim_string = false;
	String raw_delim;
	LocalVector<char32_t> clean_buf;

	for (int line_idx = 0; line_idx < out.raw_lines.size(); line_idx++) {
		const String &line = out.raw_lines[line_idx];
		int len = line.length();
		clean_buf.clear();
		clean_buf.reserve(len + 1);
		bool in_line_comment = false;
		bool in_string = false;
		bool in_char = false;

		// Blank out preprocessor lines at line start (when not inside block comment/raw/verbatim string).
		String stripped = line.strip_edges();
		if (!in_block_comment && !in_raw_string && !in_verbatim_string && stripped.begins_with("#")) {
			clean_buf.resize(len);
			for (int k = 0; k < len; k++) {
				clean_buf[k] = ' ';
			}
			out.clean_lines.write[line_idx] = String(clean_buf.ptr(), clean_buf.size());
			continue;
		}

		for (int i = 0; i < len; i++) {
			char32_t c = line[i];
			char32_t next = (i + 1 < len) ? line[i + 1] : 0;

			if (in_line_comment) {
				clean_buf.push_back(' ');
				continue;
			}

			if (in_block_comment) {
				if (c == '*' && next == '/') {
					clean_buf.push_back(' ');
					clean_buf.push_back(' ');
					i++;
					in_block_comment = false;
				} else {
					clean_buf.push_back(' ');
				}
				continue;
			}

			if (in_raw_string) {
				if (c == ')') {
					String candidate = ")" + raw_delim + "\"";
					if (i + candidate.length() <= len && line.substr(i, candidate.length()) == candidate) {
						for (int k = 0; k < candidate.length(); k++) {
							clean_buf.push_back(' ');
						}
						i += candidate.length() - 1;
						in_raw_string = false;
						raw_delim = String();
						continue;
					}
				}
				clean_buf.push_back(' ');
				continue;
			}

			if (in_verbatim_string) {
				if (c == '"' && next == '"') {
					clean_buf.push_back(' ');
					clean_buf.push_back(' ');
					i++;
				} else if (c == '"') {
					clean_buf.push_back('"');
					in_verbatim_string = false;
				} else {
					clean_buf.push_back(' ');
				}
				continue;
			}

			if (in_string) {
				if (c == '\\' && i + 1 < len) {
					clean_buf.push_back(' ');
					clean_buf.push_back(' ');
					i++;
				} else if (c == '"') {
					clean_buf.push_back('"');
					in_string = false;
				} else {
					clean_buf.push_back(' ');
				}
				continue;
			}

			if (in_char) {
				if (c == '\\' && i + 1 < len) {
					clean_buf.push_back(' ');
					clean_buf.push_back(' ');
					i++;
				} else if (c == '\'') {
					clean_buf.push_back('\'');
					in_char = false;
				} else {
					clean_buf.push_back(' ');
				}
				continue;
			}

			// Detect C++ raw string R"delim(...)delim".
			if (c == 'R' && next == '"') {
				int open_p = line.find("(", i + 2);
				if (open_p >= 0 && open_p - (i + 2) <= 16) {
					raw_delim = line.substr(i + 2, open_p - (i + 2));
					for (int k = i; k <= open_p; k++) {
						clean_buf.push_back(' ');
					}
					i = open_p;
					in_raw_string = true;
					continue;
				}
			}

			// Detect C# verbatim string @"..." or $@"...".
			if (c == '@' && next == '"') {
				clean_buf.push_back(' ');
				clean_buf.push_back('"');
				i++;
				in_verbatim_string = true;
				continue;
			}

			if (c == '/' && next == '/') {
				clean_buf.push_back(' ');
				clean_buf.push_back(' ');
				i++;
				in_line_comment = true;
				continue;
			}

			if (c == '/' && next == '*') {
				clean_buf.push_back(' ');
				clean_buf.push_back(' ');
				i++;
				in_block_comment = true;
				continue;
			}

			if (c == '"') {
				clean_buf.push_back('"');
				in_string = true;
				continue;
			}

			if (c == '\'') {
				clean_buf.push_back('\'');
				in_char = true;
				continue;
			}

			clean_buf.push_back(c);
		}

		out.clean_lines.write[line_idx] = clean_buf.is_empty() ? String() : String(clean_buf.ptr(), clean_buf.size());
	}

	return out;
}

String collapse_whitespace(const String &p_text) {
	LocalVector<char32_t> buf;
	buf.reserve(p_text.length());
	bool prev_space = false;
	for (int i = 0; i < p_text.length(); i++) {
		char32_t c = p_text[i];
		if (is_whitespace_char(c)) {
			if (!prev_space && !buf.is_empty()) {
				buf.push_back(' ');
			}
			prev_space = true;
		} else {
			buf.push_back(c);
			prev_space = false;
		}
	}
	return (buf.is_empty() ? String() : String(buf.ptr(), buf.size())).strip_edges();
}

bool try_parse_method_header(const String &p_header_clean, const String &p_header_raw, String &r_name, String &r_signature) {
	String hdr = p_header_clean.strip_edges();
	if (hdr.is_empty()) {
		return false;
	}

	// Reject obvious statements or type declarations before any parameter list.
	int angle_depth = 0;
	int paren_depth = 0;
	int param_open = -1;
	int param_close = -1;

	for (int i = 0; i < hdr.length(); i++) {
		char32_t c = hdr[i];
		if (c == '<') {
			angle_depth++;
		} else if (c == '>' && angle_depth > 0) {
			angle_depth--;
		} else if (c == '(') {
			if (paren_depth == 0 && angle_depth == 0 && param_open < 0) {
				param_open = i;
			}
			paren_depth++;
		} else if (c == ')') {
			if (paren_depth > 0) {
				paren_depth--;
				if (paren_depth == 0 && param_open >= 0 && param_close < 0) {
					param_close = i;
					break;
				}
			}
		} else if (c == '=' && paren_depth == 0 && angle_depth == 0 && param_open < 0) {
			// Assignment like `auto fn = ...` or `int x = foo(...)` (unless `operator=`).
			if (!hdr.contains("operator")) {
				return false;
			}
		}
	}

	if (param_open <= 0 || param_close <= param_open) {
		return false;
	}

	// Check prefix before '(' for disallowed keywords like `namespace`, `class`, `struct`, `enum`, `typedef`, `using`.
	String prefix = hdr.substr(0, param_open).strip_edges();
	if (prefix.is_empty()) {
		return false;
	}

	// Extract identifier right before '('.
	int end_ident = prefix.length() - 1;
	while (end_ident >= 0 && is_whitespace_char(prefix[end_ident])) {
		end_ident--;
	}
	if (end_ident < 0) {
		return false;
	}
	int start_ident = end_ident;
	while (start_ident >= 0 && is_ident_char(prefix[start_ident])) {
		start_ident--;
	}
	start_ident++;

	String name = prefix.substr(start_ident, end_ident - start_ident + 1);
	if (name.is_empty() || !is_ident_start(name[0])) {
		return false;
	}
	if (is_control_or_non_method_keyword(name)) {
		return false;
	}

	// Reject `else if` or type definitions with constructor/macro before `{`.
	String before_name = prefix.substr(0, start_ident).strip_edges();
	if (before_name.begins_with("return") || before_name.begins_with("throw") ||
			before_name.begins_with("class ") || before_name.begins_with("struct ") ||
			before_name.begins_with("namespace ") || before_name.begins_with("enum ") ||
			before_name.begins_with("typedef ") || before_name.begins_with("using ")) {
		return false;
	}

	// Validate suffix between ')' and '{': only qualifiers, trailing return type, C++ ctor initializers, or C# where.
	String suffix = hdr.substr(param_close + 1).strip_edges();
	if (!suffix.is_empty()) {
		// If suffix starts with '=', e.g. `= default`, `= delete` wouldn't have `{` anyway; reject unexpected tokens.
		if (suffix.begins_with("=") || suffix.begins_with("+") || suffix.begins_with("*") ||
				suffix.begins_with("?") || suffix.begins_with("&&") || suffix.begins_with("||")) {
			return false;
		}
	}

	r_name = name;
	r_signature = collapse_whitespace(p_header_raw);
	if (r_signature.length() > 96) {
		r_signature = r_signature.substr(0, 93) + "...";
	}
	return true;
}

struct FlowToken {
	enum Type {
		TOK_LBRACE,
		TOK_RBRACE,
		TOK_LPAREN,
		TOK_RPAREN,
		TOK_SEMI,
		TOK_WORD,
		TOK_OTHER,
	};
	Type type = TOK_OTHER;
	String text;
	String raw_text;
	int line = 1; // 1-based.
};

Vector<FlowToken> tokenize_range(const StrippedSource &p_src, int p_start_line_1, int p_end_line_1) {
	Vector<FlowToken> tokens;
	int start_idx = MAX(0, p_start_line_1 - 1);
	int end_idx = MIN(p_src.clean_lines.size() - 1, p_end_line_1 - 1);

	for (int l = start_idx; l <= end_idx; l++) {
		const String &clean = p_src.clean_lines[l];
		const String &raw = p_src.raw_lines[l];
		int len = clean.length();
		int i = 0;
		while (i < len) {
			char32_t c = clean[i];
			if (is_whitespace_char(c)) {
				i++;
				continue;
			}
			FlowToken tok;
			tok.line = l + 1;
			if (c == '{') {
				tok.type = FlowToken::TOK_LBRACE;
				tok.text = "{";
				tok.raw_text = "{";
				i++;
			} else if (c == '}') {
				tok.type = FlowToken::TOK_RBRACE;
				tok.text = "}";
				tok.raw_text = "}";
				i++;
			} else if (c == '(') {
				tok.type = FlowToken::TOK_LPAREN;
				tok.text = "(";
				tok.raw_text = "(";
				i++;
			} else if (c == ')') {
				tok.type = FlowToken::TOK_RPAREN;
				tok.text = ")";
				tok.raw_text = ")";
				i++;
			} else if (c == ';') {
				tok.type = FlowToken::TOK_SEMI;
				tok.text = ";";
				tok.raw_text = ";";
				i++;
			} else if (is_ident_start(c)) {
				int start = i;
				while (i < len && is_ident_char(clean[i])) {
					i++;
				}
				tok.type = FlowToken::TOK_WORD;
				tok.text = clean.substr(start, i - start);
				tok.raw_text = raw.substr(start, i - start);
			} else if (c == '"') {
				// String placeholder in clean, actual text in raw.
				int start = i;
				i++;
				while (i < len && clean[i] != '"') {
					i++;
				}
				if (i < len) {
					i++;
				}
				tok.type = FlowToken::TOK_OTHER;
				tok.text = "\"\"";
				tok.raw_text = raw.substr(start, i - start);
			} else {
				int start = i;
				i++;
				// Keep multi-char operators grouped lightly if helpful, single char is fine for reconstruction.
				tok.type = FlowToken::TOK_OTHER;
				tok.text = clean.substr(start, 1);
				tok.raw_text = raw.substr(start, 1);
			}
			tokens.push_back(tok);
		}
	}

	return tokens;
}

class FlowchartBuilder {
	static constexpr int MAX_FLOW_NODES = 256;
	static constexpr int MAX_FLOW_EDGES = 512;
	static constexpr int MAX_RECURSION_DEPTH = 32;

	const Vector<FlowToken> &tokens;
	int pos = 0;
	int recursion_depth = 0;

	PMDoTFlowchartParser::FlowchartGraph graph;
	HashSet<uint64_t> edge_keys;

	struct PortRef {
		int node_id = 0;
		int port_idx = 0;
	};

	bool at_end() const { return pos >= tokens.size(); }
	const FlowToken &peek(int p_offset = 0) const {
		static FlowToken eof;
		int idx = pos + p_offset;
		return (idx >= 0 && idx < tokens.size()) ? tokens[idx] : eof;
	}

	int add_node(PMDoTFlowchartParser::FlowNodeKind p_kind, const String &p_title, const String &p_detail, int p_line) {
		if (graph.nodes.size() >= MAX_FLOW_NODES) {
			return graph.nodes.is_empty() ? 0 : (graph.nodes.size() - 1);
		}
		PMDoTFlowchartParser::FlowNode node;
		node.id = graph.nodes.size();
		node.kind = p_kind;
		node.title = p_title;
		node.detail = p_detail;
		node.line = p_line;
		graph.nodes.push_back(node);
		return node.id;
	}

	void add_edge(int p_from, int p_from_port, int p_to, int p_to_port, const String &p_label = String()) {
		if (graph.edges.size() >= MAX_FLOW_EDGES) {
			return;
		}
		const uint64_t key = (static_cast<uint64_t>(p_from & 0xFFFF) << 48) |
				(static_cast<uint64_t>(p_from_port & 0xFFFF) << 32) |
				(static_cast<uint64_t>(p_to & 0xFFFF) << 16) |
				static_cast<uint64_t>(p_to_port & 0xFFFF);
		if (edge_keys.has(key)) {
			return;
		}
		edge_keys.insert(key);
		PMDoTFlowchartParser::FlowEdge edge;
		edge.from_id = p_from;
		edge.from_port = p_from_port;
		edge.to_id = p_to;
		edge.to_port = p_to_port;
		edge.label = p_label;
		graph.edges.push_back(edge);
	}

	void connect_all(const Vector<PortRef> &p_sources, int p_target_id, int p_target_port = 0, const String &p_label = String()) {
		for (int i = 0; i < p_sources.size(); i++) {
			add_edge(p_sources[i].node_id, p_sources[i].port_idx, p_target_id, p_target_port, p_label);
		}
	}

	String join_raw_tokens(int p_from, int p_to) const {
		String out;
		for (int i = p_from; i < p_to && i < tokens.size(); i++) {
			const String &t = tokens[i].raw_text;
			if (!out.is_empty()) {
				char32_t prev = out[out.length() - 1];
				char32_t curr = t.is_empty() ? 0 : t[0];
				bool no_space = (curr == '(' || curr == ')' || curr == ';' || curr == ',' || curr == '.' ||
						prev == '(' || prev == '.' || (prev == ':' && curr == ':'));
				if (!no_space) {
					out += " ";
				}
			}
			out += t;
		}
		return out.strip_edges();
	}

	String read_paren_expr() {
		if (at_end() || peek().type != FlowToken::TOK_LPAREN) {
			return String();
		}
		pos++; // consume '('
		int start = pos;
		int depth = 1;
		while (!at_end() && depth > 0) {
			if (peek().type == FlowToken::TOK_LPAREN) {
				depth++;
			} else if (peek().type == FlowToken::TOK_RPAREN) {
				depth--;
				if (depth == 0) {
					String expr = join_raw_tokens(start, pos);
					pos++; // consume ')'
					if (expr.length() > 64) {
						expr = expr.substr(0, 61) + "...";
					}
					return expr;
				}
			}
			pos++;
		}
		return join_raw_tokens(start, pos);
	}

	void skip_brace_block() {
		if (at_end() || peek().type != FlowToken::TOK_LBRACE) {
			return;
		}
		pos++;
		int depth = 1;
		while (!at_end() && depth > 0) {
			if (peek().type == FlowToken::TOK_LBRACE) {
				depth++;
			} else if (peek().type == FlowToken::TOK_RBRACE) {
				depth--;
			}
			pos++;
		}
	}

	void flush_pending_calls(Vector<String> &r_lines, int &r_first_line, Vector<PortRef> &r_incoming) {
		if (r_lines.is_empty()) {
			return;
		}
		if (r_incoming.is_empty()) {
			r_lines.clear();
			return;
		}
		String detail;
		int shown = MIN(r_lines.size(), 3);
		for (int i = 0; i < shown; i++) {
			if (i > 0) {
				detail += "\n";
			}
			String s = r_lines[i];
			if (s.length() > 54) {
				s = s.substr(0, 51) + "...";
			}
			detail += s;
		}
		if (r_lines.size() > shown) {
			detail += vformat("\n(+%d statements)", r_lines.size() - shown);
		}
		int call_id = add_node(PMDoTFlowchartParser::FLOW_CALL, "Exec", detail, r_first_line);
		connect_all(r_incoming, call_id, 0);
		r_incoming.clear();
		r_incoming.push_back(PortRef{ call_id, 0 });
		r_lines.clear();
		r_first_line = 0;
	}

	void skip_to_statement_end() {
		int paren_depth = 0;
		int brace_depth = 0;
		while (!at_end()) {
			const FlowToken &cur = peek();
			if (cur.type == FlowToken::TOK_LPAREN) {
				paren_depth++;
			} else if (cur.type == FlowToken::TOK_RPAREN && paren_depth > 0) {
				paren_depth--;
			} else if (cur.type == FlowToken::TOK_LBRACE) {
				brace_depth++;
			} else if (cur.type == FlowToken::TOK_RBRACE) {
				if (brace_depth == 0) {
					break;
				}
				brace_depth--;
			} else if (cur.type == FlowToken::TOK_SEMI && paren_depth == 0 && brace_depth == 0) {
				break;
			}
			pos++;
		}
	}

	Vector<PortRef> parse_if_stmt(const Vector<PortRef> &p_incoming, int p_kw_line) {
		pos++; // consume 'if'
		String cond = read_paren_expr();
		int branch_id = add_node(PMDoTFlowchartParser::FLOW_BRANCH, "if", cond, p_kw_line);
		connect_all(p_incoming, branch_id, 0);

		Vector<PortRef> true_in;
		true_in.push_back(PortRef{ branch_id, 0 });
		Vector<PortRef> then_exits = parse_block_or_single(true_in, peek().type != FlowToken::TOK_LBRACE);

		Vector<PortRef> else_exits;
		if (!at_end() && peek().type == FlowToken::TOK_WORD && peek().text == "else") {
			pos++; // consume 'else'
			Vector<PortRef> false_in;
			false_in.push_back(PortRef{ branch_id, 1 });
			else_exits = parse_block_or_single(false_in, peek().type != FlowToken::TOK_LBRACE);
		} else {
			else_exits.push_back(PortRef{ branch_id, 1 });
		}

		for (int i = 0; i < else_exits.size(); i++) {
			then_exits.push_back(else_exits[i]);
		}
		return then_exits;
	}

	Vector<PortRef> parse_loop_stmt(const Vector<PortRef> &p_incoming, const String &p_kw, int p_kw_line) {
		pos++;
		String hdr = read_paren_expr();
		int loop_id = add_node(PMDoTFlowchartParser::FLOW_LOOP, p_kw, hdr, p_kw_line);
		connect_all(p_incoming, loop_id, 0);

		Vector<PortRef> body_in;
		body_in.push_back(PortRef{ loop_id, 0 });
		Vector<PortRef> body_exits = parse_block_or_single(body_in, peek().type != FlowToken::TOK_LBRACE);
		connect_all(body_exits, loop_id, 0, "loop");

		Vector<PortRef> out;
		out.push_back(PortRef{ loop_id, 1 });
		return out;
	}

	Vector<PortRef> parse_do_while_stmt(const Vector<PortRef> &p_incoming, int p_kw_line) {
		pos++;
		int first_body_node = graph.nodes.size();
		Vector<PortRef> body_exits = parse_block_or_single(p_incoming, peek().type != FlowToken::TOK_LBRACE);
		String cond;
		if (!at_end() && peek().type == FlowToken::TOK_WORD && peek().text == "while") {
			pos++;
			cond = read_paren_expr();
			if (!at_end() && peek().type == FlowToken::TOK_SEMI) {
				pos++;
			}
		}
		int loop_id = add_node(PMDoTFlowchartParser::FLOW_LOOP, "do-while", cond, p_kw_line);
		connect_all(body_exits, loop_id, 0);
		if (first_body_node < loop_id) {
			add_edge(loop_id, 0, first_body_node, 0, "loop");
		}
		Vector<PortRef> out;
		out.push_back(PortRef{ loop_id, 1 });
		return out;
	}

	Vector<PortRef> parse_return_stmt(const Vector<PortRef> &p_incoming, const String &p_kw, int p_kw_line) {
		int start = pos;
		skip_to_statement_end();
		String raw_ret = join_raw_tokens(start, pos);
		if (!at_end() && peek().type == FlowToken::TOK_SEMI) {
			pos++;
		}
		if (raw_ret.length() > 64) {
			raw_ret = raw_ret.substr(0, 61) + "...";
		}
		int ret_id = add_node(PMDoTFlowchartParser::FLOW_RETURN, p_kw, raw_ret, p_kw_line);
		connect_all(p_incoming, ret_id, 0);
		return Vector<PortRef>();
	}

	Vector<PortRef> parse_block_or_single(const Vector<PortRef> &p_incoming, bool p_single_stmt) {
		Vector<PortRef> incoming = p_incoming;
		if (recursion_depth >= MAX_RECURSION_DEPTH || graph.nodes.size() >= MAX_FLOW_NODES) {
			if (!p_single_stmt && !at_end() && peek().type == FlowToken::TOK_LBRACE) {
				skip_brace_block();
			} else if (!at_end()) {
				skip_to_statement_end();
				if (!at_end() && peek().type == FlowToken::TOK_SEMI) {
					pos++;
				}
			}
			return incoming;
		}
		recursion_depth++;

		Vector<String> pending_calls;
		int pending_first_line = 0;

		if (!p_single_stmt) {
			if (at_end() || peek().type != FlowToken::TOK_LBRACE) {
				recursion_depth--;
				return incoming;
			}
			pos++; // consume '{'
		}

		while (!at_end() && graph.nodes.size() < MAX_FLOW_NODES) {
			if (!p_single_stmt && peek().type == FlowToken::TOK_RBRACE) {
				pos++; // consume '}'
				break;
			}

			const FlowToken &tok = peek();
			if (tok.type == FlowToken::TOK_SEMI) {
				pos++;
			} else if (tok.type == FlowToken::TOK_LBRACE) {
				flush_pending_calls(pending_calls, pending_first_line, incoming);
				incoming = parse_block_or_single(incoming, false);
			} else if (tok.type == FlowToken::TOK_WORD && tok.text == "if") {
				flush_pending_calls(pending_calls, pending_first_line, incoming);
				incoming = parse_if_stmt(incoming, tok.line);
			} else if (tok.type == FlowToken::TOK_WORD && (tok.text == "for" || tok.text == "foreach" || tok.text == "while")) {
				flush_pending_calls(pending_calls, pending_first_line, incoming);
				incoming = parse_loop_stmt(incoming, tok.text, tok.line);
			} else if (tok.type == FlowToken::TOK_WORD && tok.text == "do") {
				flush_pending_calls(pending_calls, pending_first_line, incoming);
				incoming = parse_do_while_stmt(incoming, tok.line);
			} else if (tok.type == FlowToken::TOK_WORD && tok.text == "switch") {
				flush_pending_calls(pending_calls, pending_first_line, incoming);
				int kw_line = tok.line;
				pos++;
				int sw_id = add_node(PMDoTFlowchartParser::FLOW_BRANCH, "switch", read_paren_expr(), kw_line);
				connect_all(incoming, sw_id, 0);
				if (!at_end() && peek().type == FlowToken::TOK_LBRACE) {
					skip_brace_block();
				}
				incoming.clear();
				incoming.push_back(PortRef{ sw_id, 0 });
				incoming.push_back(PortRef{ sw_id, 1 });
			} else if (tok.type == FlowToken::TOK_WORD && (tok.text == "return" || tok.text == "throw")) {
				flush_pending_calls(pending_calls, pending_first_line, incoming);
				incoming = parse_return_stmt(incoming, tok.text, tok.line);
			} else {
				int stmt_start = pos;
				int stmt_line = tok.line;
				skip_to_statement_end();
				String stmt_text = join_raw_tokens(stmt_start, pos);
				if (!at_end() && peek().type == FlowToken::TOK_SEMI) {
					pos++;
				}
				if (!stmt_text.is_empty()) {
					if (pending_calls.is_empty()) {
						pending_first_line = stmt_line;
					}
					pending_calls.push_back(stmt_text);
					if (pending_calls.size() >= 3) {
						flush_pending_calls(pending_calls, pending_first_line, incoming);
					}
				}
			}

			if (p_single_stmt) {
				break;
			}
		}

		flush_pending_calls(pending_calls, pending_first_line, incoming);
		recursion_depth--;
		return incoming;
	}

	void assign_grid_positions() {
		const int n = graph.nodes.size();
		if (n == 0) {
			return;
		}

		// O(V + E) Kahn's topological longest-path DAG layering (ignoring loop back-edges).
		Vector<int> col;
		Vector<int> in_deg;
		Vector<Vector<int>> adj;
		col.resize(n);
		in_deg.resize(n);
		adj.resize(n);
		for (int i = 0; i < n; i++) {
			col.write[i] = 0;
			in_deg.write[i] = 0;
		}

		for (int i = 0; i < graph.edges.size(); i++) {
			const auto &e = graph.edges[i];
			if (e.label == "loop" || e.to_id <= e.from_id || e.from_id < 0 || e.to_id >= n) {
				continue;
			}
			adj.write[e.from_id].push_back(e.to_id);
			in_deg.write[e.to_id] = in_deg[e.to_id] + 1;
		}

		Vector<int> queue;
		for (int i = 0; i < n; i++) {
			if (in_deg[i] == 0) {
				queue.push_back(i);
			}
		}

		int q_head = 0;
		while (q_head < queue.size()) {
			int u = queue[q_head++];
			const Vector<int> &neighbors = adj[u];
			for (int j = 0; j < neighbors.size(); j++) {
				int v = neighbors[j];
				if (col[v] < col[u] + 1) {
					col.write[v] = col[u] + 1;
				}
				in_deg.write[v] = in_deg[v] - 1;
				if (in_deg[v] == 0) {
					queue.push_back(v);
				}
			}
		}

		HashMap<int, int> next_row_in_col;
		for (int i = 0; i < n; i++) {
			int c = col[i];
			int r = next_row_in_col.has(c) ? next_row_in_col[c] : 0;
			graph.nodes.write[i].col = c;
			graph.nodes.write[i].row = r;
			next_row_in_col[c] = r + 1;
		}
	}

public:
	FlowchartBuilder(const Vector<FlowToken> &p_tokens, const PMDoTFlowchartParser::MethodInfo &p_method) :
			tokens(p_tokens) {
		graph.method_name = p_method.name;
		graph.method_signature = p_method.signature;

		int entry_id = add_node(PMDoTFlowchartParser::FLOW_ENTRY, p_method.name, p_method.signature, p_method.start_line);

		// Seek to opening '{' of the method body.
		while (!at_end() && peek().type != FlowToken::TOK_LBRACE) {
			pos++;
		}

		Vector<PortRef> entry_out;
		entry_out.push_back(PortRef{ entry_id, 0 });
		if (!at_end() && peek().type == FlowToken::TOK_LBRACE) {
			parse_block_or_single(entry_out, false);
		}
		assign_grid_positions();
	}

	PMDoTFlowchartParser::FlowchartGraph get_graph() const { return graph; }
};

} // namespace

Vector<PMDoTFlowchartParser::MethodInfo> PMDoTFlowchartParser::extract_methods(const String &p_source, const String &p_language_hint) {
	Vector<MethodInfo> methods;
	if (p_source.strip_edges().is_empty()) {
		return methods;
	}

	StrippedSource src = strip_comments_and_strings(p_source);
	const int line_count = src.clean_lines.size();

	int brace_depth = 0;
	int paren_depth = 0;

	// Track last boundary (';', '{', '}') in (line, col).
	int boundary_line = 0;
	int boundary_col = 0;

	int l = 0;
	int c_idx = 0;
	while (l < line_count) {
		const String &clean = src.clean_lines[l];
		bool jumped_method = false;

		while (c_idx < clean.length()) {
			char32_t ch = clean[c_idx];
			if (ch == '(') {
				paren_depth++;
			} else if (ch == ')' && paren_depth > 0) {
				paren_depth--;
			} else if (ch == ';' && paren_depth == 0) {
				boundary_line = l;
				boundary_col = c_idx + 1;
			} else if (ch == '}' && paren_depth == 0) {
				if (brace_depth > 0) {
					brace_depth--;
				}
				boundary_line = l;
				boundary_col = c_idx + 1;
			} else if (ch == '{' && paren_depth == 0) {
				// Collect header between boundary and this '{' (capped at last 10 lines).
				int start_l = MAX(boundary_line, l - 10);
				String hdr_clean;
				String hdr_raw;
				for (int k = start_l; k <= l; k++) {
					int from_col = (k == boundary_line) ? boundary_col : 0;
					int to_col = (k == l) ? c_idx : src.clean_lines[k].length();
					if (from_col < to_col) {
						hdr_clean += src.clean_lines[k].substr(from_col, to_col - from_col) + "\n";
						hdr_raw += src.raw_lines[k].substr(from_col, to_col - from_col) + "\n";
					}
				}

				String method_name;
				String method_sig;
				if (try_parse_method_header(hdr_clean, hdr_raw, method_name, method_sig)) {
					// Find matching closing '}' for this method body.
					int target_depth = brace_depth;
					int body_depth = brace_depth + 1;
					int end_line_0 = l;
					int scan_l = l;
					int scan_c = c_idx + 1;
					bool found_end = false;

					while (scan_l < line_count && !found_end) {
						const String &sline = src.clean_lines[scan_l];
						while (scan_c < sline.length()) {
							if (sline[scan_c] == '{') {
								body_depth++;
							} else if (sline[scan_c] == '}') {
								body_depth--;
								if (body_depth == target_depth) {
									end_line_0 = scan_l;
									found_end = true;
									break;
								}
							}
							scan_c++;
						}
						if (!found_end) {
							scan_l++;
							scan_c = 0;
						}
					}

					// Determine signature start line (first non-empty line in hdr_clean).
					int sig_start_0 = start_l;
					for (int k = start_l; k <= l; k++) {
						int from_col = (k == boundary_line) ? boundary_col : 0;
						int to_col = (k == l) ? c_idx : src.clean_lines[k].length();
						if (from_col < to_col && !src.clean_lines[k].substr(from_col, to_col - from_col).strip_edges().is_empty()) {
							sig_start_0 = k;
							break;
						}
					}

					MethodInfo info;
					info.name = method_name;
					info.signature = method_sig;
					info.start_line = sig_start_0 + 1;
					info.end_line = end_line_0 + 1;
					methods.push_back(info);

					// Advance past method body so nested lambdas/if-blocks aren't extracted as methods.
					boundary_line = end_line_0;
					boundary_col = (scan_c + 1 <= src.clean_lines[end_line_0].length()) ? (scan_c + 1) : src.clean_lines[end_line_0].length();
					l = end_line_0;
					c_idx = scan_c + 1;
					jumped_method = true;
					break;
				} else {
					// Class / namespace / struct / etc. opening brace.
					brace_depth++;
					boundary_line = l;
					boundary_col = c_idx + 1;
				}
			}
			c_idx++;
		}

		if (!jumped_method) {
			l++;
			c_idx = 0;
		}
	}

	(void)p_language_hint;
	return methods;
}

PMDoTFlowchartParser::FlowchartGraph PMDoTFlowchartParser::build_flowchart(const String &p_source, const MethodInfo &p_method) {
	StrippedSource src = strip_comments_and_strings(p_source);
	Vector<FlowToken> tokens = tokenize_range(src, p_method.start_line, p_method.end_line);
	FlowchartBuilder builder(tokens, p_method);
	return builder.get_graph();
}
