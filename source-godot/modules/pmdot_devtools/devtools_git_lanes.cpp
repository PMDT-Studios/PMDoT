#include "devtools_git_lanes.h"

#include "core/variant/variant.h"

#ifdef PMDOT_RUST_CORE_ENABLED
#include "pmdot_rust_core.h"
#endif

namespace {

#ifdef PMDOT_RUST_CORE_ENABLED
static uint64_t fnv1a_64_hash(const String &p_str) {
	CharString utf8 = p_str.utf8();
	const char *ptr = utf8.get_data();
	uint64_t h = 14695981039346656037ULL;
	if (ptr) {
		for (int i = 0; i < utf8.length(); i++) {
			h ^= static_cast<uint8_t>(ptr[i]);
			h *= 1099511628211ULL;
		}
	}
	return h == 0 ? 1ULL : h;
}
#endif

struct ActiveLaneSlot {
	String target_hash;
	int color_idx = 0;
	bool occupied = false;
};

int find_slot_for_hash(const Vector<ActiveLaneSlot> &p_slots, const String &p_hash) {
	for (int i = 0; i < p_slots.size(); i++) {
		if (p_slots[i].occupied && p_slots[i].target_hash == p_hash) {
			return i;
		}
	}
	return -1;
}

int allocate_free_slot(Vector<ActiveLaneSlot> &r_slots) {
	for (int i = 0; i < r_slots.size(); i++) {
		if (!r_slots[i].occupied) {
			return i;
		}
	}
	ActiveLaneSlot slot;
	r_slots.push_back(slot);
	return r_slots.size() - 1;
}

bool is_known_conventional_type(const String &p_type) {
	static const char *TYPES[] = {
		"feat", "fix", "perf", "refactor", "style", "test", "docs", "build", "chore", "ci", "revert"
	};
	for (const char *t : TYPES) {
		if (p_type == t) {
			return true;
		}
	}
	return false;
}

} // namespace

Vector<GitCommitRecord> PMDoTGitLaneEngine::parse_git_log_output(const String &p_raw_output) {
	Vector<GitCommitRecord> commits;
	if (p_raw_output.is_empty()) {
		return commits;
	}

	const String sep = String::chr(0x1f);
	PackedStringArray lines = p_raw_output.split("\n", false);
	for (int i = 0; i < lines.size(); i++) {
		String line = lines[i].strip_edges(false, true);
		if (line.ends_with("\r")) {
			line = line.substr(0, line.length() - 1);
		}
		if (line.is_empty()) {
			continue;
		}

		PackedStringArray cols = line.split(sep, true);
		if (cols.size() < 6) {
			continue;
		}

		GitCommitRecord rec;
		rec.hash = cols[0].strip_edges();
		if (rec.hash.is_empty()) {
			continue;
		}

		String parents_str = cols[1].strip_edges();
		if (!parents_str.is_empty()) {
			PackedStringArray parent_parts = parents_str.split(" ", false);
			for (int p = 0; p < parent_parts.size(); p++) {
				String ph = parent_parts[p].strip_edges();
				if (!ph.is_empty()) {
					rec.parents.push_back(ph);
				}
			}
		}

		rec.refs = cols[2].strip_edges();
		rec.author = cols[3].strip_edges();
		rec.rel_date = cols[4].strip_edges();
		rec.subject = cols[5];
		commits.push_back(rec);
	}

	return commits;
}

