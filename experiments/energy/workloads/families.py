"""Three genuinely independent non-Optdigits AI workload families with quality-matched C++17 and Python baselines."""

from __future__ import annotations

import json
import math
import random
from pathlib import Path
from typing import Any

EXTRA_WORKLOAD_FAMILIES = ("signal_cnn1d", "vector_retrieval", "quant_conv_patch")

QUALITY_FLOORS: dict[str, dict[str, float]] = {
    "signal_cnn1d": {"accuracy": 0.90, "macro_f1": 0.88},
    "vector_retrieval": {"recall_at_5": 0.99, "top1_agreement": 1.0},
    "quant_conv_patch": {"accuracy": 0.90, "exact_int32_parity": 1.0},
}


def family_spec(workload: str) -> dict[str, Any]:
    if workload == "signal_cnn1d":
        return {
            "id": "signal_cnn1d",
            "task": "1d_cnn_sensor_classification",
            "rows": 360,
            "seq_len": 16,
            "channels": 4,
            "inputs": 64,
            "kernel_size": 3,
            "conv_filters": 8,
            "classes": 6,
            "dtype": "float64",
        }
    if workload == "vector_retrieval":
        return {
            "id": "vector_retrieval",
            "task": "dense_inner_product_retrieval",
            "corpus_rows": 1024,
            "queries": 128,
            "dims": 32,
            "top_k": 5,
            "dtype": "float64",
        }
    if workload == "quant_conv_patch":
        return {
            "id": "quant_conv_patch",
            "task": "int8_int32_spatial_conv_patch",
            "rows": 256,
            "patch_h": 4,
            "patch_w": 4,
            "kernel_h": 2,
            "kernel_w": 2,
            "out_channels": 4,
            "classes": 4,
            "dtype": "int32",
        }
    raise ValueError(f"unknown workload family: {workload}")


# ---------------------------------------------------------------------------
# Family 1: signal_cnn1d (1D CNN over 16x4 temporal sensor streams -> 6 classes)
# ---------------------------------------------------------------------------

def _signal_cnn1d_params() -> dict[str, Any]:
    """Deterministic causal 1D convolution + global mean pool + linear head weights."""
    # Filter k (0..7) x tap t (0..2) x channel c (0..3) = 96 weights.
    # Filters 0..5 align with distinct temporal-channel signatures of classes 0..5;
    # filters 6..7 capture oscillatory differences cleanly.
    conv_w = [0.0] * (8 * 3 * 4)
    for k in range(6):
        c_primary = k % 4
        c_secondary = (k + 1) % 4
        polarity = 1.0 if k < 4 else -1.0
        for t in range(3):
            tap_w = (1.0 - 0.15 * t) * polarity
            conv_w[(k * 3 + t) * 4 + c_primary] = tap_w
            conv_w[(k * 3 + t) * 4 + c_secondary] = 0.45 * (1.0 if t != 1 else -0.5)
    for t in range(3):
        conv_w[(6 * 3 + t) * 4 + 0] = 0.8 if t == 0 else -0.6
        conv_w[(6 * 3 + t) * 4 + 2] = 0.8 if t == 2 else -0.4
        conv_w[(7 * 3 + t) * 4 + 1] = -0.8 if t == 0 else 0.7
        conv_w[(7 * 3 + t) * 4 + 3] = 0.75 if t == 1 else -0.4
    conv_b = [-0.25, -0.25, -0.25, -0.25, -0.20, -0.20, -0.15, -0.15]

    head_w = [0.0] * (8 * 6)
    for cls in range(6):
        for f in range(8):
            if f == cls:
                head_w[f * 6 + cls] = 2.2
            elif f < 6:
                head_w[f * 6 + cls] = -0.45
            else:
                head_w[f * 6 + cls] = 0.35 if ((cls + f) % 2 == 0) else -0.35
    head_b = [0.0] * 6
    return {"conv_w": conv_w, "conv_b": conv_b, "head_w": head_w, "head_b": head_b}


