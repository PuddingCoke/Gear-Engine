"""实时调参 GUI：realistic lineart -> 外轮廓。

用法：
  python tune_contours.py ComfyUI_08672_.png
  python tune_contours.py ComfyUI_08672_.png -o tuned_out

按键：
  1 叠加视图   2 二值图   3 纯轮廓图
  s 保存当前参数与输出    q / ESC 退出
"""

from __future__ import annotations

import argparse
from pathlib import Path

import cv2
import numpy as np

from image_to_contours import (
    DEFAULT_BLUR,
    DEFAULT_CLOSE,
    DEFAULT_ILLUMINATION,
    DEFAULT_MIN_AREA,
    DEFAULT_OPEN,
    DEFAULT_SIMPLIFY,
    DEFAULT_THRESHOLD,
    PALETTE_BGR,
    compute_norm,
    describe_polarity,
    extract_contours,
    load_rgb,
    preprocess_mask,
    save_outputs,
)

WIN = "Tune Contours"
MAX_DISPLAY_DIM = 720
BANNER_H = 52

TB_THRESHOLD = "threshold"
TB_ILLUM = "illum_x1000"
TB_BLUR = "blur_x10"
TB_CLOSE = "close_radius"
TB_OPEN = "open_radius"
TB_MIN_AREA = "min_area"
TB_SIMPLIFY = "simplify_x10"
TB_INVERT = "invert"


def _noop(_value: int) -> None:
    pass


def render_view(view_mode: int, rgb_disp_bgr: np.ndarray, mask: np.ndarray,
                contours: list[dict], sx: float, sy: float,
                params: dict) -> np.ndarray:
    disp_h, disp_w = rgb_disp_bgr.shape[:2]

    if view_mode == 0:
        img = (rgb_disp_bgr.astype(np.float32) * 0.30 + 255.0 * 0.70).astype(np.uint8)
        for c in contours:
            pts = np.asarray(c["points"], dtype=np.float32)
            pts[:, 0] *= sx
            pts[:, 1] *= sy
            pts_i = pts.astype(np.int32).reshape(-1, 1, 2)
            color = PALETTE_BGR[c["id"] % len(PALETTE_BGR)]
            cv2.polylines(img, [pts_i], c["closed"], color, 1, cv2.LINE_AA)
    elif view_mode == 1:
        m = cv2.resize(mask, (disp_w, disp_h), interpolation=cv2.INTER_NEAREST)
        img = cv2.cvtColor(255 - m, cv2.COLOR_GRAY2BGR)
    else:
        img = np.full((disp_h, disp_w, 3), 255, dtype=np.uint8)
        for c in contours:
            pts = np.asarray(c["points"], dtype=np.float32)
            pts[:, 0] *= sx
            pts[:, 1] *= sy
            pts_i = pts.astype(np.int32).reshape(-1, 1, 2)
            cv2.polylines(img, [pts_i], c["closed"], (0, 0, 0), 1, cv2.LINE_AA)

    banner = np.full((BANNER_H, disp_w, 3), 32, dtype=np.uint8)
    mode_name = ("overlay", "mask", "contour")[view_mode]
    line1 = (f"thr={params['threshold']} illum={params['illumination']:.3f} "
             f"blur={params['blur']:.1f} cls={params['close_radius']} "
             f"opn={params['open_radius']} area={params['min_area']:.0f} "
             f"simp={params['simplify']:.1f} inv={int(params['invert'])}")
    line2 = (f"view={mode_name} contours={len(contours)}   "
             f"1/2/3:view  s:save  q:quit")
    cv2.putText(banner, line1, (6, 19), cv2.FONT_HERSHEY_SIMPLEX, 0.42,
                (255, 255, 255), 1, cv2.LINE_AA)
    cv2.putText(banner, line2, (6, 41), cv2.FONT_HERSHEY_SIMPLEX, 0.42,
                (160, 230, 160), 1, cv2.LINE_AA)
    return np.vstack([banner, img])


