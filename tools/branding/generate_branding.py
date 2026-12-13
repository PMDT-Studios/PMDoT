#!/usr/bin/env python3
"""PMDT Studios SVG Vectorization & Branding Asset Pipeline.

Generates true geometric <path> SVGs (via Marching Squares + Ramer-Douglas-Peucker
simplification), clean zero-halo RGBA PNGs, and multi-resolution Windows ICO files
from `d:\\PMDoT\\branding\\source\\Logo-PMDT.png` into `d:\\PMDoT\\branding\\generated\\`.
"""

from __future__ import annotations

import math
import time
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont


REPO_ROOT = Path(__file__).resolve().parents[2]
SOURCE_LOGO_PATH = REPO_ROOT / "branding" / "source" / "Logo-PMDT.png"
OUTPUT_DIR = REPO_ROOT / "branding" / "generated"

# Official PMDoT theme palette accents (matches PMDoTThemeTokens)
BG_BASE_HEX = "#07080b"
BG_BASE_RGB = (7, 8, 11)
PURPLE_ACCENT_HEX = "#8b5cf6"
PURPLE_ACCENT_RGB = (139, 92, 246)
EMERALD_ACCENT_HEX = "#10b981"
EMERALD_ACCENT_RGB = (16, 185, 129)
MONO_ICON_HEX = "#e0e0e0"

ICO_SIZES = [16, 24, 32, 48, 64, 128, 256]


def compute_luminance(rgb: np.ndarray) -> np.ndarray:
    """Compute Rec.709 relative luminance in [0, 255] from RGB float/uint8 array."""
    rgb_f = rgb.astype(np.float32)
    return 0.2126 * rgb_f[..., 0] + 0.7152 * rgb_f[..., 1] + 0.0722 * rgb_f[..., 2]


def rgb_to_hex(rgb: tuple[int, int, int]) -> str:
    return f"#{rgb[0]:02x}{rgb[1]:02x}{rgb[2]:02x}"


def extract_color_and_alpha(
    source_img: Image.Image,
) -> tuple[tuple[int, int, int], str, np.ndarray, np.ndarray, tuple[int, int, int, int]]:
    """Extract official cream foreground RGB, hex, clean alpha, luminance, and tight bbox."""
    rgb = np.array(source_img.convert("RGB"), dtype=np.uint8)
    lum = compute_luminance(rgb)

    fg_pixels = rgb[lum > 160.0]
    if fg_pixels.size == 0:
        raise RuntimeError("No foreground pixels with luminance > 160 found in source logo.")

    median_rgb = np.median(fg_pixels, axis=0)
    fg_rgb = (int(round(median_rgb[0])), int(round(median_rgb[1])), int(round(median_rgb[2])))
    fg_hex = rgb_to_hex(fg_rgb)

    # Smooth antialiased alpha normalized from black background without haloing.
    alpha = np.clip((lum - 25.0) / (215.0 - 25.0), 0.0, 1.0).astype(np.float32)

    mask = lum > 120.0
    ys, xs = np.where(mask)
    if ys.size == 0:
        raise RuntimeError("No foreground pixels with luminance > 120 found in source logo.")
    bbox = (int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max()))

    return fg_rgb, fg_hex, alpha, lum, bbox