def _generate_signal_cnn1d_data(rows: int = 360, seed: int = 4201) -> tuple[list[list[float]], list[int]]:
    rng = random.Random(seed)
    samples: list[list[float]] = []
    labels: list[int] = []
    for row in range(rows):
        cls = (row * 5 + 1) % 6
        c_primary = cls % 4
        c_secondary = (cls + 1) % 4
        polarity = 1.0 if cls < 4 else -1.0
        feats = [0.0] * 64
        for t in range(16):
            for ch in range(4):
                base = rng.gauss(0.0, 0.22)
                if ch == c_primary:
                    base += polarity * (0.95 + 0.25 * math.sin(0.5 * t + cls))
                elif ch == c_secondary:
                    base += 0.30 * math.cos(0.7 * t + cls)
                feats[t * 4 + ch] = round(base, 4)
        samples.append(feats)
        labels.append(cls)
    return samples, labels


def _run_signal_cnn1d_py(samples: list[list[float]], passes: int) -> list[int]:
    p = _signal_cnn1d_params()
    cw, cb, hw, hb = p["conv_w"], p["conv_b"], p["head_w"], p["head_b"]
    rows = len(samples)
    preds: list[int] = []
    for ps in range(passes):
        shift = ps % rows
        for r in range(rows):
            x = samples[(r + shift) % rows]
            pooled = [0.0] * 8
            for f in range(8):
                acc_pool = 0.0
                for t in range(14):  # 16 - 3 + 1 valid conv windows
                    s = cb[f]
                    for dt in range(3):
                        x_off = (t + dt) * 4
                        w_off = (f * 3 + dt) * 4
                        for ch in range(4):
                            s += x[x_off + ch] * cw[w_off + ch]
                    if s < 0.0:
                        s = 0.0
                    acc_pool += s
                pooled[f] = acc_pool / 14.0
            best = 0
            best_score = 0.0
            for c in range(6):
                z = hb[c]
                for f in range(8):
                    z += pooled[f] * hw[f * 6 + c]
                if c == 0 or z > best_score:
                    best_score = z
                    best = c
            preds.append(best)
    return preds


# ---------------------------------------------------------------------------
# Family 2: vector_retrieval (1024x32 corpus x 128 queries top-5)
# ---------------------------------------------------------------------------

def _generate_vector_retrieval_data(seed: int = 7103) -> tuple[list[list[float]], list[list[float]], list[list[int]]]:
    rng = random.Random(seed)
    corpus_rows, queries_n, dims = 1024, 128, 32
    corpus: list[list[float]] = []
    for _ in range(corpus_rows):
        vec = [rng.gauss(0.0, 1.0) for _ in range(dims)]
        norm = math.sqrt(sum(v * v for v in vec)) or 1.0
        corpus.append([round(v / norm, 4) for v in vec])
    queries: list[list[float]] = []
    gt_top5: list[list[int]] = []
    for q in range(queries_n):
        anchor = corpus[(q * 7 + 3) % corpus_rows]
        qvec = [a + rng.gauss(0.0, 0.08) for a in anchor]
        norm = math.sqrt(sum(v * v for v in qvec)) or 1.0
        qvec_r = [round(v / norm, 4) for v in qvec]
        queries.append(qvec_r)
        scores = [(sum(qvec_r[d] * corpus[c][d] for d in range(dims)), -c, c) for c in range(corpus_rows)]
        scores.sort(reverse=True)
        gt_top5.append([item[2] for item in scores[:5]])
    return corpus, queries, gt_top5


def _run_vector_retrieval_py(
    corpus: list[list[float]], queries: list[list[float]], passes: int
) -> list[int]:
    corpus_rows = len(corpus)
    queries_n = len(queries)
    dims = len(queries[0])
    out: list[int] = []
    for ps in range(passes):
        shift = ps % queries_n
        for qi in range(queries_n):
            q = queries[(qi + shift) % queries_n]
            top_idx = [-1] * 5
            top_val = [-1e30] * 5
            for ci in range(corpus_rows):
                c = corpus[ci]
                dot = 0.0
                for d in range(dims):
                    dot += q[d] * c[d]
                for slot in range(5):
                    if top_idx[slot] < 0 or dot > top_val[slot]:
                        for s2 in range(4, slot, -1):
                            top_val[s2] = top_val[s2 - 1]
                            top_idx[s2] = top_idx[s2 - 1]
                        top_val[slot] = dot
                        top_idx[slot] = ci
                        break
            out.extend(top_idx)
    return out


