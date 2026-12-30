"""realistic lineart 图像 -> 外轮廓点集。

输入固定为 realistic lineart 预处理后的图像（亮线黑底或暗线浅底均可）。

流程：
  1. 转灰度并估计亮区亮度场（二次曲面拟合 + 全局纸底亮度混合）
  2. norm = 255 * lum / bg_lum，亮线/纸底接近 255，暗背景接近 0
  3. 高斯模糊 + 阈值二值化 + 可选形态学开闭
  4. 对每个连通分量提取外轮廓（每个分量一条有序闭合点列）
  5. 输出 contours.json + mask.png + overlay.png + contour_only.png

用法：
  python image_to_contours.py ComfyUI_08672_.png -o tuned_out
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path

import cv2
import numpy as np
from PIL import Image

DEFAULT_THRESHOLD = 144
DEFAULT_ILLUMINATION = 0.011
DEFAULT_BLUR = 0.9
DEFAULT_CLOSE = 0
DEFAULT_OPEN = 0
DEFAULT_MIN_AREA = 40.0
DEFAULT_SIMPLIFY = 0.0

PALETTE_BGR = [
    (60, 60, 230),
    (230, 120, 40),
    (90, 170, 40),
    (0, 140, 220),
    (200, 70, 150),
    (170, 160, 0),
    (150, 60, 200),
    (40, 120, 120),
]


def load_rgb(path: Path) -> np.ndarray:
    im = Image.open(path)
    if im.mode in ("RGBA", "LA") or (im.mode == "P" and "transparency" in im.info):
        rgba = im.convert("RGBA")
        bg = Image.new("RGBA", rgba.size, (255, 255, 255, 255))
        im = Image.alpha_composite(bg, rgba).convert("RGB")
    else:
        im = im.convert("RGB")
    return np.asarray(im, dtype=np.uint8)


def rgb_to_gray(rgb: np.ndarray) -> np.ndarray:
    r = rgb[..., 0].astype(np.float32)
    g = rgb[..., 1].astype(np.float32)
    b = rgb[..., 2].astype(np.float32)
    return 0.299 * r + 0.587 * g + 0.114 * b


def estimate_paper_model(rgb: np.ndarray):
    """从亮且低饱和的像素拟合“亮线/纸底”亮度曲面。

    返回 (bg_field, paper_global)：
      bg_field     : (H, W, 3) float32，带渐变估计的亮区颜色
      paper_global : (3,) float32，全局亮区颜色
    """
    h, w = rgb.shape[:2]
    rgb_f = rgb.astype(np.float32)

    target = 256
    scale = max(h, w) / float(target)
    if scale > 1.0:
        sw = max(8, int(round(w / scale)))
        sh = max(8, int(round(h / scale)))
        small = cv2.resize(rgb, (sw, sh), interpolation=cv2.INTER_AREA).astype(np.float32)
    else:
        sw, sh = w, h
        small = rgb_f

    lum = 0.299 * small[..., 0] + 0.587 * small[..., 1] + 0.114 * small[..., 2]
    mx = small.max(axis=2)
    mn = small.min(axis=2)
    sat = (mx - mn) / np.maximum(mx, 1.0)
    p98 = float(np.percentile(lum, 98))
    lum_thr = max(100.0, 0.75 * p98)
    mask = (lum >= lum_thr) & (sat <= 0.30)

    if int(mask.sum()) < max(32, int(0.01 * mask.size)):
        paper = np.percentile(rgb_f.reshape(-1, 3), 95, axis=0).astype(np.float32)
        bg = np.broadcast_to(paper, rgb_f.shape).astype(np.float32).copy()
        return bg, paper

    ys, xs = np.nonzero(mask)
    if len(ys) > 20000:
        idx = np.linspace(0, len(ys) - 1, 20000).astype(np.int64)
        ys, xs = ys[idx], xs[idx]

    samples = small[ys, xs, :]
    paper_global = np.median(samples, axis=0).astype(np.float32)

    xn = (xs.astype(np.float32) / max(1, sw - 1)) * 2.0 - 1.0
    yn = (ys.astype(np.float32) / max(1, sh - 1)) * 2.0 - 1.0
    A = np.stack([np.ones_like(xn), xn, yn, xn * xn, xn * yn, yn * yn], axis=1)
    try:
        coeffs, *_ = np.linalg.lstsq(A, samples, rcond=None)
    except np.linalg.LinAlgError:
        paper = np.percentile(rgb_f.reshape(-1, 3), 95, axis=0).astype(np.float32)
        bg = np.broadcast_to(paper, rgb_f.shape).astype(np.float32).copy()
        return bg, paper

    gx = (np.arange(w, dtype=np.float32) / max(1, w - 1)) * 2.0 - 1.0
    gy = (np.arange(h, dtype=np.float32) / max(1, h - 1)) * 2.0 - 1.0
    px1 = gx[None, :]
    py1 = gy[:, None]
    px2 = px1 * px1
    py2 = py1 * py1
    bg = np.empty((h, w, 3), dtype=np.float32)
    for c in range(3):
        c0, c1, c2, c3, c4, c5 = [float(v) for v in coeffs[:, c]]
        bg[..., c] = (c0 + c1 * px1 + c2 * py1 + c3 * px2
                      + c4 * (px1 * py1) + c5 * py2)
    return bg, paper_global


def compute_norm(rgb: np.ndarray,
                 illumination: float = DEFAULT_ILLUMINATION) -> np.ndarray:
    """返回 0-255 单通道图：亮线/纸底越接近 255，暗背景越接近 0。"""
    rgb_f = rgb.astype(np.float32)
    bg_field, paper_global = estimate_paper_model(rgb)
    alpha = float(np.clip(illumination / 0.05, 0.0, 1.0))
    if alpha <= 0.0:
        bg = np.broadcast_to(paper_global, rgb_f.shape)
    elif alpha >= 1.0:
        bg = bg_field
    else:
        bg = paper_global + alpha * (bg_field - paper_global)
    bg = np.maximum(bg, 32.0).astype(np.float32)

    weights = np.array([0.299, 0.587, 0.114], dtype=np.float32)
    lum = (rgb_f * weights).sum(axis=2)
    lum_bg = (bg * weights).sum(axis=2)
    ratio = np.clip(lum / np.maximum(lum_bg, 1.0), 0.0, 1.0)
    return np.clip(255.0 * ratio, 0, 255).astype(np.uint8)


def describe_polarity(rgb: np.ndarray) -> bool:
    """自动判断是否是白线黑底（返回 True 表示前景应为亮像素）。"""
    gray = np.clip(rgb_to_gray(rgb), 0, 255).astype(np.uint8)
    return float(np.median(gray)) < 128.0


def preprocess_mask(norm: np.ndarray, threshold: int, invert: bool = False,
                    blur: float = 0.0, close_radius: int = 0,
                    open_radius: int = 0) -> np.ndarray:
    """返回 uint8 二值图，前景为 255。

    invert=False：norm <= threshold 为前景（暗线浅底）
    invert=True ：norm >  threshold 为前景（亮线黑底）
    """
    img = norm
    if blur > 0.0:
        img = cv2.GaussianBlur(norm, (0, 0), float(blur))
    mask = (img > threshold) if invert else (img <= threshold)
    mask = mask.astype(np.uint8) * 255
    if close_radius > 0:
        k = 2 * int(close_radius) + 1
        kernel = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (k, k))
        mask = cv2.morphologyEx(mask, cv2.MORPH_CLOSE, kernel)
    if open_radius > 0:
        k = 2 * int(open_radius) + 1
        kernel = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (k, k))
        mask = cv2.morphologyEx(mask, cv2.MORPH_OPEN, kernel)
    return mask


def extract_contours(mask: np.ndarray, min_area: float = 1.0,
                     simplify: float = 0.0) -> list[dict]:
    """按连通分量提取外轮廓，返回按面积降序排列的轮廓列表。"""
    binary = (mask > 0).astype(np.uint8)
    num, labels, stats, _ = cv2.connectedComponentsWithStats(binary, connectivity=8)

    contours = []
    for label in range(1, num):
        x = int(stats[label, cv2.CC_STAT_LEFT])
        y = int(stats[label, cv2.CC_STAT_TOP])
        w = int(stats[label, cv2.CC_STAT_WIDTH])
        h = int(stats[label, cv2.CC_STAT_HEIGHT])
        area = int(stats[label, cv2.CC_STAT_AREA])
        if area < min_area:
            continue
        sub = (labels[y:y + h, x:x + w] == label).astype(np.uint8)
        cs, _ = cv2.findContours(sub, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_NONE)
        if not cs:
            continue
        c = max(cs, key=cv2.contourArea)
        if simplify > 0.0:
            c = cv2.approxPolyDP(c, float(simplify), True)
        pts = c.reshape(-1, 2).astype(np.int32)
        pts[:, 0] += x
        pts[:, 1] += y
        points = [[int(px), int(py)] for px, py in pts]
        if len(points) > 1 and points[0] == points[-1]:
            points = points[:-1]
        if len(points) < 2:
            continue
        contours.append({
            "closed": len(points) >= 3,
            "area": round(float(cv2.contourArea(c)), 2),
            "perimeter": round(float(cv2.arcLength(c, True)), 2),
            "pixel_area": area,
            "points": points,
        })

    contours.sort(key=lambda c: c["area"], reverse=True)
    for i, c in enumerate(contours):
        c["id"] = i
    return contours


def render_overlay(rgb: np.ndarray, contours: list[dict]) -> np.ndarray:
    vis = (rgb.astype(np.float32) * 0.30 + 255.0 * 0.70).astype(np.uint8)
    for c in contours:
        color = PALETTE_BGR[c["id"] % len(PALETTE_BGR)]
        pts = np.asarray(c["points"], dtype=np.int32).reshape(-1, 1, 2)
        cv2.polylines(vis, [pts], c["closed"], color, 1, cv2.LINE_AA)
    return vis


def render_contour_only(shape_hw, contours: list[dict]) -> np.ndarray:
    h, w = shape_hw
    img = np.full((h, w, 3), 255, dtype=np.uint8)
    for c in contours:
        pts = np.asarray(c["points"], dtype=np.int32).reshape(-1, 1, 2)
        cv2.polylines(img, [pts], c["closed"], (0, 0, 0), 1, cv2.LINE_AA)
    return img


def save_outputs(rgb: np.ndarray, mask: np.ndarray, contours: list[dict],
                 params: dict, source: str, out_dir: Path,
                 threshold_used: int | None = None) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)

    mask_img = np.full(mask.shape, 255, dtype=np.uint8)
    mask_img[mask > 0] = 0
    cv2.imwrite(str(out_dir / "mask.png"), mask_img)

    cv2.imwrite(str(out_dir / "overlay.png"),
                cv2.cvtColor(render_overlay(rgb, contours), cv2.COLOR_RGB2BGR))
    cv2.imwrite(str(out_dir / "contour_only.png"),
                cv2.cvtColor(render_contour_only(mask.shape, contours), cv2.COLOR_RGB2BGR))

    result = {
        "source": source,
        "width": int(rgb.shape[1]),
        "height": int(rgb.shape[0]),
        "params": params,
        "contour_count": len(contours),
        "contours": contours,
    }
    if threshold_used is not None:
        result["threshold_used"] = int(threshold_used)
    (out_dir / "contours.json").write_text(
        json.dumps(result, ensure_ascii=False), encoding="utf-8")
    (out_dir / "params.json").write_text(
        json.dumps(params, ensure_ascii=False, indent=2), encoding="utf-8")


def main() -> None:
    ap = argparse.ArgumentParser(description="realistic lineart -> 外轮廓点集")
    ap.add_argument("input", type=Path)
    ap.add_argument("-o", "--output", type=Path, default=Path("out"))
    ap.add_argument("--threshold", type=int, default=DEFAULT_THRESHOLD,
                    help="归一化亮度阈值 (0-255)")
    polarity = ap.add_mutually_exclusive_group()
    polarity.add_argument("--invert", dest="invert", action="store_true",
                          help="强制亮线黑底（前景为亮像素）")
    polarity.add_argument("--no-invert", dest="invert", action="store_false",
                          help="强制暗线浅底（前景为暗像素）")
    ap.set_defaults(invert=None)
    ap.add_argument("--illumination", type=float, default=DEFAULT_ILLUMINATION,
                    help="亮度场平坦化强度（0 只用全局值，0.05 完全使用曲面）")
    ap.add_argument("--blur", type=float, default=DEFAULT_BLUR,
                    help="二值化前的高斯模糊 sigma（<=0 关闭）")
    ap.add_argument("--close", type=int, default=DEFAULT_CLOSE,
                    help="形态学闭运算半径（像素），0 关闭")
    ap.add_argument("--open", type=int, default=DEFAULT_OPEN,
                    help="形态学开运算半径（像素），0 关闭")
    ap.add_argument("--min-area", type=float, default=DEFAULT_MIN_AREA,
                    help="丢弃像素面积小于该值的连通分量")
    ap.add_argument("--simplify", type=float, default=DEFAULT_SIMPLIFY,
                    help="approxPolyDP 简化容差（像素），0 不简化")
    args = ap.parse_args()

    rgb = load_rgb(args.input)
    norm = compute_norm(rgb, args.illumination)
    invert_used = describe_polarity(rgb) if args.invert is None else bool(args.invert)

    mask = preprocess_mask(norm, args.threshold, invert_used, args.blur,
                           args.close, args.open)
    contours = extract_contours(mask, args.min_area, args.simplify)

    params = {
        "threshold": int(args.threshold),
        "illumination": float(args.illumination),
        "blur": float(args.blur),
        "close_radius": int(args.close),
        "open_radius": int(args.open),
        "min_area": float(args.min_area),
        "simplify": float(args.simplify),
        "invert": invert_used,
    }
    save_outputs(rgb, mask, contours, params, str(args.input), args.output,
                 threshold_used=args.threshold)

    print(f"image: {args.input} ({rgb.shape[1]}x{rgb.shape[0]})")
    print(f"threshold: {args.threshold}, invert: {invert_used} "
          f"(illum={args.illumination}, blur={args.blur}, "
          f"close={args.close}, open={args.open})")
    print(f"contours: {len(contours)}")
    for c in contours[:10]:
        print(f"  #{c['id']}: area={c['area']} perimeter={c['perimeter']} "
              f"points={len(c['points'])} closed={c['closed']}")
    if len(contours) > 10:
        print(f"  ... and {len(contours) - 10} more")
    print(f"output: {args.output}")


if __name__ == "__main__":
    main()
