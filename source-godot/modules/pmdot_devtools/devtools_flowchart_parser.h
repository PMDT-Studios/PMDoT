#ifndef PMDOT_DEVTOOLS_FLOWCHART_PARSER_H
#define PMDOT_DEVTOOLS_FLOWCHART_PARSER_H

#include "core/string/ustring.h"
#include "core/templates/vector.h"

class PMDoTFlowchartParser {
public:
	enum FlowNodeKind {
		FLOW_ENTRY,
		FLOW_BRANCH,
		FLOW_LOOP,
		FLOW_CALL,
		FLOW_RETURN,
	};

	struct MethodInfo {
		String name;
		String signature;
		int start_line = 1; // 1-based line of signature/opening brace.
		int end_line = 1;   // 1-based line of closing brace.
	};

	struct FlowNode {
		int id = 0;
		FlowNodeKind kind = FLOW_CALL;
		String title;
		String detail;
		int line = 1;
		int col = 0;
		int row = 0;
	};

	struct FlowEdge {
		int from_id = 0;
		int from_port = 0;
		int to_id = 0;
		int to_port = 0;
		String label;
	};

	struct FlowchartGraph {
		String method_name;
		String method_signature;
		Vector<FlowNode> nodes;
		Vector<FlowEdge> edges;
	};

	static Vector<MethodInfo> extract_methods(const String &p_source, const String &p_language_hint = String());
	static FlowchartGraph build_flowchart(const String &p_source, const MethodInfo &p_method);
};

#endif // PMDOT_DEVTOOLS_FLOWCHART_PARSER_H