def build_square_padded_field(
    field: np.ndarray,
    bbox: tuple[int, int, int, int],
    target_size: int,
    margin_ratio: float,
    resample: Image.Resampling,
) -> tuple[np.ndarray, float, float, float]:
    """Crop field symmetrically around bbox center into a padded square and resize.

    Returns:
        resized: (target_size, target_size) float32 array.
        emblem_offset_x: left coordinate of emblem bbox in resized space.
        emblem_offset_y: top coordinate of emblem bbox in resized space.
        emblem_square_span: side length of emblem square in resized space.
    """
    x0, y0, x1, y1 = bbox
    w = x1 - x0 + 1
    h = y1 - y0 + 1
    side = float(max(w, h))

    # Map emblem max(w, h) to target_size * (1 - 2 * margin_ratio).
    usable = target_size * (1.0 - 2.0 * margin_ratio)
    scale = usable / side
    pad_src = (target_size * margin_ratio) / scale

    cx = (x0 + x1 + 1) * 0.5
    cy = (y0 + y1 + 1) * 0.5
    crop_half = side * 0.5 + pad_src

    src_x0 = cx - crop_half
    src_y0 = cy - crop_half
    src_x1 = cx + crop_half
    src_y1 = cy + crop_half

    # Use Pillow affine/resize transform in float ('F') mode for exact sub-pixel alignment.
    pil_field = Image.fromarray(field.astype(np.float32), mode="F")
    pil_resized = pil_field.transform(
        (target_size, target_size),
        Image.Transform.EXTENT,
        (src_x0, src_y0, src_x1, src_y1),
        resample=resample,
        fillcolor=0.0,
    )
    resized = np.array(pil_resized, dtype=np.float32)

    # Zero-clamp a 2px outer border so all contours close strictly inside the grid.
    resized[:2, :] = 0.0
    resized[-2:, :] = 0.0
    resized[:, :2] = 0.0
    resized[:, -2:] = 0.0

    margin_px = target_size * margin_ratio
    return resized, margin_px, margin_px, usable


