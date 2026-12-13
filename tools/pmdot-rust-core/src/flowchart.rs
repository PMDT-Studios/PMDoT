//! Fast zero-allocation C#/C++ control-flow parser for PMDoT Code Flowchart.

#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct PMRustFlowNode {
    pub line: u32,
    pub kind: u32, // 0=Entry, 1=Process, 2=Decision, 3=Loop, 4=Return
    pub text_offset: u32,
    pub text_len: u32,
    pub parent_index: i32,
}

#[inline]
fn starts_with_kw(line: &[u8], kw: &[u8]) -> bool {
    if line.len() < kw.len() || &line[..kw.len()] != kw {
        return false;
    }
    if line.len() == kw.len() {
        return true;
    }
    let next = line[kw.len()];
    !next.is_ascii_alphanumeric() && next != b'_'
}

fn classify_line(trimmed: &[u8]) -> Option<u32> {
    if trimmed.is_empty() || trimmed.starts_with(b"//") || trimmed.starts_with(b"/*") || trimmed.starts_with(b"*") {
        return None;
    }
    if starts_with_kw(trimmed, b"if")
        || starts_with_kw(trimmed, b"else")
        || starts_with_kw(trimmed, b"switch")
        || starts_with_kw(trimmed, b"match")
    {
        return Some(2);
    }
    if starts_with_kw(trimmed, b"for")
        || starts_with_kw(trimmed, b"foreach")
        || starts_with_kw(trimmed, b"while")
    {
        return Some(3);
    }
    if starts_with_kw(trimmed, b"return") || starts_with_kw(trimmed, b"throw") {
        return Some(4);
    }
    if trimmed.contains(&b'(') && trimmed.contains(&b')') && !trimmed.ends_with(b";") {
        return Some(0);
    }
    None
}

#[no_mangle]
pub unsafe extern "C" fn pmdot_rust_parse_flowchart(
    p_src: *const u8,
    p_src_len: usize,
    p_out_nodes: *mut PMRustFlowNode,
    p_out_cap: usize,
) -> usize {
    if p_src.is_null() || p_out_nodes.is_null() || p_src_len == 0 || p_out_cap == 0 {
        return 0;
    }
    let src = core::slice::from_raw_parts(p_src, p_src_len);
    let out = core::slice::from_raw_parts_mut(p_out_nodes, p_out_cap);

    let mut count = 0usize;
    let mut last_entry: i32 = -1;
    let mut line_num: u32 = 1;
    let mut pos: usize = 0;

    while pos < src.len() && count < out.len() {
        let line_start = pos;
        while pos < src.len() && src[pos] != b'\n' {
            pos += 1;
        }
        let line_end = pos;
        if pos < src.len() && src[pos] == b'\n' {
            pos += 1;
        }

        let mut s = line_start;
        while s < line_end && (src[s] == b' ' || src[s] == b'\t' || src[s] == b'\r') {
            s += 1;
        }
        let mut e = line_end;
        while e > s && (src[e - 1] == b' ' || src[e - 1] == b'\t' || src[e - 1] == b'\r') {
            e -= 1;
        }

        if let Some(kind) = classify_line(&src[s..e]) {
            let parent_index = if kind == 0 {
                last_entry = count as i32;
                -1
            } else {
                last_entry
            };
            out[count] = PMRustFlowNode {
                line: line_num,
                kind,
                text_offset: s as u32,
                text_len: (e - s) as u32,
                parent_index,
            };
            count += 1;
        }

        line_num += 1;
    }

    count
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_basic_control_flow() {
        let code = b"void Update() {\n  if (x > 0) {\n    for (int i = 0; i < 4; i++) {}\n    return;\n  }\n}\n";
        let mut nodes = [PMRustFlowNode {
            line: 0,
            kind: 0,
            text_offset: 0,
            text_len: 0,
            parent_index: -1,
        }; 8];
        let n = unsafe { pmdot_rust_parse_flowchart(code.as_ptr(), code.len(), nodes.as_mut_ptr(), 8) };
        assert_eq!(n, 4);
        assert_eq!(nodes[0].kind, 0);
        assert_eq!(nodes[1].kind, 2);
        assert_eq!(nodes[2].kind, 3);
        assert_eq!(nodes[3].kind, 4);
    }
}