Vector<GitCommitLayoutRow> PMDoTGitLaneEngine::compute_lanes(const Vector<GitCommitRecord> &p_commits) {
	Vector<GitCommitLayoutRow> rows;
	if (p_commits.is_empty()) {
		return rows;
	}

	rows.resize(p_commits.size());

#ifdef PMDOT_RUST_CORE_ENABLED
	bool has_octopus = false;
	for (int r = 0; r < p_commits.size(); r++) {
		if (p_commits[r].parents.size() > 2) {
			has_octopus = true;
			break;
		}
	}
	if (!has_octopus) {
		const size_t n = static_cast<size_t>(p_commits.size());
		Vector<PMRustGitCommitIn> in_commits;
		in_commits.resize(p_commits.size());
		for (int r = 0; r < p_commits.size(); r++) {
			const GitCommitRecord &c = p_commits[r];
			PMRustGitCommitIn item = {};
			item.hash = fnv1a_64_hash(c.hash);
			item.parent_count = static_cast<uint8_t>(c.parents.size());
			if (c.parents.size() >= 1 && !c.parents[0].is_empty()) {
				item.parent0 = fnv1a_64_hash(c.parents[0]);
			}
			if (c.parents.size() >= 2 && !c.parents[1].is_empty()) {
				item.parent1 = fnv1a_64_hash(c.parents[1]);
			}
			in_commits.write[r] = item;
		}

		Vector<PMRustGitRowOut> rust_rows;
		rust_rows.resize(p_commits.size());
		Vector<PMRustGitEdgeOut> rust_edges;
		rust_edges.resize(p_commits.size() * 2 + 4);
		Vector<int32_t> rust_pass;
		rust_pass.resize(p_commits.size() * 32 + 32);

		const size_t written = pmdot_rust_compute_git_layout(
				in_commits.ptr(),
				n,
				static_cast<uint32_t>(LANE_COLOR_COUNT),
				rust_rows.ptrw(),
				rust_edges.ptrw(),
				static_cast<size_t>(rust_edges.size()),
				rust_pass.ptrw(),
				static_cast<size_t>(rust_pass.size()));

		if (written == n) {
			for (int r = 0; r < p_commits.size(); r++) {
				const PMRustGitRowOut &rr = rust_rows[r];
				GitCommitLayoutRow row;
				row.record = p_commits[r];
				row.lane = static_cast<int>(rr.lane);
				row.color_idx = static_cast<int>(rr.color_idx);
				row.has_incoming_line = (rr.has_incoming_line != 0);
				row.row_lane_count = static_cast<int>(rr.row_lane_count);

				row.pass_through_lanes.resize(static_cast<int>(rr.pass_count));
				for (uint32_t i = 0; i < rr.pass_count; i++) {
					row.pass_through_lanes.write[i] = rust_pass[rr.pass_offset + i];
				}
				row.edges_to_parents.resize(static_cast<int>(rr.edge_count));
				for (uint32_t i = 0; i < rr.edge_count; i++) {
					const PMRustGitEdgeOut &re = rust_edges[rr.edge_offset + i];
					GitLaneEdge edge;
					edge.from_lane = static_cast<int>(re.from_lane);
					edge.to_lane = static_cast<int>(re.to_lane);
					edge.color_idx = static_cast<int>(re.color_idx);
					edge.is_merge_parent = (re.is_merge_parent != 0);
					row.edges_to_parents.write[i] = edge;
				}
				row.parsed_refs = parse_refs(row.record.refs);
				row.parsed_subject = parse_conventional_subject(row.record.subject);
				rows.write[r] = row;
			}
			return rows;
		}
	}
#endif

	Vector<ActiveLaneSlot> slots;
	int next_color = 0;

	for (int r = 0; r < p_commits.size(); r++) {
		const GitCommitRecord &c = p_commits[r];
		GitCommitLayoutRow row;
		row.record = c;

		int commit_lane = find_slot_for_hash(slots, c.hash);
		if (commit_lane >= 0) {
			row.has_incoming_line = true;
			row.color_idx = slots[commit_lane].color_idx;
		} else {
			commit_lane = allocate_free_slot(slots);
			row.has_incoming_line = false;
			row.color_idx = next_color % LANE_COLOR_COUNT;
			next_color++;
			slots.write[commit_lane].color_idx = row.color_idx;
		}
		row.lane = commit_lane;

		// Snapshot pass-through lanes BEFORE releasing commit_lane and assigning parents.
		row.pass_through_lanes.resize(slots.size());
		for (int i = 0; i < slots.size(); i++) {
			if (i != commit_lane && slots[i].occupied) {
				row.pass_through_lanes.write[i] = slots[i].color_idx;
			} else {
				row.pass_through_lanes.write[i] = -1;
			}
		}

		// Consume commit_lane from active slots.
		slots.write[commit_lane].occupied = false;
		slots.write[commit_lane].target_hash = String();

		// Wire edges to parents while maintaining the invariant:
		// each distinct awaited parent hash occupies at most one active slot.
		int max_lane_used = MAX(commit_lane + 1, row.pass_through_lanes.size());
		for (int p_idx = 0; p_idx < c.parents.size(); p_idx++) {
			const String &parent_hash = c.parents[p_idx];
			if (parent_hash.is_empty()) {
				continue;
			}

			int existing_idx = find_slot_for_hash(slots, parent_hash);
			GitLaneEdge edge;
			edge.from_lane = commit_lane;
			edge.is_merge_parent = (p_idx > 0);

			if (existing_idx >= 0) {
				edge.to_lane = existing_idx;
				edge.color_idx = (p_idx == 0) ? row.color_idx : slots[existing_idx].color_idx;
			} else if (p_idx == 0) {
				slots.write[commit_lane].occupied = true;
				slots.write[commit_lane].target_hash = parent_hash;
				slots.write[commit_lane].color_idx = row.color_idx;
				edge.to_lane = commit_lane;
				edge.color_idx = row.color_idx;
			} else {
				int branch_lane = allocate_free_slot(slots);
				int branch_color = next_color % LANE_COLOR_COUNT;
				next_color++;
				slots.write[branch_lane].occupied = true;
				slots.write[branch_lane].target_hash = parent_hash;
				slots.write[branch_lane].color_idx = branch_color;
				edge.to_lane = branch_lane;
				edge.color_idx = branch_color;
			}

			max_lane_used = MAX(max_lane_used, edge.to_lane + 1);
			row.edges_to_parents.push_back(edge);
		}

		row.row_lane_count = MAX(1, max_lane_used);
		row.parsed_refs = parse_refs(row.record.refs);
		row.parsed_subject = parse_conventional_subject(row.record.subject);
		rows.write[r] = row;
	}

	return rows;
}