def marching_squares(field: np.ndarray, iso: float = 120.0) -> list[np.ndarray]:
    """Extract all closed boundary polylines from a 2D scalar field via Marching Squares.

    Uses unique integer grid-edge keys so adjacent cells chain without floating-point gaps,
    plus asymptotic center-value saddle disambiguation for cases 5 and 10.
    """
    h, w = field.shape
    v0 = field[:-1, :-1]  # TL
    v1 = field[:-1, 1:]   # TR
    v2 = field[1:, 1:]    # BR
    v3 = field[1:, :-1]   # BL

    cases = (
        ((v0 >= iso).astype(np.uint8) << 3)
        | ((v1 >= iso).astype(np.uint8) << 2)
        | ((v2 >= iso).astype(np.uint8) << 1)
        | (v3 >= iso).astype(np.uint8)
    )

    active_ys, active_xs = np.where((cases != 0) & (cases != 15))
    if active_ys.size == 0:
        return []

    # Edge table: maps case -> list of (edge_a, edge_b) where 0=N, 1=E, 2=S, 3=W.
    simple_table: dict[int, tuple[tuple[int, int], ...]] = {
        1: ((3, 2),),
        14: ((3, 2),),
        2: ((2, 1),),
        13: ((2, 1),),
        3: ((3, 1),),
        12: ((3, 1),),
        4: ((0, 1),),
        11: ((0, 1),),
        6: ((0, 2),),
        9: ((0, 2),),
        7: ((3, 0),),
        8: ((3, 0),),
    }

    # Adjacency list over unique edge keys: (orientation, ey, ex)
    # orientation 0 = horizontal edge between (ex, ey) and (ex + 1, ey)
    # orientation 1 = vertical edge between (ex, ey) and (ex, ey + 1)
    adj: dict[tuple[int, int, int], list[tuple[int, int, int]]] = {}
    edge_coords: dict[tuple[int, int, int], tuple[float, float]] = {}

    def get_edge_key(y: int, x: int, side_id: int) -> tuple[int, int, int]:
        if side_id == 0:  # North: horizontal at (y, x)
            key = (0, y, x)
            if key not in edge_coords:
                a = float(field[y, x])
                b = float(field[y, x + 1])
                denom = b - a
                t = 0.5 if abs(denom) < 1e-6 else max(0.0, min(1.0, (iso - a) / denom))
                edge_coords[key] = (x + t + 0.5, y + 0.5)
            return key
        if side_id == 2:  # South: horizontal at (y + 1, x)
            key = (0, y + 1, x)
            if key not in edge_coords:
                a = float(field[y + 1, x])
                b = float(field[y + 1, x + 1])
                denom = b - a
                t = 0.5 if abs(denom) < 1e-6 else max(0.0, min(1.0, (iso - a) / denom))
                edge_coords[key] = (x + t + 0.5, y + 1.5)
            return key
        if side_id == 3:  # West: vertical at (y, x)
            key = (1, y, x)
            if key not in edge_coords:
                a = float(field[y, x])
                b = float(field[y + 1, x])
                denom = b - a
                t = 0.5 if abs(denom) < 1e-6 else max(0.0, min(1.0, (iso - a) / denom))
                edge_coords[key] = (x + 0.5, y + t + 0.5)
            return key
        # East (side_id == 1): vertical at (y, x + 1)
        key = (1, y, x + 1)
        if key not in edge_coords:
            a = float(field[y, x + 1])
            b = float(field[y + 1, x + 1])
            denom = b - a
            t = 0.5 if abs(denom) < 1e-6 else max(0.0, min(1.0, (iso - a) / denom))
            edge_coords[key] = (x + 1.5, y + t + 0.5)
        return key

    for idx in range(active_ys.size):
        y = int(active_ys[idx])
        x = int(active_xs[idx])
        c = int(cases[y, x])
        if c == 5:
            center = 0.25 * (float(v0[y, x]) + float(v1[y, x]) + float(v2[y, x]) + float(v3[y, x]))
            pairs = ((3, 0), (2, 1)) if center >= iso else ((0, 1), (3, 2))
        elif c == 10:
            center = 0.25 * (float(v0[y, x]) + float(v1[y, x]) + float(v2[y, x]) + float(v3[y, x]))
            pairs = ((0, 1), (3, 2)) if center >= iso else ((3, 0), (2, 1))
        else:
            pairs = simple_table[c]

        for sa, sb in pairs:
            ka = get_edge_key(y, x, sa)
            kb = get_edge_key(y, x, sb)
            adj.setdefault(ka, []).append(kb)
            adj.setdefault(kb, []).append(ka)

    # Chain edges into closed loops.
    visited_edges: set[tuple[tuple[int, int, int], tuple[int, int, int]]] = set()
    contours: list[np.ndarray] = []

    for start_node in adj:
        for neighbor in adj[start_node]:
            edge_id = (start_node, neighbor) if start_node < neighbor else (neighbor, start_node)
            if edge_id in visited_edges:
                continue

            loop_pts = [edge_coords[start_node]]
            prev_node = start_node
            curr_node = neighbor
            visited_edges.add(edge_id)

            while curr_node != start_node:
                loop_pts.append(edge_coords[curr_node])
                next_node = None
                for cand in adj[curr_node]:
                    if cand == prev_node:
                        continue
                    cand_edge = (curr_node, cand) if curr_node < cand else (cand, curr_node)
                    if cand_edge not in visited_edges:
                        next_node = cand
                        visited_edges.add(cand_edge)
                        break
                if next_node is None:
                    break
                prev_node, curr_node = curr_node, next_node

            if len(loop_pts) >= 3:
                contours.append(np.array(loop_pts, dtype=np.float64))

    return contours


def polygon_area(pts: np.ndarray) -> float:
    """Compute unsigned polygon area via the shoelace formula."""
    x = pts[:, 0]
    y = pts[:, 1]
    return 0.5 * float(abs(np.dot(x, np.roll(y, -1)) - np.dot(y, np.roll(x, -1))))


def _point_line_distance(pts: np.ndarray, a: np.ndarray, b: np.ndarray) -> np.ndarray:
    """Perpendicular distance from each point in pts to segment a-b."""
    ab = b - a
    len_sq = float(ab[0] * ab[0] + ab[1] * ab[1])
    if len_sq <= 1e-12:
        diff = pts - a
        return np.hypot(diff[:, 0], diff[:, 1])
    # Area of parallelogram / |ab|
    cross = np.abs(ab[0] * (pts[:, 1] - a[1]) - ab[1] * (pts[:, 0] - a[0]))
    return cross / math.sqrt(len_sq)


