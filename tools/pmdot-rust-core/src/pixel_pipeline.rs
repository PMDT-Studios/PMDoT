//! Auto-vectorized RGBA8 sprite pipeline kernels (Porter-Duff over, fill, checkerboard).

#[inline(always)]
fn div255(v: u32) -> u8 {
    ((v + 1 + (v >> 8)) >> 8) as u8
}

#[no_mangle]
pub unsafe extern "C" fn pmdot_rust_composite_rgba8(
    p_dst: *mut u8,
    p_src: *const u8,
    p_pixel_count: usize,
    p_opacity: u8,
) {
    if p_dst.is_null() || p_src.is_null() || p_pixel_count == 0 || p_opacity == 0 {
        return;
    }

    let len = p_pixel_count * 4;
    let dst = core::slice::from_raw_parts_mut(p_dst, len);
    let src = core::slice::from_raw_parts(p_src, len);
    let op = p_opacity as u32;

    for (d, s) in dst.chunks_exact_mut(4).zip(src.chunks_exact(4)) {
        let sa = if op == 255 {
            s[3] as u32
        } else {
            div255((s[3] as u32) * op) as u32
        };
        if sa == 0 {
            continue;
        }
        if sa == 255 {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = 255;
            continue;
        }

        let inv_sa = 255 - sa;
        let da = d[3] as u32;
        d[0] = div255((s[0] as u32) * sa + (d[0] as u32) * inv_sa);
        d[1] = div255((s[1] as u32) * sa + (d[1] as u32) * inv_sa);
        d[2] = div255((s[2] as u32) * sa + (d[2] as u32) * inv_sa);
        d[3] = (sa + div255(da * inv_sa) as u32).min(255) as u8;
    }
}

#[no_mangle]
pub unsafe extern "C" fn pmdot_rust_fill_rgba8(
    p_dst: *mut u8,
    p_pixel_count: usize,
    p_rgba_le: u32,
) {
    if p_dst.is_null() || p_pixel_count == 0 {
        return;
    }
    let bytes = p_rgba_le.to_le_bytes();
    let dst = core::slice::from_raw_parts_mut(p_dst, p_pixel_count * 4);
    for px in dst.chunks_exact_mut(4) {
        px.copy_from_slice(&bytes);
    }
}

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
    let tile = p_tile_size.max(1);
    let ca = p_color_a.to_le_bytes();
    let cb = p_color_b.to_le_bytes();
    let total = (p_width as usize) * (p_height as usize) * 4;
    let dst = core::slice::from_raw_parts_mut(p_dst, total);

    for y in 0..p_height {
        let ty = y / tile;
        let row_base = (y as usize) * (p_width as usize) * 4;
        for x in 0..p_width {
            let tx = x / tile;
            let c = if ((tx + ty) & 1) == 0 { &ca } else { &cb };
            let off = row_base + (x as usize) * 4;
            dst[off..off + 4].copy_from_slice(c);
        }
    }
}
