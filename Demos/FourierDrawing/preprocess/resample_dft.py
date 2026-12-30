"""轮廓路径 -> 弧长均匀重采样 -> DFT（频域本轮系数）。

DFT 使用 numpy.fft（现成实现，不手写循环）：
  z[n] = x[n] + i*y[n]  （沿闭合路径按弧长均匀采样的点）
  C = fftshift(fft(z)) / N
  z(u) = sum_k (re_k + i*im_k) * exp(i * 2*pi * freq_k * u),  u in [0,1)
  每个系数对应一个本轮：radius = |C_k|，phase = arg(C_k)，freq 为整数圈数。

用法：
  python resample_dft.py tuned_out/paths.json -o tuned_out/fourier.json
  python resample_dft.py tuned_out/paths.json --samples 512 --max-coeffs 128
"""

from __future__ import annotations

import argparse
import json
import math
from pathlib import Path

import numpy as np


def _clean_closed_points(points: list) -> np.ndarray:
    pts = np.asarray(points, dtype=np.float64)
    if pts.ndim != 2 or len(pts) == 0:
        return np.zeros((0, 2), dtype=np.float64)
    # 去掉连续重复点
    keep = [0]
    for i in range(1, len(pts)):
        if abs(pts[i, 0] - pts[i - 1, 0]) > 1e-9 or abs(pts[i, 1] - pts[i - 1, 1]) > 1e-9:
            keep.append(i)
    pts = pts[keep]
    # 闭合路径如果首尾重复，去掉最后一个
    if len(pts) > 1 and abs(pts[0, 0] - pts[-1, 0]) <= 1e-9 and abs(pts[0, 1] - pts[-1, 1]) <= 1e-9:
        pts = pts[:-1]
    return pts


def resample_closed(points: list, n: int) -> np.ndarray:
    """沿闭合折线按弧长均匀采样 n 个点（不含重复的终点）。"""
    if n <= 0:
        raise ValueError("sample count must be positive")
    pts = _clean_closed_points(points)
    if len(pts) == 0:
        return np.zeros((n, 2), dtype=np.float64)
    if len(pts) == 1:
        return np.repeat(pts, n, axis=0)

    m = len(pts)
    nxt = np.roll(pts, -1, axis=0)
    seg_vec = nxt - pts
    seg_len = np.hypot(seg_vec[:, 0], seg_vec[:, 1])
    if np.all(seg_len <= 1e-12):
        return np.repeat(pts[:1], n, axis=0)

    cum = np.concatenate([[0.0], np.cumsum(seg_len)])
    total = float(cum[-1])
    s = np.arange(n, dtype=np.float64) * (total / n)
    idx = np.searchsorted(cum, s, side="right") - 1
    idx = np.clip(idx, 0, m - 1)
    t = (s - cum[idx]) / np.maximum(seg_len[idx], 1e-12)
    res = pts[idx] + seg_vec[idx] * t[:, None]
    return res


def choose_sample_count(total_length: float, args) -> int:
    if args.samples > 0:
        return int(args.samples)
    raw = int(math.ceil(total_length / max(args.spacing, 1e-6)))
    raw = max(args.min_samples, min(args.max_samples, raw))
    # 向上取整到 2 的幂，便于 FFT 且频率索引整齐
    return 1 << (raw - 1).bit_length()


def compute_fourier(points: list, n: int, max_coeffs: int = 0) -> dict:
    res = resample_closed(points, n)
    z = res[:, 0] + 1j * res[:, 1]

    # 使用 numpy.fft 现有 DFT 实现
    spectrum = np.fft.fftshift(np.fft.fft(z)) / float(n)
    freqs = np.rint(np.fft.fftshift(np.fft.fftfreq(n)) * n).astype(int)

    # 从低频中心开始，按幅度降序排列，便于引擎从大到小画本轮
    order = np.argsort(-np.abs(spectrum), kind="stable")
    if max_coeffs > 0:
        order = order[:max_coeffs]

    coeffs = []
    for idx in order:
        c = spectrum[idx]
        coeffs.append({
            "freq": int(freqs[idx]),
            "re": round(float(c.real), 6),
            "im": round(float(c.imag), 6),
            "radius": round(float(abs(c)), 6),
            "phase": round(float(np.angle(c)), 6),
        })

    # 用 numpy.fft 的逆变换验证（包含舍入后的系数），不手写求和
    C_trunc = np.zeros(n, dtype=np.complex128)
    pos_of_freq = {int(f): i for i, f in enumerate(freqs)}
    for c in coeffs:
        C_trunc[pos_of_freq[c["freq"]]] = complex(c["re"], c["im"])
    rec = np.fft.ifft(np.fft.ifftshift(C_trunc) * float(n))
    max_err = float(np.max(np.abs(rec - z))) if n > 0 else 0.0

    res_len = float(np.sum(np.hypot(
        np.roll(res, -1, axis=0)[:, 0] - res[:, 0],
        np.roll(res, -1, axis=0)[:, 1] - res[:, 1])))
    return {
        "sample_count": int(n),
        "kept_coeffs": len(coeffs),
        "resampled_length": round(res_len, 4),
        "max_recon_error": round(max_err, 8),
        "coeffs": coeffs,
    }