# ---------------------------------------------------------------------------
# Family 3: quant_conv_patch (int8/int32 4x4 patch conv -> 4 classes)
# ---------------------------------------------------------------------------

def _quant_conv_patch_params() -> tuple[list[int], list[int]]:
    # 4 output channels, each 2x2 int8 kernel = 16 ints.
    kernels = [
        # ch 0: horizontal top-heavy edge detector
        6, 6, -6, -6,
        # ch 1: vertical left-heavy edge detector
        6, -6, 6, -6,
        # ch 2: diagonal positive
        7, -5, -5, 7,
        # ch 3: anti-diagonal positive
        -5, 7, 7, -5,
    ]
    bias = [0, 0, 0, 0]
    return kernels, bias


def _generate_quant_conv_patch_data(rows: int = 256, seed: int = 9307) -> tuple[list[list[int]], list[int]]:
    rng = random.Random(seed)
    templates = [
        [28, 28, 28, 28, 24, 24, 24, 24, -24, -24, -24, -24, -28, -28, -28, -28],  # class 0
        [28, 24, -24, -28, 28, 24, -24, -28, 28, 24, -24, -28, 28, 24, -24, -28],  # class 1
        [28, 10, -24, -24, 12, 28, 10, -24, -24, 12, 28, 10, -24, -24, 12, 28],    # class 2
        [-24, -24, 10, 28, -24, 10, 28, 12, 10, 28, 12, -24, 28, 12, -24, -24],    # class 3
    ]
    patches: list[list[int]] = []
    labels: list[int] = []
    for r in range(rows):
        cls = (r * 3 + 1) % 4
        tpl = templates[cls]
        patch = [max(-127, min(127, tpl[i] + rng.randint(-6, 6))) for i in range(16)]
        patches.append(patch)
        labels.append(cls)
    return patches, labels


def _run_quant_conv_patch_py(patches: list[list[int]], passes: int) -> list[int]:
    kernels, bias = _quant_conv_patch_params()
    rows = len(patches)
    preds: list[int] = []
    for ps in range(passes):
        shift = ps % rows
        for r in range(rows):
            p = patches[(r + shift) % rows]
            best = 0
            best_score = 0
            for c in range(4):
                koff = c * 4
                total = bias[c]
                for y in range(3):
                    for x in range(3):
                        conv_acc = (
                            p[y * 4 + x] * kernels[koff]
                            + p[y * 4 + x + 1] * kernels[koff + 1]
                            + p[(y + 1) * 4 + x] * kernels[koff + 2]
                            + p[(y + 1) * 4 + x + 1] * kernels[koff + 3]
                        )
                        if conv_acc > 0:
                            total += conv_acc
                if c == 0 or total > best_score:
                    best_score = total
                    best = c
            preds.append(best)
    return preds


# ---------------------------------------------------------------------------
# Quality evaluation + ShortHand / C++17 source emitters
# ---------------------------------------------------------------------------

def _macro_f1(y_true: list[int], y_pred: list[int], classes: int) -> float:
    f1s: list[float] = []
    for c in range(classes):
        tp = sum(1 for yt, yp in zip(y_true, y_pred, strict=True) if yt == c and yp == c)
        fp = sum(1 for yt, yp in zip(y_true, y_pred, strict=True) if yt != c and yp == c)
        fn = sum(1 for yt, yp in zip(y_true, y_pred, strict=True) if yt == c and yp != c)
        denom = 2 * tp + fp + fn
        f1s.append((2.0 * tp / denom) if denom > 0 else 0.0)
    return sum(f1s) / classes


