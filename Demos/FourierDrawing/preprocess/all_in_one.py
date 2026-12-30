"""AllInOne：交互式调参 + 一键生成 DFT 数据。

用法：
  python all_in_one.py ComfyUI_08672_.png
  python all_in_one.py ComfyUI_08672_.png -o tuned_out

按键：
  1 叠加视图   2 二值图   3 纯轮廓图
  s 保存当前参数/轮廓 -> 生成 paths.json、fourier.json 并打印路径
  q / ESC 退出

如果输出目录下已有 params.json，会先读取它作为初始滑块参数。
"""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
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
    compute_norm,
    describe_polarity,
    extract_contours,
    load_rgb,
    preprocess_mask,
    save_outputs,
)
from tune_contours import (
    MAX_DISPLAY_DIM,
    TB_BLUR,
    TB_CLOSE,
    TB_ILLUM,
    TB_INVERT,
    TB_MIN_AREA,
    TB_OPEN,
    TB_SIMPLIFY,
    TB_THRESHOLD,
    _noop,
    render_view,
)

WIN = "AllInOne - Tune & DFT"
SCRIPT_DIR = Path(__file__).resolve().parent


def load_initial_params(out_dir: Path) -> dict:
    defaults = {
        "threshold": int(DEFAULT_THRESHOLD),
        "illumination": float(DEFAULT_ILLUMINATION),
        "blur": float(DEFAULT_BLUR),
        "close_radius": int(DEFAULT_CLOSE),
        "open_radius": int(DEFAULT_OPEN),
        "min_area": float(DEFAULT_MIN_AREA),
        "simplify": float(DEFAULT_SIMPLIFY),
        "invert": None,
    }
    param_path = out_dir / "params.json"
    if param_path.exists():
        try:
            saved = json.loads(param_path.read_text(encoding="utf-8"))
            for key in defaults:
                if key in saved and saved[key] is not None:
                    defaults[key] = saved[key]
            print(f"[AllInOne] loaded initial params from {param_path}")
        except Exception as exc:
            print(f"[AllInOne] failed to read {param_path}, using defaults: {exc}")
    return defaults


def run_generation(out_dir: Path):
    """contours.json -> paths.json -> fourier.json，返回 fourier.json 路径。"""
    contours_file = out_dir / "contours.json"
    paths_file = out_dir / "paths.json"
    fourier_file = out_dir / "fourier.json"

    print("[AllInOne] building paths ...", flush=True)
    subprocess.run(
        [sys.executable, str(SCRIPT_DIR / "build_paths.py"),
         str(contours_file), "-o", str(paths_file)],
        check=True,
    )

    print("[AllInOne] resampling + DFT ...", flush=True)
    subprocess.run(
        [sys.executable, str(SCRIPT_DIR / "resample_dft.py"),
         str(paths_file), "-o", str(fourier_file)],
        check=True,
    )

    print(f"[AllInOne] DFT output: {fourier_file}", flush=True)
    return fourier_file


def main() -> None:
    ap = argparse.ArgumentParser(description="AllInOne：实时调参并一键生成 DFT 数据")
    ap.add_argument("input", type=Path)
    ap.add_argument("-o", "--output", type=Path, default=None,
                    help="输出目录（默认 <图片目录>/tuned_out）")
    ap.add_argument("--max-dim", type=int, default=MAX_DISPLAY_DIM,
                    help="预览图最大边长")
    args = ap.parse_args()

    input_path = args.input.resolve()
    out_dir = (args.output if args.output is not None
               else input_path.parent / "tuned_out").resolve()

    rgb = load_rgb(input_path)
    h, w = rgb.shape[:2]

    init = load_initial_params(out_dir)
    init_invert = (1 if init["invert"] else 0) if init["invert"] is not None \
        else (1 if describe_polarity(rgb) else 0)

    scale = min(1.0, args.max_dim / float(max(h, w)))
    disp_w = max(1, int(round(w * scale)))
    disp_h = max(1, int(round(h * scale)))
    sx = disp_w / float(w)
    sy = disp_h / float(h)
    rgb_disp = cv2.resize(rgb, (disp_w, disp_h), interpolation=cv2.INTER_AREA)
    rgb_disp_bgr = cv2.cvtColor(rgb_disp, cv2.COLOR_RGB2BGR)

    def clamp_int(value, lo, hi):
        return max(lo, min(hi, int(round(value))))

    cv2.namedWindow(WIN, cv2.WINDOW_NORMAL)
    cv2.createTrackbar(TB_THRESHOLD, WIN, clamp_int(init["threshold"], 0, 255), 255, _noop)
    cv2.createTrackbar(TB_ILLUM, WIN, clamp_int(init["illumination"] * 1000.0, 0, 120), 120, _noop)
    cv2.createTrackbar(TB_BLUR, WIN, clamp_int(init["blur"] * 10.0, 0, 40), 40, _noop)
    cv2.createTrackbar(TB_CLOSE, WIN, clamp_int(init["close_radius"], 0, 20), 20, _noop)
    cv2.createTrackbar(TB_OPEN, WIN, clamp_int(init["open_radius"], 0, 15), 15, _noop)
    cv2.createTrackbar(TB_MIN_AREA, WIN, clamp_int(init["min_area"], 0, 3000), 3000, _noop)
    cv2.createTrackbar(TB_SIMPLIFY, WIN, clamp_int(init["simplify"] * 10.0, 0, 100), 100, _noop)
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
    print(f"output directory: {out_dir}")
    print("keys: 1 overlay | 2 mask | 3 contour | s save & generate DFT | q quit")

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
                cv2.setWindowTitle(WIN, f"AllInOne | contours={len(contours)}")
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
                try:
                    save_outputs(rgb, mask, contours, params, str(input_path), out_dir,
                                 threshold_used=params["threshold"])
                    print(f"[AllInOne] saved contours: {out_dir / 'contours.json'}", flush=True)
                    fourier_file = run_generation(out_dir)
                    print(f"[AllInOne] done. DFT JSON: {fourier_file}", flush=True)
                except subprocess.CalledProcessError as exc:
                    print(f"[AllInOne] generation failed: {exc}", flush=True)
                except Exception as exc:
                    print(f"[AllInOne] generation failed: {exc}", flush=True)
    finally:
        cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