def rdp_open(pts: np.ndarray, epsilon: float) -> np.ndarray:
    """Iterative Ramer-Douglas-Peucker simplification for an open polyline."""
    n = len(pts)
    if n <= 2:
        return pts

    keep = np.zeros(n, dtype=bool)
    keep[0] = True
    keep[n - 1] = True
    stack = [(0, n - 1)]

    while stack:
        i0, i1 = stack.pop()
        if i1 - i0 <= 1:
            continue
        dists = _point_line_distance(pts[i0 + 1 : i1], pts[i0], pts[i1])
        rel_idx = int(np.argmax(dists))
        max_dist = float(dists[rel_idx])
        if max_dist > epsilon:
            split = i0 + 1 + rel_idx
            keep[split] = True
            stack.append((i0, split))
            stack.append((split, i1))

    return pts[keep]


def rdp_closed(pts: np.ndarray, epsilon: float) -> np.ndarray:
    """Closed-polygon Ramer-Douglas-Peucker simplification anchored on extremal vertices."""
    n = len(pts)
    if n <= 4:
        return pts

    # Anchor on antipodal extremal points so flat segments are never arbitrarily split.
    centroid = np.mean(pts, axis=0)
    idx_a = int(np.argmax(np.sum((pts - centroid) ** 2, axis=1)))
    idx_b = int(np.argmax(np.sum((pts - pts[idx_a]) ** 2, axis=1)))

    if idx_a == idx_b:
        return pts

    if idx_a > idx_b:
        idx_a, idx_b = idx_b, idx_a

    chain1 = pts[idx_a : idx_b + 1]
    chain2 = np.vstack([pts[idx_b:], pts[: idx_a + 1]])

    simp1 = rdp_open(chain1, epsilon)
    simp2 = rdp_open(chain2, epsilon)

    merged = np.vstack([simp1[:-1], simp2[:-1]])

    # Remove consecutive duplicate vertices if any.
    if len(merged) >= 3:
        diffs = np.hypot(
            merged[:, 0] - np.roll(merged[:, 0], 1),
            merged[:, 1] - np.roll(merged[:, 1], 1),
        )
        merged = merged[diffs > 1e-4]

    return merged


def normalize_contours(
    contours: list[np.ndarray],
    src_size: float,
    target_size: float,
) -> list[np.ndarray]:
    """Scale contour coordinates from [0, src_size] into [0, target_size]."""
    scale = target_size / src_size
    return [c * scale for c in contours]


def contours_to_svg_path_d(contours: list[np.ndarray], decimals: int = 2) -> str:
    """Format closed polygons as a single SVG path `d` attribute string."""
    fmt = f"{{:.{decimals}f}}"
    segments: list[str] = []
    for poly in contours:
        if len(poly) < 3:
            continue
        coords = [(fmt.format(pt[0]), fmt.format(pt[1])) for pt in poly]
        # Avoid degenerate adjacent identical rounded vertices.
        dedup: list[tuple[str, str]] = [coords[0]]
        for c in coords[1:]:
            if c != dedup[-1]:
                dedup.append(c)
        if len(dedup) > 1 and dedup[-1] == dedup[0]:
            dedup.pop()
        if len(dedup) < 3:
            continue
        parts = [f"M{dedup[0][0]} {dedup[0][1]}"]
        for x_s, y_s in dedup[1:]:
            parts.append(f"L{x_s} {y_s}")
        parts.append("Z")
        segments.append("".join(parts))
    return "".join(segments)


def rasterize_even_odd(contours: list[np.ndarray], size: int) -> np.ndarray:
    """Rasterize closed polygons onto a (size, size) boolean mask using even-odd XOR."""
    accum = np.zeros((size, size), dtype=bool)
    for poly in contours:
        if len(poly) < 3:
            continue
        layer = Image.new("L", (size, size), 0)
        draw = ImageDraw.Draw(layer)
        xy = [(float(pt[0]), float(pt[1])) for pt in poly]
        draw.polygon(xy, fill=1)
        accum ^= np.array(layer, dtype=bool)
    return accum


