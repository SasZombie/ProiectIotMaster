import csv
import numpy as np
from sklearn.ensemble import IsolationForest


def causal_dtemp(temp: np.ndarray) -> np.ndarray:
    if len(temp) == 0:
        return np.array([], dtype=float)
    d = np.empty_like(temp, dtype=float)
    d[0] = 0.0
    d[1:] = temp[1:] - temp[:-1]
    return d


def causal_rolling_std(temp: np.ndarray, window: int = 11) -> np.ndarray:
    out = np.empty_like(temp, dtype=float)
    for i in range(len(temp)):
        start = max(0, i - window + 1)
        out[i] = temp[start : i + 1].std()
    return out


def consecutive_streak(preds: np.ndarray, min_len: int) -> np.ndarray:
    streak = np.zeros_like(preds, dtype=int)
    count = 0
    for i, p in enumerate(preds):
        count = count + 1 if p == 1 else 0
        if count >= min_len:
            streak[i] = 1
    return streak


def export_isolation_forest_h(
    model: IsolationForest,
    threshold: float,
    streak_len: int,
    out_path: str = "freezer_model.h",
) -> None:
    trees = []
    for est in model.estimators_:
        t = est.tree_
        trees.append((
            t.children_left,
            t.children_right,
            t.feature,
            t.threshold,
            t.n_node_samples,
        ))

    max_samples = model._max_samples
    if isinstance(max_samples, (int, np.integer)):
        n_samples = int(max_samples)
    else:
        n_samples = min(256, int(model.n_features_in_))

    lines = [
        "#pragma once",
        "#include <stdint.h>",
        "",
        f"#define IF_N_TREES {len(trees)}",
        f"#define IF_N_FEATURES {int(model.n_features_in_)}",
        f"#define IF_MAX_SAMPLES {n_samples}",
        f"static const float IF_OFFSET = {float(model.offset_):.8f}f;",
        f"static const float IF_ANOMALY_THRESHOLD = {float(threshold):.8f}f;",
        f"static const int IF_STREAK_LEN = {int(streak_len)};",
        "",
        "typedef struct {",
        "  int32_t left;",
        "  int32_t right;",
        "  int32_t feature;",
        "  float threshold;",
        "  int32_t n_samples;",
        "} IFNode;",
        "",
        "typedef struct {",
        "  int32_t n_nodes;",
        "  const IFNode* nodes;",
        "} IFTree;",
        "",
    ]

    for i, (cl, cr, feat, thr, ns) in enumerate(trees):
        n_nodes = len(feat)
        lines.append(f"static const IFNode TREE_{i}_NODES[{n_nodes}] = {{")
        for j in range(n_nodes):
            lines.append(
                f"  {{{int(cl[j])}, {int(cr[j])}, {int(feat[j])}, {float(thr[j]):.8f}f, {int(ns[j])}}},"
            )
        lines.append("};")

    lines.append("static const IFTree IF_TREES[IF_N_TREES] = {")
    for i, (_, _, feat, _, _) in enumerate(trees):
        lines.append(f"  {{{len(feat)}, TREE_{i}_NODES}},")
    lines.append("};")

    with open(out_path, "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"Wrote {out_path} ({len(trees)} trees)")


def main(csv_path: str = "freezer_dummy_data.csv") -> None:
    temps, hums, labels = [], [], []
    with open(csv_path, newline="") as f:
        for r in csv.DictReader(f):
            temps.append(float(r["temperature"]))
            hums.append(float(r["humidity"]))
            labels.append(int(float(r["is_defrost_label"])))

    temp = np.array(temps, dtype=float)
    humidity = np.array(hums, dtype=float)
    y_eval = np.array(labels, dtype=int)

    dtemp = causal_dtemp(temp)
    rolling_std = causal_rolling_std(temp, window=11)
    X = np.column_stack([temp, humidity, dtemp, rolling_std])

    normal_idx = np.where(y_eval == 0)[0]
    split = int(0.7 * len(normal_idx))
    fit_idx = normal_idx[:split]
    cal_idx = normal_idx[split:]

    model = IsolationForest(
        n_estimators=40, 
        contamination="auto",
        random_state=42,
    )
    model.fit(X[fit_idx])

    anomaly_score = -model.decision_function(X)
    threshold = float(np.percentile(anomaly_score[cal_idx], 99))
    streak_len = 3

    preds = consecutive_streak((anomaly_score > threshold).astype(int), streak_len)
    tp = int(((preds == 1) & (y_eval == 1)).sum())
    fp = int(((preds == 1) & (y_eval == 0)).sum())
    print(f"Threshold: {threshold:.4f} | Streak TP: {tp}/{int(y_eval.sum())} | FP: {fp}")

    export_isolation_forest_h(model, threshold, streak_len, "freezer_model.h")


if __name__ == "__main__":
    main()