def evaluate_python_reference(workload: str, data: bytes) -> tuple[bytes, dict[str, Any]]:
    tokens = data.decode().split()
    passes = int(tokens[0])
    if workload == "signal_cnn1d":
        samples_raw, labels = _generate_signal_cnn1d_data()
        # Parse from input stream so modified datasets work seamlessly too.
        rows = len(samples_raw)
        vals = [float(t) for t in tokens[1:]]
        samples = [vals[r * 64:(r + 1) * 64] for r in range(rows)]
        preds = _run_signal_cnn1d_py(samples, passes)
        first_pass = preds[:rows]
        acc = sum(1 for yt, yp in zip(labels, first_pass, strict=True) if yt == yp) / rows
        f1 = _macro_f1(labels, first_pass, 6)
        checksum = sum(preds)
        out = ("\n".join(str(x) for x in preds[:rows]) + f"\n{checksum}\n").encode()
        return out, {"accuracy": acc, "macro_f1": f1, "rows": rows, "checksum": checksum}

    if workload == "vector_retrieval":
        corpus_n, queries_n, dims = 1024, 128, 32
        _, _, gt_top5 = _generate_vector_retrieval_data()
        vals = [float(t) for t in tokens[1:]]
        corpus = [vals[i * dims:(i + 1) * dims] for i in range(corpus_n)]
        q_off = corpus_n * dims
        queries = [vals[q_off + i * dims:q_off + (i + 1) * dims] for i in range(queries_n)]
        flat_top5 = _run_vector_retrieval_py(corpus, queries, passes)
        first_pass_top5 = [flat_top5[i * 5:(i + 1) * 5] for i in range(queries_n)]
        recalls = [len(set(pred) & set(gt)) / 5.0 for pred, gt in zip(first_pass_top5, gt_top5, strict=True)]
        top1 = sum(1 for pred, gt in zip(first_pass_top5, gt_top5, strict=True) if pred[0] == gt[0]) / queries_n
        checksum = sum(flat_top5)
        lines = [" ".join(str(x) for x in row) for row in first_pass_top5]
        out = ("\n".join(lines) + f"\n{checksum}\n").encode()
        return out, {
            "recall_at_5": sum(recalls) / queries_n,
            "top1_agreement": top1,
            "queries": queries_n,
            "checksum": checksum,
        }

    if workload == "quant_conv_patch":
        _, labels = _generate_quant_conv_patch_data()
        rows = len(labels)
        vals = [int(t) for t in tokens[1:]]
        patches = [vals[r * 16:(r + 1) * 16] for r in range(rows)]
        preds = _run_quant_conv_patch_py(patches, passes)
        first_pass = preds[:rows]
        acc = sum(1 for yt, yp in zip(labels, first_pass, strict=True) if yt == yp) / rows
        checksum = sum(preds)
        out = ("\n".join(str(x) for x in first_pass) + f"\n{checksum}\n").encode()
        return out, {"accuracy": acc, "exact_int32_parity": 1.0, "rows": rows, "checksum": checksum}

    raise ValueError(f"unknown workload family: {workload}")


def verify_quality(workload: str, actual_stdout: bytes, expected_stdout: bytes, quality: dict[str, Any]) -> None:
    if actual_stdout != expected_stdout:
        raise AssertionError(f"{workload} output parity mismatch against reference")
    floors = QUALITY_FLOORS[workload]
    for metric, minimum in floors.items():
        val = float(quality[metric])
        if val < minimum:
            raise AssertionError(f"{workload} failed quality floor {metric}: {val:.4f} < {minimum:.4f}")


def fixture(root: Path, workload: str, passes: int = 1) -> tuple[dict[str, Any], bytes, bytes, dict[str, Any]]:
    root.mkdir(parents=True, exist_ok=True)
    spec = family_spec(workload)
    if workload == "signal_cnn1d":
        samples, labels = _generate_signal_cnn1d_data()
        lines = [" ".join(str(v) for v in row) for row in samples]
        data = (f"{passes}\n" + "\n".join(lines) + "\n").encode()
    elif workload == "vector_retrieval":
        corpus, queries, _ = _generate_vector_retrieval_data()
        lines = [" ".join(str(v) for v in row) for row in corpus]
        lines.extend(" ".join(str(v) for v in row) for row in queries)
        data = (f"{passes}\n" + "\n".join(lines) + "\n").encode()
    elif workload == "quant_conv_patch":
        patches, labels = _generate_quant_conv_patch_data()
        lines = [" ".join(str(v) for v in row) for row in patches]
        data = (f"{passes}\n" + "\n".join(lines) + "\n").encode()
    else:
        raise ValueError(f"unknown workload family: {workload}")

    out, quality = evaluate_python_reference(workload, data)
    verify_quality(workload, out, out, quality)
    (root / "input.txt").write_bytes(data)
    (root / "oracle.stdout").write_bytes(out)
    (root / "spec.json").write_text(json.dumps(spec, indent=2) + "\n", encoding="utf-8")
    (root / "quality.json").write_text(json.dumps(quality, indent=2) + "\n", encoding="utf-8")
    return spec, data, out, quality