def write_svg_logo(path: Path, size: int, path_d: str, fill_hex: str) -> None:
    svg = (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" '
        f'viewBox="0 0 {size} {size}">\n'
        f'  <path d="{path_d}" fill="{fill_hex}" fill-rule="evenodd"/>\n'
        f"</svg>\n"
    )
    path.write_text(svg, encoding="utf-8")


def write_svg_outlined(path: Path, path_d: str, fill_hex: str) -> None:
    svg = (
        '<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" '
        'viewBox="0 0 256 256">\n'
        f'  <path d="{path_d}" fill="none" stroke="{PURPLE_ACCENT_HEX}" '
        'stroke-width="10" stroke-opacity="0.24" stroke-linejoin="round"/>\n'
        f'  <path d="{path_d}" fill="none" stroke="{PURPLE_ACCENT_HEX}" '
        'stroke-width="4" stroke-opacity="0.90" stroke-linejoin="round"/>\n'
        f'  <path d="{path_d}" fill="{fill_hex}" fill-rule="evenodd"/>\n'
        "</svg>\n"
    )
    path.write_text(svg, encoding="utf-8")


def write_svg_run_icon(path: Path, contours_256: list[np.ndarray], fill_hex: str) -> None:
    """Write 64x64 run icon with PMDT emblem + #10B981 emerald play badge."""
    # Scale the 256x256 emblem slightly to top-left [0, 56] so the badge stays clear.
    emblem_contours = [c * (56.0 / 256.0) + np.array([1.0, 1.0]) for c in contours_256]
    emblem_d = contours_to_svg_path_d(emblem_contours, decimals=2)
    svg = (
        '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64">\n'
        f'  <path d="{emblem_d}" fill="{fill_hex}" fill-rule="evenodd"/>\n'
        f'  <circle cx="48" cy="48" r="13.5" fill="{BG_BASE_HEX}"/>\n'
        f'  <circle cx="48" cy="48" r="11.5" fill="{EMERALD_ACCENT_HEX}"/>\n'
        f'  <path d="M44.5 41.8L54.8 48L44.5 54.2Z" fill="{BG_BASE_HEX}"/>\n'
        "</svg>\n"
    )
    path.write_text(svg, encoding="utf-8")


def make_emblem_rgba(
    fg_rgb: tuple[int, int, int],
    alpha_full: np.ndarray,
    bbox: tuple[int, int, int, int],
    canvas_w: int,
    canvas_h: int,
    target_emblem_span: float,
) -> Image.Image:
    """Create a zero-halo RGBA PNG image with centered, antialiased PMDT emblem.

    Uses pre-unmultiplied uniform foreground RGB with Lanczos-resampled alpha
    to guarantee zero dark fringes over any background color.
    """
    # Expand bbox slightly by 4px to preserve soft antialiased edge pixels.
    h_src, w_src = alpha_full.shape
    x0, y0, x1, y1 = bbox
    pad_crop = 4
    cx0 = max(0, x0 - pad_crop)
    cy0 = max(0, y0 - pad_crop)
    cx1 = min(w_src - 1, x1 + pad_crop)
    cy1 = min(h_src - 1, y1 + pad_crop)

    crop_alpha = alpha_full[cy0 : cy1 + 1, cx0 : cx1 + 1]
    crop_w = cx1 - cx0 + 1
    crop_h = cy1 - cy0 + 1
    max_dim = max(crop_w, crop_h)

    scale = target_emblem_span / float(max_dim)
    dst_w = max(1, int(round(crop_w * scale)))
    dst_h = max(1, int(round(crop_h * scale)))

    alpha_pil = Image.fromarray(np.clip(crop_alpha * 255.0, 0.0, 255.0).astype(np.uint8), mode="L")
    alpha_resized = alpha_pil.resize((dst_w, dst_h), Image.Resampling.LANCZOS)

    canvas_alpha = Image.new("L", (canvas_w, canvas_h), 0)
    paste_x = (canvas_w - dst_w) // 2
    paste_y = (canvas_h - dst_h) // 2
    canvas_alpha.paste(alpha_resized, (paste_x, paste_y))

    rgb_arr = np.zeros((canvas_h, canvas_w, 3), dtype=np.uint8)
    rgb_arr[..., 0] = fg_rgb[0]
    rgb_arr[..., 1] = fg_rgb[1]
    rgb_arr[..., 2] = fg_rgb[2]

    rgba_arr = np.dstack([rgb_arr, np.array(canvas_alpha, dtype=np.uint8)])
    return Image.fromarray(rgba_arr, mode="RGBA")