def main() -> None:
    ap = argparse.ArgumentParser(description="路径弧长重采样 + DFT（numpy.fft）")
    ap.add_argument("input", type=Path, nargs="?",
                    default=Path(__file__).resolve().parent / "tuned_out" / "paths.json")
    ap.add_argument("-o", "--output", type=Path, default=None,
                    help="输出 fourier.json（默认与输入同目录）")
    ap.add_argument("--samples", type=int, default=0,
                    help="固定每个轮廓采样点数；0 表示按弧长自适应（默认）")
    ap.add_argument("--spacing", type=float, default=2.0,
                    help="自适应采样目标间距（像素/点）")
    ap.add_argument("--min-samples", type=int, default=64)
    ap.add_argument("--max-samples", type=int, default=8192)
    ap.add_argument("--max-coeffs", type=int, default=0,
                    help="每个轮廓最多保留前 K 个最大幅度系数；0 保留全部")
    ap.add_argument("--save-resampled", action="store_true",
                    help="在输出中附带重采样点（调试用，文件会变大）")
    args = ap.parse_args()

    in_path = args.input.resolve()
    out_path = args.output.resolve() if args.output else in_path.parent / "fourier.json"
    data = json.loads(in_path.read_text(encoding="utf-8"))
    paths = data.get("paths", [])

    out_paths = []
    total_samples = 0
    max_error = 0.0
    total_coeffs = 0
    for pi, path in enumerate(paths):
        points = path.get("points", [])
        if not points:
            continue
        # 用路径实际弧长估计采样数
        total_len = float(path.get("total_length", 0.0))
        if total_len <= 0.0:
            total_len = 1.0
        n = choose_sample_count(total_len, args)
        fourier = compute_fourier(points, n, args.max_coeffs)
        item = {
            "id": path.get("id", pi),
            "source": path.get("source"),
            "source_id": path.get("source_id"),
            "layer": path.get("layer"),
            "closed": bool(path.get("closed", True)),
            "original_length": path.get("original_length"),
            "total_length": path.get("total_length"),
            "retraced_length": path.get("retraced_length", 0.0),
            "sample_count": fourier["sample_count"],
            "kept_coeffs": fourier["kept_coeffs"],
            "resampled_length": fourier["resampled_length"],
            "max_recon_error": fourier["max_recon_error"],
            "coeffs": fourier["coeffs"],
        }
        if args.save_resampled:
            res = resample_closed(points, n)
            item["resampled_points"] = [[round(float(x), 4), round(float(y), 4)]
                                        for x, y in res]
        total_samples += fourier["sample_count"]
        total_coeffs += fourier["kept_coeffs"]
        max_error = max(max_error, fourier["max_recon_error"])
        out_paths.append(item)

    result = {
        "source_file": data.get("source_file"),
        "width": data.get("width"),
        "height": data.get("height"),
        "input_mode": data.get("input_mode"),
        "dft_backend": "numpy.fft",
        "dft_convention": "z(u) = sum_k (re + i*im) * exp(i*2*pi*freq*u), u in [0,1)",
        "resample": {
            "samples": int(args.samples),
            "spacing": float(args.spacing),
            "min_samples": int(args.min_samples),
            "max_samples": int(args.max_samples),
            "adaptive": args.samples <= 0,
        },
        "max_coeffs": int(args.max_coeffs),
        "path_count": len(out_paths),
        "total_samples": int(total_samples),
        "total_coeffs": int(total_coeffs),
        "max_recon_error": round(max_error, 8),
        "paths": out_paths,
    }
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(result, ensure_ascii=False), encoding="utf-8")

    print(f"input: {in_path}")
    print(f"paths: {len(out_paths)}")
    print(f"samples: {total_samples} (max N={max((p['sample_count'] for p in out_paths), default=0)})")
    print(f"coeffs: {total_coeffs} (max kept per path={max((p['kept_coeffs'] for p in out_paths), default=0)})")
    print(f"max reconstruction error (rounded coeffs): {max_error:.8f}")
    print(f"output: {out_path} ({out_path.stat().st_size / 1e6:.2f} MB)")


if __name__ == "__main__":
    main()
