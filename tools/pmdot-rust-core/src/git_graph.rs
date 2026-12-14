//! Topological multi-lane assignment & full layout engine for PMDoT Git Graph.

use core::mem::{align_of, size_of};

#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct PMRustGitCommitIn {
    pub hash: u64,
    pub parent0: u64,
    pub parent1: u64,
    pub parent_count: u8,
}

#[repr(C)]
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct PMRustGitEdgeOut {
    pub from_lane: u32,
    pub to_lane: u32,
    pub color_idx: u32,
    pub is_merge_parent: u8,
}

#[repr(C)]
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct PMRustGitRowOut {
    pub lane: u32,
    pub color_idx: u32,
    pub row_lane_count: u32,
    pub edge_offset: u32,
    pub edge_count: u32,
    pub pass_offset: u32,
    pub pass_count: u32,
    pub has_incoming_line: u8,
}

#[derive(Clone, Copy, Default)]
struct ActiveSlot {
    target_hash: u64,
    color_idx: u32,
    occupied: bool,
}

#[inline]
fn valid_slice_params<T>(ptr: *const T, count: usize) -> bool {
    if ptr.is_null() || count == 0 {
        return false;
    }
    if (ptr as usize) % align_of::<T>() != 0 {
        return false;
    }
    match count.checked_mul(size_of::<T>()) {
        Some(bytes) => bytes <= isize::MAX as usize,
        None => false,
    }
}

#[inline]
fn find_slot(slots: &[ActiveSlot], hash: u64) -> Option<usize> {
    slots.iter().position(|s| s.occupied && s.target_hash == hash)
}

#[inline]
fn alloc_slot(slots: &mut Vec<ActiveSlot>) -> usize {
    if let Some(free) = slots.iter().position(|s| !s.occupied) {
        return free;
    }
    slots.push(ActiveSlot::default());
    slots.len() - 1
}

#[inline]
fn trim_trailing_empty(slots: &mut Vec<ActiveSlot>) {
    while let Some(last) = slots.last() {
        if !last.occupied {
            slots.pop();
        } else {
            break;
        }
    }
}

/// Assigns topological lane indices without leaking lanes on converging branches.
/// Returns peak lane width used.
#[no_mangle]
pub unsafe extern "C" fn pmdot_rust_assign_git_lanes(
    p_commits: *const PMRustGitCommitIn,
    p_count: usize,
    p_out_lanes: *mut u32,
) -> usize {
    if !valid_slice_params(p_commits, p_count) || !valid_slice_params(p_out_lanes, p_count) {
        return 0;
    }

    let commits = core::slice::from_raw_parts(p_commits, p_count);
    let out_lanes = core::slice::from_raw_parts_mut(p_out_lanes, p_count);

    let mut slots: Vec<ActiveSlot> = Vec::with_capacity(16);
    let mut peak_lanes: usize = 1;

    for (idx, c) in commits.iter().enumerate() {
        let lane = match find_slot(&slots, c.hash) {
            Some(pos) => pos,
            None => alloc_slot(&mut slots),
        };
        out_lanes[idx] = lane as u32;
        peak_lanes = peak_lanes.max(slots.len()).max(lane + 1);

        // Consume current commit lane.
        slots[lane].occupied = false;
        slots[lane].target_hash = 0;

        // Wire parent0 while preserving invariant: each distinct parent occupies <= 1 slot.
        if c.parent_count >= 1 && c.parent0 != 0 {
            if find_slot(&slots, c.parent0).is_none() {
                slots[lane].occupied = true;
                slots[lane].target_hash = c.parent0;
            }
        }
        // Wire merge parent1 if distinct and not already tracked.
        if c.parent_count >= 2 && c.parent1 != 0 && find_slot(&slots, c.parent1).is_none() {
            let merge_lane = alloc_slot(&mut slots);
            slots[merge_lane].occupied = true;
            slots[merge_lane].target_hash = c.parent1;
            peak_lanes = peak_lanes.max(slots.len());
        }

        trim_trailing_empty(&mut slots);
    }

    peak_lanes
}