def main() -> None:
    ap = argparse.ArgumentParser(description="实时调参：realistic lineart -> 外轮廓")
    ap.add_argument("input", type=Path)
    ap.add_argument("-o", "--output", type=Path, default=None,
                    help="按 s 保存输出的目录（默认 <图片目录>/tuned_out）")
    ap.add_argument("--max-dim", type=int, default=MAX_DISPLAY_DIM,
                    help="预览图最大边长")
    args = ap.parse_args()

    input_path = args.input.resolve()
    out_dir = args.output if args.output is not None else input_path.parent / "tuned_out"

    rgb = load_rgb(input_path)
    h, w = rgb.shape[:2]
    init_invert = 1 if describe_polarity(rgb) else 0

    scale = min(1.0, args.max_dim / float(max(h, w)))
    disp_w = max(1, int(round(w * scale)))
    disp_h = max(1, int(round(h * scale)))
    sx = disp_w / float(w)
    sy = disp_h / float(h)
    rgb_disp = cv2.resize(rgb, (disp_w, disp_h), interpolation=cv2.INTER_AREA)
    rgb_disp_bgr = cv2.cvtColor(rgb_disp, cv2.COLOR_RGB2BGR)

    cv2.namedWindow(WIN, cv2.WINDOW_NORMAL)
    cv2.createTrackbar(TB_THRESHOLD, WIN, int(DEFAULT_THRESHOLD), 255, _noop)
    cv2.createTrackbar(TB_ILLUM, WIN, int(round(DEFAULT_ILLUMINATION * 1000)), 120, _noop)
    cv2.createTrackbar(TB_BLUR, WIN, int(round(DEFAULT_BLUR * 10)), 40, _noop)
    cv2.createTrackbar(TB_CLOSE, WIN, int(DEFAULT_CLOSE), 20, _noop)
    cv2.createTrackbar(TB_OPEN, WIN, int(DEFAULT_OPEN), 15, _noop)
    cv2.createTrackbar(TB_MIN_AREA, WIN, int(DEFAULT_MIN_AREA), 3000, _noop)
    cv2.createTrackbar(TB_SIMPLIFY, WIN, int(round(DEFAULT_SIMPLIFY * 10)), 100, _noop)
    cv2.createTrackbar(TB_INVERT, WIN, init_invert, 1, _noop)

    def read_params() -> dict:
        return {
            "threshold": cv2.getTrackbarPos(TB_THRESHOLD, WIN),
            "illumination": cv2.getTrackbarPos(TB_ILLUM, WIN) / 1000.0,
            "blur": cv2.getTrackbarPos(TB_BLUR, WIN) / 10.0,
            "close_radius": cv2.getTrackbarPos(TB_CLOSE, WIN),
            "open_radius": cv2.getTrackbarPos(TB_OPEN, WIN),
            "min_area": float(cv2.getTrackbarPos(TB_MIN_AREA, WIN)),
            "simplify": cv2.getTrackbarPos(TB_SIMPLIFY, WIN) / 10.0,
            "invert": bool(cv2.getTrackbarPos(TB_INVERT, WIN)),
        }

    norm_cache = {"illum": None, "norm": None}

    def get_norm(illum: float) -> np.ndarray:
        if norm_cache["illum"] != illum or norm_cache["norm"] is None:
            norm_cache["norm"] = compute_norm(rgb, illum)
            norm_cache["illum"] = illum
        return norm_cache["norm"]

    view_mode = 0
    last_key = None
    last_view_mode = -1
    mask = None
    contours: list[dict] = []
    params = read_params()

    print(f"image: {input_path} ({w}x{h})")
    print(f"auto invert: {bool(init_invert)}")
    print(f"save directory (press s): {out_dir}")
    print("keys: 1 overlay | 2 mask | 3 contour | s save | q quit")

    try:
        while True:
            new_params = read_params()
            key = tuple(new_params.values())
            dirty = False
            if key != last_key:
                last_key = key
                params = new_params
                norm = get_norm(params["illumination"])
                mask = preprocess_mask(
                    norm,
                    params["threshold"],
                    invert=params["invert"],
                    blur=params["blur"],
                    close_radius=params["close_radius"],
                    open_radius=params["open_radius"],
                )
                contours = extract_contours(mask, params["min_area"], params["simplify"])
                cv2.setWindowTitle(WIN, f"Tune Contours | contours={len(contours)}")
                dirty = True

            if dirty or view_mode != last_view_mode:
                last_view_mode = view_mode
                view = render_view(view_mode, rgb_disp_bgr, mask, contours, sx, sy, params)
                cv2.imshow(WIN, view)
                cv2.resizeWindow(WIN, view.shape[1], view.shape[0])

            k = cv2.waitKey(20) & 0xFF
            if k in (27, ord("q")):
                break
            if k in (ord("1"), ord("2"), ord("3")):
                view_mode = k - ord("1")
            elif k == ord("s"):
                save_outputs(rgb, mask, contours, params, str(input_path), out_dir,
                             threshold_used=params["threshold"])
                print(f"saved -> {out_dir}")
    finally:
        cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
