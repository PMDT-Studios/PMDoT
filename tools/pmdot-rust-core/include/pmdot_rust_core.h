/* PMDoT Engine - Rust Core C ABI (Parsers + RGBA8 Sprite Pipeline) */
#ifndef PMDOT_RUST_CORE_H
#define PMDOT_RUST_CORE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum PMRustFlowKind {
	PM_FLOW_ENTRY = 0,
	PM_FLOW_PROCESS = 1,
	PM_FLOW_DECISION = 2,
	PM_FLOW_LOOP = 3,
	PM_FLOW_RETURN = 4,
} PMRustFlowKind;

typedef struct PMRustFlowNode {
	uint32_t line;
	uint32_t kind;
	uint32_t text_offset;
	uint32_t text_len;
	int32_t parent_index;
} PMRustFlowNode;

typedef struct PMRustGitCommitIn {
	uint64_t hash;
	uint64_t parent0;
	uint64_t parent1;
	uint8_t parent_count;
} PMRustGitCommitIn;

typedef struct PMRustGitEdgeOut {
	uint32_t from_lane;
	uint32_t to_lane;
	uint32_t color_idx;
	uint8_t is_merge_parent;
} PMRustGitEdgeOut;

typedef struct PMRustGitRowOut {
	uint32_t lane;
	uint32_t color_idx;
	uint32_t row_lane_count;
	uint32_t edge_offset;
	uint32_t edge_count;
	uint32_t pass_offset;
	uint32_t pass_count;
	uint8_t has_incoming_line;
} PMRustGitRowOut;

size_t pmdot_rust_parse_flowchart(
		const uint8_t *p_src,
		size_t p_src_len,
		PMRustFlowNode *p_out_nodes,
		size_t p_out_cap);

size_t pmdot_rust_assign_git_lanes(
		const PMRustGitCommitIn *p_commits,
		size_t p_count,
		uint32_t *p_out_lanes);

size_t pmdot_rust_compute_git_layout(
		const PMRustGitCommitIn *p_commits,
		size_t p_count,
		uint32_t p_color_count,
		PMRustGitRowOut *p_out_rows,
		PMRustGitEdgeOut *p_out_edges,
		size_t p_edges_cap,
		int32_t *p_out_pass,
		size_t p_pass_cap);

void pmdot_rust_composite_rgba8(
		uint8_t *p_dst,
		const uint8_t *p_src,
		size_t p_pixel_count,
		uint8_t p_opacity);

void pmdot_rust_fill_rgba8(
		uint8_t *p_dst,
		size_t p_pixel_count,
		uint32_t p_rgba_le);

void pmdot_rust_checkerboard_rgba8(
		uint8_t *p_dst,
		uint32_t p_width,
		uint32_t p_height,
		uint32_t p_tile_size,
		uint32_t p_color_a,
		uint32_t p_color_b);

#ifdef __cplusplus
}
#endif

#endif // PMDOT_RUST_CORE_H
