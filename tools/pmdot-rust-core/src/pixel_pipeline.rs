//! Auto-vectorized RGBA8 sprite pipeline kernels (correct straight-alpha Porter-Duff over,
//! fill, and zero-division checkerboard) with hardened FFI bounds & aliasing checks.

#[inline(always)]
fn div255(v: u32) -> u32 {
    (v + 1 + (v >> 8)) >> 8
}

#[inline]
fn checked_rgba8_len(pixel_count: usize) -> Option<usize> {
    let bytes = pixel_count.checked_mul(4)?;
    if bytes == 0 || bytes > isize::MAX as usize {
        return None;
    }
    Some(bytes)
}

#[inline]
fn ranges_overlap(a: *const u8, b: *const u8, len: usize) -> bool {
    let a_start = a as usize;
    let b_start = b as usize;
    let a_end = a_start.saturating_add(len);
    let b_end = b_start.saturating_add(len);
    a_start < b_end && b_start < a_end
}

/// Straight-alpha Porter-Duff Source-Over composite: `dst = src OVER dst`.
/// Preserves true straight-alpha RGB values even when compositing onto transparent pixels.
#[no_mangle]
pub unsafe extern "C" fn pmdot_rust_composite_rgba8(
    p_dst: *mut u8,
    p_src: *const u8,
    p_pixel_count: usize,
    p_opacity: u8,
) {
    if p_dst.is_null() || p_src.is_null() || p_opacity == 0 {
        return;
    }
    let len = match checked_rgba8_len(p_pixel_count) {
        Some(v) => v,
        None => return,
    };
    if ranges_overlap(p_dst as *const u8, p_src, len) {
        return;
    }

    let dst = core::slice::from_raw_parts_mut(p_dst, len);
    let src = core::slice::from_raw_parts(p_src, len);
    let op = p_opacity as u32;

    for (d, s) in dst.chunks_exact_mut(4).zip(src.chunks_exact(4)) {
        let sa = if op == 255 {
            s[3] as u32
        } else {
            div255((s[3] as u32) * op)
        };
        if sa == 0 {
            continue;
        }
        let da = d[3] as u32;
        if sa == 255 || da == 0 {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = sa as u8;
            continue;
        }

        let inv_sa = 255 - sa;
        let da_scaled = div255(da * inv_sa);
        let out_a = (sa + da_scaled).min(255);
        if out_a == 0 {
            d[0] = 0;
            d[1] = 0;
            d[2] = 0;
            d[3] = 0;
            continue;
        }

        let half = out_a >> 1;
        d[0] = (((s[0] as u32) * sa + (d[0] as u32) * da_scaled + half) / out_a).min(255) as u8;
        d[1] = (((s[1] as u32) * sa + (d[1] as u32) * da_scaled + half) / out_a).min(255) as u8;
        d[2] = (((s[2] as u32) * sa + (d[2] as u32) * da_scaled + half) / out_a).min(255) as u8;
        d[3] = out_a as u8;
    }
}

#[no_mangle]
pub unsafe extern "C" fn pmdot_rust_fill_rgba8(
    p_dst: *mut u8,
    p_pixel_count: usize,
    p_rgba_le: u32,
) {
    if p_dst.is_null() {
        return;
    }
    let len = match checked_rgba8_len(p_pixel_count) {
        Some(v) => v,
        None => return,
    };
    let bytes = p_rgba_le.to_le_bytes();
    let dst = core::slice::from_raw_parts_mut(p_dst, len);
    for px in dst.chunks_exact_mut(4) {
        px.copy_from_slice(&bytes);
    }
}

/// Generates an RGBA8 checkerboard without per-pixel integer division.
#[no_mangle]
pub unsafe extern "C" fn pmdot_rust_checkerboard_rgba8(
    p_dst: *mut u8,
    p_width: u32,
    p_height: u32,
    p_tile_size: u32,
    p_color_a: u32,
    p_color_b: u32,
) {
    if p_dst.is_null() || p_width == 0 || p_height == 0 {
        return;
    }
    let pixels = match (p_width as usize).checked_mul(p_height as usize) {
        Some(v) => v,
        None => return,
    };
    let total = match checked_rgba8_len(pixels) {
        Some(v) => v,
        None => return,
    };

    let tile = p_tile_size.max(1) as usize;
    let w = p_width as usize;
    let h = p_height as usize;
    let ca = p_color_a.to_le_bytes();
    let cb = p_color_b.to_le_bytes();
    let dst = core::slice::from_raw_parts_mut(p_dst, total);

    let mut ty = 0usize;
    let mut y_rem = tile;
    for y in 0..h {
        let row = &mut dst[y * w * 4..(y + 1) * w * 4];
        let mut parity = ty & 1;
        let mut x = 0usize;
        while x < w {
            let run = (w - x).min(tile);
            let color = if parity == 0 { &ca } else { &cb };
            let slice = &mut row[x * 4..(x + run) * 4];
            for px in slice.chunks_exact_mut(4) {
                px.copy_from_slice(color);
            }
            x += run;
            parity ^= 1;
        }
        y_rem -= 1;
        if y_rem == 0 {
            y_rem = tile;
            ty ^= 1;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn composite_over_transparent_preserves_straight_alpha_rgb() {
        let mut dst = [0u8, 0, 0, 0];
        let src = [255u8, 0, 0, 128];
        unsafe { pmdot_rust_composite_rgba8(dst.as_mut_ptr(), src.as_ptr(), 1, 255) };
        assert_eq!(dst, [255, 0, 0, 128]);
    }

    #[test]
    fn composite_semi_transparent_over_opaque_blends_correctly() {
        let mut dst = [0u8, 0, 255, 255];
        let src = [255u8, 0, 0, 128];
        unsafe { pmdot_rust_composite_rgba8(dst.as_mut_ptr(), src.as_ptr(), 1, 255) };
        assert!((dst[0] as i32 - 128).abs() <= 1);
        assert_eq!(dst[1], 0);
        assert!((dst[2] as i32 - 127).abs() <= 1);
        assert_eq!(dst[3], 255);
    }

    #[test]
    fn checkerboard_and_fill_work_without_overflow() {
        let mut buf = [0u8; 4 * 4 * 4];
        let a = u32::from_le_bytes([16, 18, 24, 255]);
        let b = u32::from_le_bytes([23, 26, 35, 255]);
        unsafe { pmdot_rust_checkerboard_rgba8(buf.as_mut_ptr(), 4, 4, 2, a, b) };
        assert_eq!(&buf[0..4], &[16, 18, 24, 255]);
        assert_eq!(&buf[8..12], &[23, 26, 35, 255]);
        assert_eq!(&buf[(2 * 4) * 4..(2 * 4) * 4 + 4], &[23, 26, 35, 255]);
        // Overflow guard must not panic.
        unsafe { pmdot_rust_fill_rgba8(buf.as_mut_ptr(), usize::MAX, a) };
    }
}
