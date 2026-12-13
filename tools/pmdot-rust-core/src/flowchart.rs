//! Fast single-pass UTF-8 C#/C++ control-flow scanner for PMDoT Code Flowchart.
//! Handles multi-line block comments `/* ... */`, line comments `//`, string/char
//! literals, C# verbatim strings `@"..."`, and strict FFI bounds/alignment checks.

use core::mem::{align_of, size_of};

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

fn is_disallowed_entry(line: &[u8]) -> bool {
    starts_with_kw(line, b"catch")
        || starts_with_kw(line, b"using")
        || starts_with_kw(line, b"namespace")
        || starts_with_kw(line, b"class")
        || starts_with_kw(line, b"struct")
        || starts_with_kw(line, b"enum")
        || starts_with_kw(line, b"return")
        || starts_with_kw(line, b"throw")
}

fn classify_clean_line(trimmed: &[u8]) -> Option<u32> {
    if trimmed.is_empty() {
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
        || starts_with_kw(trimmed, b"do")
    {
        return Some(3);
    }
    if starts_with_kw(trimmed, b"return") || starts_with_kw(trimmed, b"throw") {
        return Some(4);
    }
    if !is_disallowed_entry(trimmed)
        && trimmed.contains(&b'(')
        && trimmed.contains(&b')')
        && !trimmed.ends_with(b";")
        && !trimmed.contains(&b'=')
    {
        return Some(0);
    }
    None
}

/// Strips comments/strings on a single line while preserving multiline state (`in_block_comment`, `in_verbatim_string`).
fn extract_code_slice<'a>(
    line: &'a [u8],
    in_block_comment: &mut bool,
    in_verbatim_string: &mut bool,
    scratch: &mut Vec<u8>,
) {
    scratch.clear();
    let n = line.len();
    let mut i = 0usize;
    let mut in_str = false;
    let mut in_chr = false;

    while i < n {
        let c = line[i];
        let next = if i + 1 < n { line[i + 1] } else { 0 };

        if *in_block_comment {
            if c == b'*' && next == b'/' {
                *in_block_comment = false;
                i += 2;
            } else {
                i += 1;
            }
            continue;
        }
        if *in_verbatim_string {
            if c == b'"' {
                if next == b'"' {
                    i += 2;
                } else {
                    *in_verbatim_string = false;
                    i += 1;
                }
            } else {
                i += 1;
            }
            continue;
        }
        if in_str {
            if c == b'\\' && i + 1 < n {
                i += 2;
            } else {
                if c == b'"' {
                    in_str = false;
                }
                i += 1;
            }
            continue;
        }
        if in_chr {
            if c == b'\\' && i + 1 < n {
                i += 2;
            } else {
                if c == b'\'' {
                    in_chr = false;
                }
                i += 1;
            }
            continue;
        }

        if c == b'/' && next == b'/' {
            break;
        }
        if c == b'/' && next == b'*' {
            *in_block_comment = true;
            i += 2;
            continue;
        }
        if c == b'@' && next == b'"' {
            *in_verbatim_string = true;
            i += 2;
            continue;
        }
        if c == b'"' {
            in_str = true;
            i += 1;
            continue;
        }
        if c == b'\'' {
            in_chr = true;
            i += 1;
            continue;
        }

        scratch.push(c);
        i += 1;
    }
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
    if p_src_len > isize::MAX as usize || p_src_len > u32::MAX as usize {
        return 0;
    }
    if (p_out_nodes as usize) % align_of::<PMRustFlowNode>() != 0 {
        return 0;
    }
    match p_out_cap.checked_mul(size_of::<PMRustFlowNode>()) {
        Some(bytes) if bytes <= isize::MAX as usize => {}
        _ => return 0,
    }

    let src = core::slice::from_raw_parts(p_src, p_src_len);
    let out = core::slice::from_raw_parts_mut(p_out_nodes, p_out_cap);

    let mut count = 0usize;
    let mut last_entry: i32 = -1;
    let mut line_num: u32 = 1;
    let mut pos: usize = 0;
    let mut in_block_comment = false;
    let mut in_verbatim_string = false;
    let mut scratch: Vec<u8> = Vec::with_capacity(256);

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
        while s < line_end && matches!(src[s], b' ' | b'\t' | b'\r') {
            s += 1;
        }
        let mut e = line_end;
        while e > s && matches!(src[e - 1], b' ' | b'\t' | b'\r') {
            e -= 1;
        }

        extract_code_slice(&src[s..e], &mut in_block_comment, &mut in_verbatim_string, &mut scratch);
        let trimmed = {
            let mut ts = 0usize;
            while ts < scratch.len() && matches!(scratch[ts], b' ' | b'\t' | b'\r') {
                ts += 1;
            }
            let mut te = scratch.len();
            while te > ts && matches!(scratch[te - 1], b' ' | b'\t' | b'\r') {
                te -= 1;
            }
            &scratch[ts..te]
        };

        if let Some(kind) = classify_clean_line(trimmed) {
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

        line_num = line_num.saturating_add(1);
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

    #[test]
    fn ignores_multiline_block_comments_and_verbatim_strings() {
        let code = b"void Run() {\n  /*\n  if (fake_in_comment) {}\n  */\n  string s = @\"\n  while (fake_in_string) {}\n  \";\n  return;\n}\n";
        let mut nodes = [PMRustFlowNode {
            line: 0,
            kind: 0,
            text_offset: 0,
            text_len: 0,
            parent_index: -1,
        }; 8];
        let n = unsafe { pmdot_rust_parse_flowchart(code.as_ptr(), code.len(), nodes.as_mut_ptr(), 8) };
        assert_eq!(n, 2);
        assert_eq!(nodes[0].kind, 0);
        assert_eq!(nodes[1].kind, 4);
    }
}
