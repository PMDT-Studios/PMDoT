//! Topological multi-lane assignment for PMDoT Git Graph.

#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct PMRustGitCommitIn {
    pub hash: u64,
    pub parent0: u64,
    pub parent1: u64,
    pub parent_count: u8,
}

#[no_mangle]
pub unsafe extern "C" fn pmdot_rust_assign_git_lanes(
    p_commits: *const PMRustGitCommitIn,
    p_count: usize,
    p_out_lanes: *mut u32,
) -> usize {
    if p_commits.is_null() || p_out_lanes.is_null() || p_count == 0 {
        return 0;
    }

    let commits = core::slice::from_raw_parts(p_commits, p_count);
    let out_lanes = core::slice::from_raw_parts_mut(p_out_lanes, p_count);

    let mut active_tips: Vec<Option<u64>> = Vec::with_capacity(16);

    for (idx, c) in commits.iter().enumerate() {
        let lane = if let Some(pos) = active_tips.iter().position(|t| *t == Some(c.hash)) {
            pos
        } else if let Some(free_pos) = active_tips.iter().position(|t| t.is_none()) {
            active_tips[free_pos] = Some(c.hash);
            free_pos
        } else {
            active_tips.push(Some(c.hash));
            active_tips.len() - 1
        };

        out_lanes[idx] = lane as u32;

        if c.parent_count == 0 {
            active_tips[lane] = None;
        } else {
            active_tips[lane] = Some(c.parent0);
            if c.parent_count >= 2 && c.parent1 != 0 {
                if !active_tips.iter().any(|t| *t == Some(c.parent1)) {
                    if let Some(free_pos) = active_tips.iter().position(|t| t.is_none()) {
                        active_tips[free_pos] = Some(c.parent1);
                    } else {
                        active_tips.push(Some(c.parent1));
                    }
                }
            }
        }
    }

    active_tips.len()
}