/// Computes full topological layout (lanes, colors, pass-through columns, and edges)
/// matching PMDoTGitLaneEngine::compute_lanes(). Returns number of rows written.
#[no_mangle]
pub unsafe extern "C" fn pmdot_rust_compute_git_layout(
    p_commits: *const PMRustGitCommitIn,
    p_count: usize,
    p_color_count: u32,
    p_out_rows: *mut PMRustGitRowOut,
    p_out_edges: *mut PMRustGitEdgeOut,
    p_edges_cap: usize,
    p_out_pass: *mut i32,
    p_pass_cap: usize,
) -> usize {
    if !valid_slice_params(p_commits, p_count) || !valid_slice_params(p_out_rows, p_count) {
        return 0;
    }

    let color_mod = p_color_count.max(1);
    let commits = core::slice::from_raw_parts(p_commits, p_count);
    let out_rows = core::slice::from_raw_parts_mut(p_out_rows, p_count);

    let out_edges: &mut [PMRustGitEdgeOut] = if valid_slice_params(p_out_edges, p_edges_cap) {
        core::slice::from_raw_parts_mut(p_out_edges, p_edges_cap)
    } else {
        &mut []
    };
    let out_pass: &mut [i32] = if valid_slice_params(p_out_pass, p_pass_cap) {
        core::slice::from_raw_parts_mut(p_out_pass, p_pass_cap)
    } else {
        &mut []
    };

    let mut slots: Vec<ActiveSlot> = Vec::with_capacity(16);
    let mut next_color: u32 = 0;
    let mut edge_cursor: usize = 0;
    let mut pass_cursor: usize = 0;

    for (r, c) in commits.iter().enumerate() {
        let (commit_lane, has_incoming, color_idx) = match find_slot(&slots, c.hash) {
            Some(pos) => (pos, 1u8, slots[pos].color_idx),
            None => {
                let pos = alloc_slot(&mut slots);
                let col = next_color % color_mod;
                next_color = next_color.wrapping_add(1);
                slots[pos].color_idx = col;
                (pos, 0u8, col)
            }
        };

        // Snapshot pass-through lanes BEFORE releasing commit_lane.
        let pass_start = pass_cursor;
        let pass_len = slots.len();
        for (i, s) in slots.iter().enumerate() {
            if pass_cursor < out_pass.len() {
                out_pass[pass_cursor] = if i != commit_lane && s.occupied {
                    s.color_idx as i32
                } else {
                    -1
                };
                pass_cursor += 1;
            }
        }
        let pass_written = pass_cursor - pass_start;

        // Release commit lane.
        slots[commit_lane].occupied = false;
        slots[commit_lane].target_hash = 0;

        let edge_start = edge_cursor;
        let mut max_lane_used = (commit_lane + 1).max(pass_len);
        let parents = [c.parent0, c.parent1];
        let p_limit = (c.parent_count as usize).min(2);

        for p_idx in 0..p_limit {
            let parent_hash = parents[p_idx];
            if parent_hash == 0 {
                continue;
            }
            let (to_lane, edge_color) = if let Some(existing) = find_slot(&slots, parent_hash) {
                let col = if p_idx == 0 { color_idx } else { slots[existing].color_idx };
                (existing, col)
            } else if p_idx == 0 {
                slots[commit_lane].occupied = true;
                slots[commit_lane].target_hash = parent_hash;
                slots[commit_lane].color_idx = color_idx;
                (commit_lane, color_idx)
            } else {
                let branch_lane = alloc_slot(&mut slots);
                let branch_color = next_color % color_mod;
                next_color = next_color.wrapping_add(1);
                slots[branch_lane].occupied = true;
                slots[branch_lane].target_hash = parent_hash;
                slots[branch_lane].color_idx = branch_color;
                (branch_lane, branch_color)
            };

            max_lane_used = max_lane_used.max(to_lane + 1);
            if edge_cursor < out_edges.len() {
                out_edges[edge_cursor] = PMRustGitEdgeOut {
                    from_lane: commit_lane as u32,
                    to_lane: to_lane as u32,
                    color_idx: edge_color,
                    is_merge_parent: if p_idx > 0 { 1 } else { 0 },
                };
                edge_cursor += 1;
            }
        }

        trim_trailing_empty(&mut slots);

        out_rows[r] = PMRustGitRowOut {
            lane: commit_lane as u32,
            color_idx,
            row_lane_count: max_lane_used.max(1) as u32,
            edge_offset: edge_start as u32,
            edge_count: (edge_cursor - edge_start) as u32,
            pass_offset: pass_start as u32,
            pass_count: pass_written as u32,
            has_incoming_line: has_incoming,
        };
    }

    p_count
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn converging_branches_do_not_leak_lanes() {
        // Merge commit M(10) -> parents A(20), B(30); both A and B -> root R(40)
        let commits = [
            PMRustGitCommitIn { hash: 10, parent0: 20, parent1: 30, parent_count: 2 },
            PMRustGitCommitIn { hash: 20, parent0: 40, parent1: 0, parent_count: 1 },
            PMRustGitCommitIn { hash: 30, parent0: 40, parent1: 0, parent_count: 1 },
            PMRustGitCommitIn { hash: 40, parent0: 0, parent1: 0, parent_count: 0 },
        ];
        let mut lanes = [0u32; 4];
        let peak = unsafe { pmdot_rust_assign_git_lanes(commits.as_ptr(), commits.len(), lanes.as_mut_ptr()) };
        assert_eq!(peak, 2);
        assert_eq!(lanes, [0, 0, 1, 0]);
    }

    #[test]
    fn full_layout_emits_merge_and_convergence_edges() {
        let commits = [
            PMRustGitCommitIn { hash: 10, parent0: 20, parent1: 30, parent_count: 2 },
            PMRustGitCommitIn { hash: 20, parent0: 40, parent1: 0, parent_count: 1 },
            PMRustGitCommitIn { hash: 30, parent0: 40, parent1: 0, parent_count: 1 },
            PMRustGitCommitIn { hash: 40, parent0: 0, parent1: 0, parent_count: 0 },
        ];
        let mut rows = [PMRustGitRowOut::default(); 4];
        let mut edges = [PMRustGitEdgeOut::default(); 16];
        let mut pass = [-1i32; 32];
        let n = unsafe {
            pmdot_rust_compute_git_layout(
                commits.as_ptr(),
                commits.len(),
                5,
                rows.as_mut_ptr(),
                edges.as_mut_ptr(),
                edges.len(),
                pass.as_mut_ptr(),
                pass.len(),
            )
        };
        assert_eq!(n, 4);
        assert_eq!(rows[0].lane, 0);
        assert_eq!(rows[0].edge_count, 2);
        assert_eq!(edges[1].to_lane, 1);
        assert_eq!(edges[1].is_merge_parent, 1);
        // Commit 30 on lane 1 converges back to root 40 on lane 0
        assert_eq!(rows[2].lane, 1);
        assert_eq!(edges[rows[2].edge_offset as usize].to_lane, 0);
        assert_eq!(rows[3].lane, 0);
    }

    #[test]
    fn null_pointers_return_zero_safely() {
        let peak = unsafe { pmdot_rust_assign_git_lanes(core::ptr::null(), 5, core::ptr::null_mut()) };
        assert_eq!(peak, 0);
    }
}
