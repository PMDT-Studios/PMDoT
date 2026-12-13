#ifndef PMDOT_DEVTOOLS_GIT_LANES_H
#define PMDOT_DEVTOOLS_GIT_LANES_H

#include "core/string/ustring.h"
#include "core/templates/vector.h"

struct GitCommitRecord {
	String hash;
	Vector<String> parents;
	String refs;
	String author;
	String rel_date;
	String subject;
};

struct GitLaneEdge {
	int from_lane = 0;
	int to_lane = 0;
	int color_idx = 0;
	bool is_merge_parent = false;
};

struct GitRefBadge {
	String label;
	bool is_head = false;
	bool is_remote = false;
	bool is_tag = false;
};

struct ConventionalCommitInfo {
	String type;
	String scope;
	bool breaking = false;
	String description;
	bool valid = false;
};

struct GitCommitLayoutRow {
	GitCommitRecord record;
	int lane = 0;
	int color_idx = 0;
	bool has_incoming_line = false;
	Vector<int> pass_through_lanes; // Per-column color_idx (>= 0) or -1 if empty.
	Vector<GitLaneEdge> edges_to_parents;
	int row_lane_count = 1;
	Vector<GitRefBadge> parsed_refs;
	ConventionalCommitInfo parsed_subject;
};

class PMDoTGitLaneEngine {
public:
	static constexpr int LANE_COLOR_COUNT = 5;

	static Vector<GitCommitRecord> parse_git_log_output(const String &p_raw_output);
	static Vector<GitCommitLayoutRow> compute_lanes(const Vector<GitCommitRecord> &p_commits);
	static int compute_max_lanes(const Vector<GitCommitLayoutRow> &p_rows);

	static Vector<GitRefBadge> parse_refs(const String &p_refs);
	static ConventionalCommitInfo parse_conventional_subject(const String &p_subject);
	static String format_conventional_message(const String &p_type, const String &p_scope, bool p_breaking, const String &p_description);
};

#endif // PMDOT_DEVTOOLS_GIT_LANES_H