def render_badge_icon_size(
    size: int,
    fg_rgb: tuple[int, int, int],
    alpha_full: np.ndarray,
    bbox: tuple[int, int, int, int],
    is_console: bool,
) -> Image.Image:
    """Render a crisp dark squircle badge icon with #8B5CF6 border for a specific ICO size."""
    ss = 4 if size <= 64 else 2
    hi = size * ss

    base = Image.new("RGBA", (hi, hi), (0, 0, 0, 0))
    draw = ImageDraw.Draw(base)

    pad = max(1, int(round(hi * 0.03)))
    rect = [pad, pad, hi - 1 - pad, hi - 1 - pad]
    radius = max(2 * ss, int(round(hi * 0.21)))

    # Subtle 1px border at small sizes, scaling sleekly at 128/256px.
    border_w = ss if size <= 64 else max(ss, int(round(size * 0.012)) * ss)

    draw.rounded_rectangle(
        rect,
        radius=radius,
        fill=(*BG_BASE_RGB, 255),
        outline=(*PURPLE_ACCENT_RGB, 255),
        width=border_w,
    )

    emblem_span = hi * 0.72
    emblem = make_emblem_rgba(fg_rgb, alpha_full, bbox, hi, hi, emblem_span)
    base.alpha_composite(emblem)

    if is_console:
        # Compact bottom-right emerald terminal `>_` badge legible from 16px to 256px.
        badge_w = int(round(hi * 0.39))
        badge_h = int(round(hi * 0.30))
        bx1 = hi - pad - border_w
        by1 = hi - pad - border_w
        bx0 = bx1 - badge_w
        by0 = by1 - badge_h
        b_rad = max(2, int(round(badge_h * 0.26)))
        b_border = max(ss, int(round(border_w * 0.9)))

        draw.rounded_rectangle(
            [bx0, by0, bx1, by1],
            radius=b_rad,
            fill=(*BG_BASE_RGB, 248),
            outline=(*EMERALD_ACCENT_RGB, 255),
            width=b_border,
        )

        # Draw crisp mitered `>` chevron polygon and `_` underscore bar in #10B981.
        t = max(float(ss), badge_h * 0.16)
        cx0 = bx0 + badge_w * 0.19
        cx1 = bx0 + badge_w * 0.44
        cy_top = by0 + badge_h * 0.25
        cy_mid = by0 + badge_h * 0.50
        cy_bot = by0 + badge_h * 0.75
        chevron = [
            (cx0, cy_top),
            (cx0 + t * 0.75, cy_top),
            (cx1 + t * 0.5, cy_mid),
            (cx0 + t * 0.75, cy_bot),
            (cx0, cy_bot),
            (cx1 - t * 0.35, cy_mid),
        ]
        draw.polygon(chevron, fill=(*EMERALD_ACCENT_RGB, 255))

        ux0 = bx0 + badge_w * 0.54
        ux1 = bx0 + badge_w * 0.81
        uy1 = by0 + badge_h * 0.75
        uy0 = uy1 - t * 0.95
        draw.rectangle([ux0, uy0, ux1, uy1], fill=(*EMERALD_ACCENT_RGB, 255))

    return base.resize((size, size), Image.Resampling.LANCZOS)