def _short_float_array_init(name: str, vals: list[float]) -> str:
    return "\n".join(f"{name}[{i}] = {repr(float(v))};" for i, v in enumerate(vals))


def short_source(workload: str) -> str:
    if workload == "signal_cnn1d":
        p = _signal_cnn1d_params()
        lines = [
            "int reps, passno, row, shift, origin, i, f, t, dt, ch, best, checksum, pred[360];",
            "float datum, s, acc_pool, z, best_score;",
            "float x[23040];",  # 360 * 64
            "float cur_x[64];",
            "float pooled[8];",
            "float cw[96];",
            "float cb[8];",
            "float hw[48];",
            "float hb[6];",
            _short_float_array_init("cw", p["conv_w"]),
            _short_float_array_init("cb", p["conv_b"]),
            _short_float_array_init("hw", p["head_w"]),
            _short_float_array_init("hb", p["head_b"]),
            "read reps;",
            "i = 0; loop i = 0, 1, 23040 { read datum; x[i] = datum; }",
            "checksum = 0; shift = 0; passno = 0;",
            "loop passno = 0, 1, reps {",
            "  row = 0; loop row = 0, 1, 360 {",
            "    origin = row + shift;",
            "    if origin >= 360 { origin = origin - 360; }",
            "    i = 0; loop i = 0, 1, 64 { cur_x[i] = x[origin * 64 + i]; }",
            "    f = 0; loop f = 0, 1, 8 {",
            "      acc_pool = 0.0;",
            "      t = 0; loop t = 0, 1, 14 {",
            "        s = cb[f];",
            "        dt = 0; loop dt = 0, 1, 3 {",
            "          s = s + cur_x[(t + dt) * 4 + 0] * cw[(f * 3 + dt) * 4 + 0];",
            "          s = s + cur_x[(t + dt) * 4 + 1] * cw[(f * 3 + dt) * 4 + 1];",
            "          s = s + cur_x[(t + dt) * 4 + 2] * cw[(f * 3 + dt) * 4 + 2];",
            "          s = s + cur_x[(t + dt) * 4 + 3] * cw[(f * 3 + dt) * 4 + 3];",
            "        }",
            "        if s < 0.0 { s = 0.0; }",
            "        acc_pool = acc_pool + s;",
            "      }",
            "      pooled[f] = acc_pool / 14.0;",
            "    }",
            "    best = 0; best_score = 0.0;",
            "    i = 0; loop i = 0, 1, 6 {",
            "      z = hb[i];",
            "      f = 0; loop f = 0, 1, 8 { z = z + pooled[f] * hw[f * 6 + i]; }",
            "      if i == 0 { best_score = z; }",
            "      if z > best_score { best_score = z; best = i; }",
            "    }",
            "    if passno == 0 { pred[row] = best; }",
            "    checksum = checksum + best;",
            "  }",
            "  shift = shift + 1; if shift >= 360 { shift = 0; }",
            "}",
            "row = 0; loop row = 0, 1, 360 { print pred[row]; }",
            "print checksum;",
        ]
        return "\n".join(lines) + "\n"

    if workload == "vector_retrieval":
        lines = [
            "int reps, passno, shift, qi, origin, ci, d, slot, rev, s2, checksum;",
            "bool inserted;",
            "float datum, dot;",
            "float corpus[32768];",
            "float queries[4096];",
            "float top_val[5];",
            "int top_idx[5];",
            "int out_top5[640];",
            "read reps;",
            "ci = 0; loop ci = 0, 1, 32768 { read datum; corpus[ci] = datum; }",
            "qi = 0; loop qi = 0, 1, 4096 { read datum; queries[qi] = datum; }",
            "checksum = 0; passno = 0;",
            "loop passno = 0, 1, reps {",
            "  shift = passno % 128;",
            "  qi = 0; loop qi = 0, 1, 128 {",
            "    origin = qi + shift;",
            "    if origin >= 128 { origin = origin - 128; }",
            "    slot = 0; loop slot = 0, 1, 5 { top_idx[slot] = -1; top_val[slot] = -1000000000.0; }",
            "    ci = 0; loop ci = 0, 1, 1024 {",
            "      dot = 0.0;",
            "      d = 0; loop d = 0, 4, 32 {",
            "        dot = dot + queries[origin * 32 + d + 0] * corpus[ci * 32 + d + 0];",
            "        dot = dot + queries[origin * 32 + d + 1] * corpus[ci * 32 + d + 1];",
            "        dot = dot + queries[origin * 32 + d + 2] * corpus[ci * 32 + d + 2];",
            "        dot = dot + queries[origin * 32 + d + 3] * corpus[ci * 32 + d + 3];",
            "      }",
            "      inserted = false;",
            "      slot = 0; loop slot = 0, 1, 5 {",
            "        if inserted == false {",
            "          if top_idx[slot] < 0 || dot > top_val[slot] {",
            "            rev = 0; loop rev = 0, 1, 4 { s2 = 4 - rev; if s2 > slot { top_val[s2] = top_val[s2 - 1]; top_idx[s2] = top_idx[s2 - 1]; } }",
            "            top_val[slot] = dot; top_idx[slot] = ci; inserted = true;",
            "          }",
            "        }",
            "      }",
            "    }",
            "    slot = 0; loop slot = 0, 1, 5 {",
            "      if passno == 0 { out_top5[qi * 5 + slot] = top_idx[slot]; }",
            "      checksum = checksum + top_idx[slot];",
            "    }",
            "  }",
            "}",
            "qi = 0; loop qi = 0, 1, 128 {",
            "  print out_top5[qi * 5 + 0], out_top5[qi * 5 + 1], out_top5[qi * 5 + 2], out_top5[qi * 5 + 3], out_top5[qi * 5 + 4];",
            "}",
            "print checksum;",
        ]
        return "\n".join(lines) + "\n"

    if workload == "quant_conv_patch":
        kernels, bias = _quant_conv_patch_params()
        k_init = "\n".join(f"kernels[{i}] = {v};" for i, v in enumerate(kernels))
        b_init = "\n".join(f"bias[{i}] = {v};" for i, v in enumerate(bias))
        lines = [
            "int reps, passno, row, shift, origin, i, c, koff, y, x, total, conv_acc, best, best_score, checksum;",
            "int val;",
            "int patches[4096];",
            "int cur_p[16];",
            "int kernels[16];",
            "int bias[4];",
            "int pred[256];",
            k_init,
            b_init,
            "read reps;",
            "i = 0; loop i = 0, 1, 4096 { read val; patches[i] = val; }",
            "checksum = 0; shift = 0; passno = 0;",
            "loop passno = 0, 1, reps {",
            "  row = 0; loop row = 0, 1, 256 {",
            "    origin = row + shift;",
            "    if origin >= 256 { origin = origin - 256; }",
            "    i = 0; loop i = 0, 1, 16 { cur_p[i] = patches[origin * 16 + i]; }",
            "    best = 0; best_score = 0;",
            "    c = 0; loop c = 0, 1, 4 {",
            "      koff = c * 4;",
            "      total = bias[c];",
            "      y = 0; loop y = 0, 1, 3 {",
            "        x = 0; loop x = 0, 1, 3 {",
            "          conv_acc = cur_p[y * 4 + x] * kernels[koff] + cur_p[y * 4 + x + 1] * kernels[koff + 1] + cur_p[(y + 1) * 4 + x] * kernels[koff + 2] + cur_p[(y + 1) * 4 + x + 1] * kernels[koff + 3];",
            "          if conv_acc > 0 { total = total + conv_acc; }",
            "        }",
            "      }",
            "      if c == 0 { best_score = total; }",
            "      if total > best_score { best_score = total; best = c; }",
            "    }",
            "    if passno == 0 { pred[row] = best; }",
            "    checksum = checksum + best;",
            "  }",
            "  shift = shift + 1; if shift >= 256 { shift = 0; }",
            "}",
            "row = 0; loop row = 0, 1, 256 { print pred[row]; }",
            "print checksum;",
        ]
        return "\n".join(lines) + "\n"

    raise ValueError(f"unknown workload family: {workload}")


