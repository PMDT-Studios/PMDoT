#ifndef TEST_PMDOT_DEVTOOLS_H
#define TEST_PMDOT_DEVTOOLS_H

#include "tests/test_macros.h"

#include "../devtools_flowchart_parser.h"
#include "../devtools_git_lanes.h"

namespace TestPMDoTDevTools {

TEST_CASE("[PMDoT][DevTools] Topological Git lane assignment handles branches and merges") {
	const String sep = String::chr(0x1f);
	String raw_log;
	raw_log += "M111" + sep + "B111 F111" + sep + "HEAD -> main, origin/main" + sep + "Alice" + sep + "2 hours ago" + sep + "feat(player)!: merge dash ability\n";
	raw_log += "B111" + sep + "B000" + sep + "" + sep + "Alice" + sep + "3 hours ago" + sep + "fix(core): clamp delta\n";
	raw_log += "F111" + sep + "B000" + sep + "feat/dash" + sep + "Bob" + sep + "4 hours ago" + sep + "feat(player): add dash impulse\n";
	raw_log += "B000" + sep + "" + sep + "tag: v0.1.0" + sep + "Alice" + sep + "1 day ago" + sep + "chore: initial commit\n";

	Vector<GitCommitRecord> records = PMDoTGitLaneEngine::parse_git_log_output(raw_log);
	REQUIRE(records.size() == 4);
	CHECK(records[0].parents.size() == 2);
	CHECK(records[0].parents[0] == "B111");
	CHECK(records[0].parents[1] == "F111");

	Vector<GitCommitLayoutRow> rows = PMDoTGitLaneEngine::compute_lanes(records);
	REQUIRE(rows.size() == 4);
	CHECK(PMDoTGitLaneEngine::compute_max_lanes(rows) == 2);

	// M111 starts on lane 0 and forks lane 1 for merge parent F111.
	CHECK(rows[0].lane == 0);
	CHECK(rows[0].has_incoming_line == false);
	REQUIRE(rows[0].edges_to_parents.size() == 2);
	CHECK(rows[0].edges_to_parents[0].from_lane == 0);
	CHECK(rows[0].edges_to_parents[0].to_lane == 0);
	CHECK(rows[0].edges_to_parents[0].is_merge_parent == false);
	CHECK(rows[0].edges_to_parents[1].from_lane == 0);
	CHECK(rows[0].edges_to_parents[1].to_lane == 1);
	CHECK(rows[0].edges_to_parents[1].is_merge_parent == true);

	// B111 continues on lane 0 while lane 1 passes through for F111.
	CHECK(rows[1].lane == 0);
	CHECK(rows[1].has_incoming_line == true);
	REQUIRE(rows[1].pass_through_lanes.size() >= 2);
	CHECK(rows[1].pass_through_lanes[1] >= 0);
	REQUIRE(rows[1].edges_to_parents.size() == 1);
	CHECK(rows[1].edges_to_parents[0].to_lane == 0);

	// F111 sits on lane 1 while lane 0 passes through for B000, and merges back to lane 0.
	CHECK(rows[2].lane == 1);
	CHECK(rows[2].has_incoming_line == true);
	REQUIRE(rows[2].pass_through_lanes.size() >= 1);
	CHECK(rows[2].pass_through_lanes[0] >= 0);
	REQUIRE(rows[2].edges_to_parents.size() == 1);
	CHECK(rows[2].edges_to_parents[0].from_lane == 1);
	CHECK(rows[2].edges_to_parents[0].to_lane == 0);

	// B000 converges on lane 0 with no outgoing parents.
	CHECK(rows[3].lane == 0);
	CHECK(rows[3].has_incoming_line == true);
	CHECK(rows[3].edges_to_parents.is_empty());

	// Refs & Conventional Commits helpers.
	Vector<GitRefBadge> refs = PMDoTGitLaneEngine::parse_refs(rows[0].record.refs);
	REQUIRE(refs.size() == 2);
	CHECK(refs[0].is_head == true);
	CHECK(refs[0].label == "main");
	CHECK(refs[1].is_remote == true);

	ConventionalCommitInfo cc = PMDoTGitLaneEngine::parse_conventional_subject(rows[0].record.subject);
	CHECK(cc.valid == true);
	CHECK(cc.type == "feat");
	CHECK(cc.scope == "player");
	CHECK(cc.breaking == true);
	CHECK(cc.description == "merge dash ability");

	CHECK(PMDoTGitLaneEngine::format_conventional_message("feat", "player", false, "add dash") == "feat(player): add dash");
	CHECK(PMDoTGitLaneEngine::format_conventional_message("fix", "", true, "crash on exit") == "fix!: crash on exit");
}

TEST_CASE("[PMDoT][DevTools] Code Flowchart parser extracts C# and C++ methods, branches, loops and returns") {
	const String cs_source =
			"using Godot;\n"
			"namespace Game {\n"
			"    public partial class Player : CharacterBody2D {\n"
			"        // Fake comment: void Ignored() { if (true) return; }\n"
			"        public override void _PhysicsProcess(double delta) {\n"
			"            string s = \"if (fake) { return; }\";\n"
			"            if (IsOnFloor()) {\n"
			"                EmitSignal(SignalName.Grounded);\n"
			"            } else {\n"
			"                ApplyGravity(delta);\n"
			"            }\n"
			"            for (int i = 0; i < 3; i++) {\n"
			"                StepTick(i);\n"
			"            }\n"
			"            MoveAndSlide();\n"
			"            return;\n"
			"        }\n"
			"    }\n"
			"}\n";

	Vector<PMDoTFlowchartParser::MethodInfo> cs_methods = PMDoTFlowchartParser::extract_methods(cs_source, "cs");
	REQUIRE(cs_methods.size() == 1);
	CHECK(cs_methods[0].name == "_PhysicsProcess");
	CHECK(cs_methods[0].start_line == 5);
	CHECK(cs_methods[0].end_line == 17);

	PMDoTFlowchartParser::FlowchartGraph cs_graph = PMDoTFlowchartParser::build_flowchart(cs_source, cs_methods[0]);
	CHECK(cs_graph.method_name == "_PhysicsProcess");

	int entry_count = 0;
	int branch_count = 0;
	int loop_count = 0;
	int call_count = 0;
	int return_count = 0;
	for (int i = 0; i < cs_graph.nodes.size(); i++) {
		switch (cs_graph.nodes[i].kind) {
			case PMDoTFlowchartParser::FLOW_ENTRY:
				entry_count++;
				break;
			case PMDoTFlowchartParser::FLOW_BRANCH:
				branch_count++;
				break;
			case PMDoTFlowchartParser::FLOW_LOOP:
				loop_count++;
				break;
			case PMDoTFlowchartParser::FLOW_CALL:
				call_count++;
				break;
			case PMDoTFlowchartParser::FLOW_RETURN:
				return_count++;
				break;
		}
	}
	CHECK(entry_count == 1);
	CHECK(branch_count == 1);
	CHECK(loop_count == 1);
	CHECK(call_count >= 3);
	CHECK(return_count == 1);

	bool has_branch_false_port = false;
	bool has_loop_back_edge = false;
	for (int i = 0; i < cs_graph.edges.size(); i++) {
		const auto &e = cs_graph.edges[i];
		if (e.from_port == 1) {
			has_branch_false_port = true;
		}
		if (e.label == "loop") {
			has_loop_back_edge = true;
		}
	}
	CHECK(has_branch_false_port == true);
	CHECK(has_loop_back_edge == true);

	const String cpp_source =
			"#include \"player.h\"\n"
			"void PlayerController::update_dash(float dt) {\n"
			"    while (timer > 0.0f) {\n"
			"        if (cancelled) {\n"
			"            return;\n"
			"        }\n"
			"        timer -= dt;\n"
			"    }\n"
			"    emit_finished();\n"
			"}\n";

	Vector<PMDoTFlowchartParser::MethodInfo> cpp_methods = PMDoTFlowchartParser::extract_methods(cpp_source, "cpp");
	REQUIRE(cpp_methods.size() == 1);
	CHECK(cpp_methods[0].name == "update_dash");
	CHECK(cpp_methods[0].start_line == 2);
	CHECK(cpp_methods[0].end_line == 10);

	PMDoTFlowchartParser::FlowchartGraph cpp_graph = PMDoTFlowchartParser::build_flowchart(cpp_source, cpp_methods[0]);
	CHECK(cpp_graph.nodes.size() >= 5);
	CHECK(cpp_graph.edges.size() >= 4);
}

} // namespace TestPMDoTDevTools

#endif // TEST_PMDOT_DEVTOOLS_H
