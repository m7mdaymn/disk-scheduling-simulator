"""Builds the report/slide figures from the CSV files written by
`disksim --demo --export` (run that first, from the project folder).

Usage:  python docs/tools/make_figures.py   (from the project folder)
"""
import csv
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
RESULTS = ROOT / "results"
OUT = ROOT / "docs" / "figures"

POLICIES = ["FCFS", "SSTF", "SCAN", "C-SCAN", "LOOK", "C-LOOK"]
BLUE = "#257de0"        # categorical slot 1 (main series)
ORANGE = "#f47230"      # categorical slot 2 (highlight)
GRAY = "#9a9a9a"
TEXT = "#191919"
TEXT_2 = "#666666"

plt.rcParams.update({
    "font.family": "DejaVu Sans",
    "font.size": 10,
    "axes.edgecolor": "#bbbbbb",
    "axes.labelcolor": TEXT_2,
    "xtick.color": TEXT_2,
    "ytick.color": TEXT_2,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "grid.color": "#e6e6e6",
    "grid.linewidth": 0.8,
    "axes.axisbelow": True,
    "figure.dpi": 200,
})


def read_csv(path):
    with open(path, newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


def save(fig, name):
    OUT.mkdir(parents=True, exist_ok=True)
    fig.savefig(OUT / name, bbox_inches="tight", facecolor="white")
    plt.close(fig)
    print("wrote", OUT / name)


def bar_labels(ax, bars, fmt="{:.0f}"):
    for bar in bars:
        ax.annotate(fmt.format(bar.get_height()), (bar.get_x() + bar.get_width() / 2, bar.get_height()),
                    xytext=(0, 3), textcoords="offset points", ha="center", fontsize=9, color=TEXT)


def head_movement_grid(workload="textbook"):
    """Six small multiples: the textbook head-movement charts."""
    moves = defaultdict(list)
    for row in read_csv(RESULTS / workload / "head_paths.csv"):
        moves[row["policy"]].append(row)
    services = defaultdict(list)
    for row in read_csv(RESULTS / workload / "services.csv"):
        services[row["policy"]].append(row)
    seeks = {r["policy"]: r["total_seek"] for r in read_csv(RESULTS / workload / "comparison.csv")}

    fig, axes = plt.subplots(2, 3, figsize=(11, 6.4), sharex=True)
    for ax, policy in zip(axes.flat, POLICIES):
        for move in moves[policy]:
            jump = move["kind"] == "jump"
            ax.plot([int(move["from"]), int(move["to"])], [int(move["start_time"]), int(move["end_time"])],
                    color=GRAY if jump else BLUE, linewidth=2, linestyle="--" if jump else "-",
                    solid_capstyle="round")
        xs = [int(s["cylinder"]) for s in services[policy]]
        ys = [int(s["served_at"]) for s in services[policy]]
        ax.scatter(xs, ys, s=28, color=BLUE, edgecolor="white", linewidth=1.5, zorder=3)
        first = moves[policy][0]
        ax.scatter([int(first["from"])], [0], s=40, marker="D", color=ORANGE, edgecolor="white", zorder=4)
        ax.set_title(f"{policy}  -  total seek {seeks[policy]}", fontsize=11, color=TEXT, loc="left")
        ax.set_xlim(0, 199)
        ax.set_xticks([0, 50, 100, 150, 199])
        ax.invert_yaxis()
        ax.xaxis.set_ticks_position("top")
        ax.set_ylabel("time")
    fig.suptitle("Head movement on the textbook queue (head 53, moving up; diamond = start, dashed = return jump)",
                 fontsize=11, color=TEXT, y=1.0)
    fig.tight_layout()
    save(fig, "head_movement_textbook.png")


def textbook_metrics():
    rows = {r["policy"]: r for r in read_csv(RESULTS / "textbook" / "comparison.csv")}
    fig, (left, right) = plt.subplots(1, 2, figsize=(11, 3.6))
    for ax, key, title in [(left, "total_seek", "Total seek distance (cylinders)"),
                           (right, "avg_wait", "Average waiting time (time units)")]:
        values = [float(rows[p][key]) for p in POLICIES]
        best = min(values)
        bars = ax.bar(POLICIES, values, width=0.6, color=[ORANGE if v == best else BLUE for v in values])
        bar_labels(ax, bars)
        ax.set_title(title, loc="left", color=TEXT, fontsize=11)
        ax.grid(axis="x", visible=False)
    fig.text(0.01, -0.04, "Orange = lowest value. Textbook queue, head 53 moving up, return jump counted.",
             color=TEXT_2, fontsize=9)
    fig.tight_layout()
    save(fig, "textbook_metrics.png")


def relative_seek_heatmap():
    """Seek distance of every policy on every workload, relative to the best one (1.00 = best)."""
    workloads = ["textbook", "clustered", "sequential", "edge_heavy", "random_arrivals", "starvation_sstf"]
    matrix = []
    for workload in workloads:
        rows = {r["policy"]: float(r["total_seek"]) for r in read_csv(RESULTS / workload / "comparison.csv")}
        best = min(rows.values())
        matrix.append([rows[p] / best for p in POLICIES])

    fig, ax = plt.subplots(figsize=(8.5, 4))
    image = ax.imshow(matrix, cmap="Blues", vmin=1.0, vmax=3.0, aspect="auto")
    ax.set_xticks(range(len(POLICIES)), POLICIES)
    ax.set_yticks(range(len(workloads)), workloads)
    ax.grid(False)
    for i, row in enumerate(matrix):
        for j, value in enumerate(row):
            ax.text(j, i, f"{value:.2f}", ha="center", va="center", fontsize=9,
                    color="white" if value > 2.0 else TEXT)
    ax.set_title("Total seek relative to the best policy (1.00 = best, darker = worse)", loc="left",
                 color=TEXT, fontsize=11)
    fig.colorbar(image, ax=ax, fraction=0.03, pad=0.02)
    save(fig, "relative_seek_heatmap.png")


def starvation_chart():
    rows = read_csv(RESULTS / "starvation_sstf" / "services.csv")
    waits = {r["policy"]: int(r["waiting"]) for r in rows if r["request"] == "1"}
    max_waits = {r["policy"]: int(r["max_wait"]) for r in read_csv(RESULTS / "starvation_sstf" / "comparison.csv")}
    threshold = 400

    fig, (left, right) = plt.subplots(1, 2, figsize=(11, 3.6))
    for ax, data, title in [(left, waits, "Waiting time of far request #1 (cylinder 190)"),
                            (right, max_waits, "Worst waiting time of any request")]:
        values = [data[p] for p in POLICIES]
        bars = ax.bar(POLICIES, values, width=0.6, color=[ORANGE if v > threshold else BLUE for v in values])
        bar_labels(ax, bars)
        ax.axhline(threshold, color=TEXT_2, linewidth=1, linestyle=":")
        ax.set_title(title, loc="left", color=TEXT, fontsize=11)
        ax.grid(axis="x", visible=False)
    fig.text(0.01, -0.04, "Dotted line = starvation threshold (400); orange = above it. Workload starvation_sstf: 120 requests near the head arrive "
             "every 4 time units.", color=TEXT_2, fontsize=9)
    fig.tight_layout()
    save(fig, "starvation.png")


def ml_charts():
    values = {r["item"]: r["value"] for r in read_csv(RESULTS / "ml_evaluation.csv")}
    k = values["chosen_k"]

    # Recommender vs. fixed policies.
    labels = [f"k-NN\n(k={k})"] + [f"always\n{p}" for p in POLICIES]
    rates = [float(values["optimal_rate"]) * 100] + [float(values[f"always_{p}"]) * 100 for p in POLICIES]
    fig, ax = plt.subplots(figsize=(9, 3.6))
    bars = ax.bar(labels, rates, width=0.6, color=[ORANGE] + [BLUE] * len(POLICIES))
    bar_labels(ax, bars, "{:.1f}%")
    ax.set_ylim(0, 100)
    ax.set_ylabel("optimal picks on test set (%)")
    ax.set_title("How often the choice is as good as the measured best (750 unseen workloads)", loc="left",
                 color=TEXT, fontsize=11)
    ax.grid(axis="x", visible=False)
    save(fig, "ml_vs_baselines.png")

    # Cross-validation curve.
    ks = sorted(int(key[5:]) for key in values if key.startswith("cv_k_"))
    cv = [float(values[f"cv_k_{x}"]) * 100 for x in ks]
    fig, ax = plt.subplots(figsize=(6, 3.2))
    ax.plot(ks, cv, color=BLUE, linewidth=2, marker="o", markersize=6, markeredgecolor="white")
    best = ks[cv.index(max(cv))]
    ax.scatter([best], [max(cv)], s=60, color=ORANGE, edgecolor="white", linewidth=1.5, zorder=3)
    ax.annotate(f"chosen k = {best}", (best, max(cv)), xytext=(0, -45), textcoords="offset points", ha="center",
                va="top", fontsize=9, color=TEXT)
    ax.set_ylim(min(cv) - 0.5, max(cv) + 0.5)
    ax.set_xticks(ks)
    ax.set_xlabel("k (number of neighbours)")
    ax.set_ylabel("validation optimal rate (%)")
    ax.set_title("Choosing k with 5-fold cross-validation", loc="left", color=TEXT, fontsize=11)
    save(fig, "ml_cross_validation.png")

    # Confusion matrix.
    matrix = [[int(values[f"confusion_{a}_{p}"]) for p in POLICIES] for a in POLICIES]
    fig, ax = plt.subplots(figsize=(6.2, 4.6))
    ax.imshow(matrix, cmap="Blues", aspect="auto")
    ax.set_xticks(range(6), POLICIES)
    ax.set_yticks(range(6), POLICIES)
    ax.set_xlabel("predicted by k-NN")
    ax.set_ylabel("measured best")
    ax.grid(False)
    peak = max(max(row) for row in matrix)
    for i, row in enumerate(matrix):
        for j, value in enumerate(row):
            ax.text(j, i, str(value), ha="center", va="center", fontsize=9,
                    color="white" if value > peak / 2 else TEXT)
    ax.set_title("Confusion matrix (test set)", loc="left", color=TEXT, fontsize=11)
    save(fig, "ml_confusion.png")


if __name__ == "__main__":
    head_movement_grid()
    textbook_metrics()
    relative_seek_heatmap()
    starvation_chart()
    ml_charts()