int PMDoTGitLaneEngine::compute_max_lanes(const Vector<GitCommitLayoutRow> &p_rows) {
	int max_lanes = 1;
	for (int i = 0; i < p_rows.size(); i++) {
		max_lanes = MAX(max_lanes, p_rows[i].row_lane_count);
	}
	return max_lanes;
}

Vector<GitRefBadge> PMDoTGitLaneEngine::parse_refs(const String &p_refs) {
	Vector<GitRefBadge> badges;
	String cleaned = p_refs.strip_edges();
	if (cleaned.is_empty()) {
		return badges;
	}

	PackedStringArray parts = cleaned.split(",", false);
	for (int i = 0; i < parts.size(); i++) {
		String item = parts[i].strip_edges();
		if (item.is_empty()) {
			continue;
		}
		GitRefBadge badge;
		if (item.begins_with("HEAD -> ")) {
			badge.is_head = true;
			badge.label = item.substr(8).strip_edges();
		} else if (item == "HEAD") {
			badge.is_head = true;
			badge.label = "HEAD";
		} else if (item.begins_with("tag: ")) {
			badge.is_tag = true;
			badge.label = item.substr(5).strip_edges();
		} else if (item.contains("/")) {
			badge.is_remote = true;
			badge.label = item;
		} else {
			badge.label = item;
		}
		badges.push_back(badge);
	}

	return badges;
}

ConventionalCommitInfo PMDoTGitLaneEngine::parse_conventional_subject(const String &p_subject) {
	ConventionalCommitInfo info;
	String trimmed = p_subject.strip_edges();
	int colon_idx = trimmed.find(":");
	if (colon_idx <= 0) {
		info.description = trimmed;
		return info;
	}

	String prefix = trimmed.substr(0, colon_idx);
	bool breaking = false;
	if (prefix.ends_with("!")) {
		breaking = true;
		prefix = prefix.substr(0, prefix.length() - 1);
	}

	String type = prefix;
	String scope;
	int open_paren = prefix.find("(");
	if (open_paren > 0 && prefix.ends_with(")")) {
		type = prefix.substr(0, open_paren);
		scope = prefix.substr(open_paren + 1, prefix.length() - open_paren - 2).strip_edges();
	}

	String lower_type = type.to_lower();
	if (!is_known_conventional_type(lower_type)) {
		info.description = trimmed;
		return info;
	}

	info.valid = true;
	info.type = lower_type;
	info.scope = scope;
	info.breaking = breaking;
	info.description = trimmed.substr(colon_idx + 1).strip_edges();
	return info;
}

String PMDoTGitLaneEngine::format_conventional_message(const String &p_type, const String &p_scope, bool p_breaking, const String &p_description) {
	String type = p_type.strip_edges().to_lower();
	if (type.is_empty()) {
		type = "chore";
	}
	String scope = p_scope.strip_edges();
	String desc = p_description.strip_edges();

	String msg = type;
	if (!scope.is_empty()) {
		msg += "(" + scope + ")";
	}
	if (p_breaking) {
		msg += "!";
	}
	msg += ": ";
	msg += desc;
	return msg;
}