def save_multi_ico(
    path: Path,
    fg_rgb: tuple[int, int, int],
    alpha_full: np.ndarray,
    bbox: tuple[int, int, int, int],
    is_console: bool,
) -> None:
    images = [render_badge_icon_size(s, fg_rgb, alpha_full, bbox, is_console) for s in ICO_SIZES]
    images[-1].save(path, format="ICO", append_images=images[:-1])


def verify_svg_constraints(path: Path) -> int:
    text = path.read_text(encoding="utf-8")
    lower = text.lower()
    assert "<image" not in lower, f"{path.name} must not contain <image> tags"
    assert "base64" not in lower, f"{path.name} must not contain base64 payloads"
    size_bytes = path.stat().st_size
    assert size_bytes < 25 * 1024, f"{path.name} exceeds 25 KB ({size_bytes} bytes)"
    return size_bytes


def main() -> None:
    t0 = time.perf_counter()
    if not SOURCE_LOGO_PATH.is_file():
        raise FileNotFoundError(f"Source logo not found: {SOURCE_LOGO_PATH}")

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    source_img = Image.open(SOURCE_LOGO_PATH)

    fg_rgb, fg_hex, alpha_full, lum_full, bbox = extract_color_and_alpha(source_img)
    print(f"Detected PMDT official cream color: {fg_hex} RGB{fg_rgb}")
    print(f"Tight emblem bbox (lum > 120): {bbox} (source size {source_img.size})")

    # 1. Build 1000x1000 padded continuous luminance grid (with 1/16 margin = 62.5px)
    #    matching 16px in 256x256 and 1px in 16x16.
    grid_size = 1000
    margin_ratio = 1.0 / 16.0
    lum_grid, _, _, _ = build_square_padded_field(
        lum_full, bbox, grid_size, margin_ratio, Image.Resampling.BILINEAR
    )

    t_ms0 = time.perf_counter()
    raw_contours = marching_squares(lum_grid, iso=120.0)
    filtered_contours = [c for c in raw_contours if polygon_area(c) >= 15.0]
    simplified_contours = [rdp_closed(c, epsilon=1.1) for c in filtered_contours]
    simplified_contours = [c for c in simplified_contours if len(c) >= 3]
    t_ms1 = time.perf_counter()

    raw_verts = sum(len(c) for c in filtered_contours)
    simp_verts = sum(len(c) for c in simplified_contours)
    print(
        f"Vectorized {len(simplified_contours)} closed contours "
        f"({raw_verts} -> {simp_verts} vertices) in {(t_ms1 - t_ms0) * 1000:.1f} ms"
    )

    # 2. IoU self-test at 512x512 against exact source binary mask (lum > 120)
    binary_src = (lum_full > 120.0).astype(np.float32)
    ref_512_float, _, _, _ = build_square_padded_field(
        binary_src, bbox, 512, margin_ratio, Image.Resampling.NEAREST
    )
    ref_mask_512 = ref_512_float >= 0.5

    contours_512 = normalize_contours(simplified_contours, float(grid_size), 512.0)
    vec_mask_512 = rasterize_even_odd(contours_512, 512)

    intersection = int(np.sum(ref_mask_512 & vec_mask_512))
    union = int(np.sum(ref_mask_512 | vec_mask_512))
    iou = intersection / union if union > 0 else 0.0
    print(f"512x512 Vectorization IoU: {iou:.5f} (intersection={intersection}, union={union})")
    assert iou >= 0.97, f"Vectorization IoU {iou:.5f} is below required 0.97 threshold!"

    # 3. Generate SVG assets
    contours_256 = normalize_contours(simplified_contours, float(grid_size), 256.0)
    contours_16 = normalize_contours(simplified_contours, float(grid_size), 16.0)

    path_d_256 = contours_to_svg_path_d(contours_256, decimals=2)
    path_d_16 = contours_to_svg_path_d(contours_16, decimals=2)

    svg_outputs: list[Path] = []

    p_logo = OUTPUT_DIR / "pmdt_logo.svg"
    write_svg_logo(p_logo, 256, path_d_256, fg_hex)
    svg_outputs.append(p_logo)

    p_icon16 = OUTPUT_DIR / "pmdt_icon_16.svg"
    write_svg_logo(p_icon16, 16, path_d_16, fg_hex)
    svg_outputs.append(p_icon16)

    p_mono16 = OUTPUT_DIR / "pmdt_icon_mono_16.svg"
    write_svg_logo(p_mono16, 16, path_d_16, MONO_ICON_HEX)
    svg_outputs.append(p_mono16)

    p_outlined = OUTPUT_DIR / "pmdt_logo_outlined.svg"
    write_svg_outlined(p_outlined, path_d_256, fg_hex)
    svg_outputs.append(p_outlined)

    p_run = OUTPUT_DIR / "pmdt_run_icon.svg"
    write_svg_run_icon(p_run, contours_256, fg_hex)
    svg_outputs.append(p_run)

    for svg_path in svg_outputs:
        verify_svg_constraints(svg_path)

    # 4. Generate PNG assets (zero-halo RGBA)
    p_app_icon = OUTPUT_DIR / "app_icon.png"
    app_icon = render_badge_icon_size(256, fg_rgb, alpha_full, bbox, is_console=False)
    app_icon.save(p_app_icon, format="PNG")

    p_splash = OUTPUT_DIR / "splash.png"
    splash = Image.new("RGBA", (640, 380), (0, 0, 0, 0))
    emblem = make_emblem_rgba(
        fg_rgb, alpha_full, bbox, 640, 250, target_emblem_span=210.0
    )
    splash.alpha_composite(emblem, (0, 18))

    sdraw = ImageDraw.Draw(splash)
    font_title = None
    font_sub = None
    for fpath in (
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    ):
        if Path(fpath).exists():
            font_title = ImageFont.truetype(fpath, 30)
            break
    for fpath in (
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    ):
        if Path(fpath).exists():
            font_sub = ImageFont.truetype(fpath, 15)
            break
    if font_title is None:
        font_title = ImageFont.load_default()
    if font_sub is None:
        font_sub = ImageFont.load_default()

    title_text = "PMDoT Engine"
    sub_text = "PMDT Studios"
    tb = sdraw.textbbox((0, 0), title_text, font=font_title)
    tw = tb[2] - tb[0]
    sdraw.text(((640 - tw) / 2.0, 282), title_text, fill=(248, 250, 252, 255), font=font_title)

    sb = sdraw.textbbox((0, 0), sub_text, font=font_sub)
    sw = sb[2] - sb[0]
    sdraw.text(((640 - sw) / 2.0, 324), sub_text, fill=(167, 139, 250, 255), font=font_sub)
    splash.save(p_splash, format="PNG")

    # 5. Generate Windows multi-resolution ICO assets
    p_ico = OUTPUT_DIR / "pmdot.ico"
    save_multi_ico(p_ico, fg_rgb, alpha_full, bbox, is_console=False)

    p_ico_console = OUTPUT_DIR / "pmdot_console.ico"
    save_multi_ico(p_ico_console, fg_rgb, alpha_full, bbox, is_console=True)

    # Verify ICO sizes
    for ico_path in (p_ico, p_ico_console):
        with Image.open(ico_path) as ico_check:
            found_sizes = sorted(ico_check.info.get("sizes", set()))
            expected_sizes = [(s, s) for s in ICO_SIZES]
            assert found_sizes == expected_sizes, f"{ico_path.name} sizes mismatch: {found_sizes}"

    all_outputs = svg_outputs + [p_app_icon, p_splash, p_ico, p_ico_console]
    print("\nGenerated branding assets:")
    for out_path in all_outputs:
        print(f"  - {out_path.name:24s} {out_path.stat().st_size:8d} bytes")

    elapsed = time.perf_counter() - t0
    print(f"\nCompleted {len(all_outputs)} branding assets in {elapsed:.2f}s.")


if __name__ == "__main__":
    main()