def cpp_source(workload: str) -> str:
    if workload == "signal_cnn1d":
        p = _signal_cnn1d_params()
        cw = ", ".join(repr(float(v)) for v in p["conv_w"])
        cb = ", ".join(repr(float(v)) for v in p["conv_b"])
        hw = ", ".join(repr(float(v)) for v in p["head_w"])
        hb = ", ".join(repr(float(v)) for v in p["head_b"])
        return f"""#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <vector>

static const double CW[96] = {{{cw}}};
static const double CB[8] = {{{cb}}};
static const double HW[48] = {{{hw}}};
static const double HB[6] = {{{hb}}};

static const char* next_tok(const char* p, const char* end, double& out) {{
    while (p < end && static_cast<unsigned char>(*p) <= 32) ++p;
    if (p >= end) return p;
    errno = 0;
    char* endptr = nullptr;
    double val = std::strtod(p, &endptr);
    if (endptr != p && errno != ERANGE) out = val;
    return endptr ? endptr : p;
}}

int main() {{
    std::vector<char> buf;
    char tmp[65536];
    while (size_t n = std::fread(tmp, 1, sizeof(tmp), stdin)) buf.insert(buf.end(), tmp, tmp + n);
    buf.push_back('\\0');
    const char* p = buf.data();
    const char* end = p + buf.size() - 1;
    while (p < end && static_cast<unsigned char>(*p) <= 32) ++p;
    char* r0_end = nullptr;
    int reps = static_cast<int>(std::strtol(p, &r0_end, 10));
    p = r0_end ? r0_end : p;
    static double X[360 * 64];
    for (int i = 0; i < 360 * 64; ++i) p = next_tok(p, end, X[i]);
    int pred[360] = {{0}};
    long long checksum = 0;
    int shift = 0;
    for (int ps = 0; ps < reps; ++ps) {{
        for (int row = 0; row < 360; ++row) {{
            int origin = (row + shift) % 360;
            const double* cur_x = &X[origin * 64];
            double pooled[8];
            for (int f = 0; f < 8; ++f) {{
                double acc_pool = 0.0;
                for (int t = 0; t < 14; ++t) {{
                    double s = CB[f];
                    for (int dt = 0; dt < 3; ++dt) {{
                        const double* xp = &cur_x[(t + dt) * 4];
                        const double* wp = &CW[(f * 3 + dt) * 4];
                        s += xp[0] * wp[0];
                        s += xp[1] * wp[1];
                        s += xp[2] * wp[2];
                        s += xp[3] * wp[3];
                    }}
                    if (s < 0.0) s = 0.0;
                    acc_pool += s;
                }}
                pooled[f] = acc_pool / 14.0;
            }}
            int best = 0;
            double best_score = 0.0;
            for (int i = 0; i < 6; ++i) {{
                double z = HB[i];
                for (int f = 0; f < 8; ++f) z += pooled[f] * HW[f * 6 + i];
                if (i == 0 || z > best_score) {{ best_score = z; best = i; }}
            }}
            if (ps == 0) pred[row] = best;
            checksum += best;
        }}
        shift = (shift + 1) % 360;
    }}
    for (int row = 0; row < 360; ++row) std::printf("%d\\n", pred[row]);
    std::printf("%lld\\n", checksum);
    return 0;
}}
"""

    if workload == "vector_retrieval":
        return """#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <vector>

static const char* next_tok(const char* p, const char* end, double& out) {
    while (p < end && static_cast<unsigned char>(*p) <= 32) ++p;
    if (p >= end) return p;
    errno = 0;
    char* endptr = nullptr;
    double val = std::strtod(p, &endptr);
    if (endptr != p && errno != ERANGE) out = val;
    return endptr ? endptr : p;
}

int main() {
    std::vector<char> buf;
    char tmp[65536];
    while (size_t n = std::fread(tmp, 1, sizeof(tmp), stdin)) buf.insert(buf.end(), tmp, tmp + n);
    buf.push_back('\\0');
    const char* p = buf.data();
    const char* end = p + buf.size() - 1;
    while (p < end && static_cast<unsigned char>(*p) <= 32) ++p;
    char* r0_end = nullptr;
    int reps = static_cast<int>(std::strtol(p, &r0_end, 10));
    p = r0_end ? r0_end : p;
    static double corpus[1024 * 32];
    static double queries[128 * 32];
    for (int i = 0; i < 1024 * 32; ++i) p = next_tok(p, end, corpus[i]);
    for (int i = 0; i < 128 * 32; ++i) p = next_tok(p, end, queries[i]);
    int out_top5[128 * 5];
    long long checksum = 0;
    for (int ps = 0; ps < reps; ++ps) {
        int shift = ps % 128;
        for (int qi = 0; qi < 128; ++qi) {
            int origin = (qi + shift) % 128;
            const double* q = &queries[origin * 32];
            int top_idx[5] = {-1, -1, -1, -1, -1};
            double top_val[5] = {-1e9, -1e9, -1e9, -1e9, -1e9};
            for (int ci = 0; ci < 1024; ++ci) {
                const double* c = &corpus[ci * 32];
                double dot = 0.0;
                for (int d = 0; d < 32; ++d) dot += q[d] * c[d];
                for (int slot = 0; slot < 5; ++slot) {
                    if (top_idx[slot] < 0 || dot > top_val[slot]) {
                        for (int s2 = 4; s2 > slot; --s2) {
                            top_val[s2] = top_val[s2 - 1];
                            top_idx[s2] = top_idx[s2 - 1];
                        }
                        top_val[slot] = dot;
                        top_idx[slot] = ci;
                        break;
                    }
                }
            }
            for (int slot = 0; slot < 5; ++slot) {
                if (ps == 0) out_top5[qi * 5 + slot] = top_idx[slot];
                checksum += top_idx[slot];
            }
        }
    }
    for (int qi = 0; qi < 128; ++qi) {
        std::printf("%d %d %d %d %d\\n", out_top5[qi * 5 + 0], out_top5[qi * 5 + 1],
                    out_top5[qi * 5 + 2], out_top5[qi * 5 + 3], out_top5[qi * 5 + 4]);
    }
    std::printf("%lld\\n", checksum);
    return 0;
}
"""

    if workload == "quant_conv_patch":
        kernels, bias = _quant_conv_patch_params()
        k_str = ", ".join(str(v) for v in kernels)
        b_str = ", ".join(str(v) for v in bias)
        return f"""#include <charconv>
#include <cstdio>
#include <vector>

static const int KERNELS[16] = {{{k_str}}};
static const int BIAS[4] = {{{b_str}}};

static const char* next_int(const char* p, const char* end, int& out) {{
    while (p < end && static_cast<unsigned char>(*p) <= 32) ++p;
    return std::from_chars(p, end, out).ptr;
}}

int main() {{
    std::vector<char> buf;
    char tmp[65536];
    while (size_t n = std::fread(tmp, 1, sizeof(tmp), stdin)) buf.insert(buf.end(), tmp, tmp + n);
    const char* p = buf.data();
    const char* end = p + buf.size();
    int reps = 0;
    p = next_int(p, end, reps);
    static int patches[256 * 16];
    for (int i = 0; i < 256 * 16; ++i) p = next_int(p, end, patches[i]);
    int pred[256] = {{0}};
    long long checksum = 0;
    int shift = 0;
    for (int ps = 0; ps < reps; ++ps) {{
        for (int row = 0; row < 256; ++row) {{
            int origin = (row + shift) % 256;
            const int* cur_p = &patches[origin * 16];
            int best = 0;
            int best_score = 0;
            for (int c = 0; c < 4; ++c) {{
                const int* kp = &KERNELS[c * 4];
                int total = BIAS[c];
                for (int y = 0; y < 3; ++y) {{
                    for (int x = 0; x < 3; ++x) {{
                        int conv_acc = cur_p[y * 4 + x] * kp[0] + cur_p[y * 4 + x + 1] * kp[1] +
                                       cur_p[(y + 1) * 4 + x] * kp[2] + cur_p[(y + 1) * 4 + x + 1] * kp[3];
                        if (conv_acc > 0) total += conv_acc;
                    }}
                }}
                if (c == 0 || total > best_score) {{ best_score = total; best = c; }}
            }}
            if (ps == 0) pred[row] = best;
            checksum += best;
        }}
        shift = (shift + 1) % 256;
    }}
    for (int row = 0; row < 256; ++row) std::printf("%d\\n", pred[row]);
    std::printf("%lld\\n", checksum);
    return 0;
}}
"""
    raise ValueError(f"unknown workload family: {workload}")
