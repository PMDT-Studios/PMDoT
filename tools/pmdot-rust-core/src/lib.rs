//! PMDoT Engine Rust Core — Zero-GC C ABI for DevTools parsers & RGBA8 sprite pipeline.

pub mod flowchart;
pub mod git_graph;
pub mod pixel_pipeline;

pub use flowchart::{pmdot_rust_parse_flowchart, PMRustFlowNode};
pub use git_graph::{pmdot_rust_assign_git_lanes, PMRustGitCommitIn};
pub use pixel_pipeline::{
    pmdot_rust_checkerboard_rgba8, pmdot_rust_composite_rgba8, pmdot_rust_fill_rgba8,
};
