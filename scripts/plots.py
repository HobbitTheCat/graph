from __future__ import annotations

from pathlib import Path
from typing import Any
from collections import defaultdict
import math


import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

ALGO_COLORS = {
    "MY_SORTED": "#1f77b4",  # Blue
    "MY_RANDOM": "#ff7f0e",  # Orange
    "METIS": "#2ca02c",      # Green
}

ALGO_LABELS = {
    "MY_SORTED": "MY (Sorted)",
    "MY_RANDOM": "MY (Random)",
    "METIS": "METIS",
}


def plot_cut_distribution(records: list[dict[str, Any]], output_dir: Path) -> Path | None:
    """Plot 1: Point cloud (scatter with jitter) showing every cut measurement per seed."""

    by_graph: dict[str, dict[str, list[int]]] = defaultdict(lambda: defaultdict(list))
    for r in records:
        algo = r["algorithm"].upper()
        by_graph[r["graph_name"]][algo].append(r["cut_weight"])

    graphs = list(by_graph.keys())
    if not graphs:
        return None

    num_graphs = len(graphs)
    cols = min(3, num_graphs)
    rows = (num_graphs + cols - 1) // cols

    fig, axes = plt.subplots(rows, cols, figsize=(5.8 * cols, 4.8 * rows), squeeze=False)
    fig.suptitle("Cut Weight Comparison Across Random Seeds\n(Cloud of points: lower is better)", fontsize=13, weight="bold")

    for idx, g_name in enumerate(graphs):
        r, c = divmod(idx, cols)
        ax = axes[r][c]

        algo_data = by_graph[g_name]
        algos_present = [a for a in ["MY_SORTED", "MY_RANDOM", "METIS"] if a in algo_data]

        all_vals = []
        for x_pos, algo in enumerate(algos_present):
            vals = algo_data[algo]
            all_vals.extend(vals)
            color = ALGO_COLORS.get(algo, "#555555")

            # Point cloud with horizontal jitter
            jitter = np.random.uniform(-0.12, 0.12, size=len(vals))
            ax.scatter(
                [x_pos + j for j in jitter],
                vals,
                color=color,
                edgecolors="black",
                linewidths=0.8,
                s=70,
                alpha=0.85,
                zorder=3,
                label=ALGO_LABELS.get(algo, algo) if idx == 0 else ""
            )

            # Draw solid bar for the mean
            mean_val = float(np.mean(vals))
            ax.hlines(mean_val, x_pos - 0.22, x_pos + 0.22, colors="black", linewidth=2.5, zorder=4)
            
            ax.text(
                x_pos + 0.25,
                mean_val,
                f"{mean_val:.1f}",
                va="center",
                ha="left",
                fontsize=8.5,
                weight="bold",
                color="#111111",
                bbox=dict(boxstyle="round,pad=0.15", facecolor="white", edgecolor="none", alpha=0.85),
                zorder=5,
            )
            
            ax.set_xlim(-0.5, len(algos_present) - 0.35)

        # Baseline reference line for METIS
        if "METIS" in algo_data:
            metis_mean = float(np.mean(algo_data["METIS"]))
            ax.axhline(metis_mean, color=ALGO_COLORS["METIS"], linestyle="--", linewidth=1.2, alpha=0.6, zorder=2)

        ax.set_xticks(range(len(algos_present)))
        ax.set_xticklabels([ALGO_LABELS.get(a, a) for a in algos_present], fontsize=10, weight="bold")
        ax.set_title(f"Graph: {g_name}", fontsize=11, weight="bold", pad=8)
        ax.set_ylabel("Cut Weight (Edges Cut)", fontsize=10)
        ax.grid(axis="y", linestyle=":", alpha=0.6)

        # Adjust Y limits for breathing room
        if all_vals:
            y_min, y_max = min(all_vals), max(all_vals)
            y_pad = max(5.0, (y_max - y_min) * 0.18)
            ax.set_ylim(max(0, y_min - y_pad), y_max + y_pad)

    # Hide extra unused subplots
    for idx in range(num_graphs, rows * cols):
        r, c = divmod(idx, cols)
        axes[r][c].set_visible(False)

    plt.tight_layout()
    out_path = output_dir / "cut_distribution.png"
    plt.savefig(out_path, dpi=300)
    plt.close()
    return out_path


def plot_phase_breakdown(records: list[dict[str, Any]], output_dir: Path) -> Path | None:
    """Plot 2: Stacked bar chart showing coarsening vs initial vs uncoarsening runtime."""

    # Group by (graph_name, algorithm)
    grouped: dict[tuple[str, str], list[dict[str, Any]]] = defaultdict(list)
    for r in records:
        grouped[(r["graph_name"], r["algorithm"].upper())].append(r)

    # Filter out toy graphs with < 100 vertices where coarsening was skipped
    valid_graphs = []
    for (g_name, algo), group in grouped.items():
        if group[0].get("num_vertices", 0) > 100 and g_name not in valid_graphs:
            valid_graphs.append(g_name)

    if not valid_graphs:
        # Fallback to all graphs if none > 100
        valid_graphs = sorted(list({r["graph_name"] for r in records}))

    num_graphs = len(valid_graphs)
    cols = min(3, num_graphs)
    rows = (num_graphs + cols - 1) // cols

    fig, axes = plt.subplots(rows, cols, figsize=(5.6 * cols, 5.0 * rows), squeeze=False)
    fig.suptitle("Phase Runtime Breakdown: The Uncoarsening (FM Refinement) Bottleneck", fontsize=13, weight="bold")

    for idx, g_name in enumerate(valid_graphs):
        r, c = divmod(idx, cols)
        ax = axes[r][c]

        algorithms = [a for a in ["MY_SORTED", "MY_RANDOM"] if (g_name, a) in grouped]
        if not algorithms:
            continue

        x = np.arange(len(algorithms))
        width = 0.45

        coarsen_times = []
        initial_times = []
        uncoarsen_times = []
        total_times = []

        for algo in algorithms:
            grp = grouped[(g_name, algo)]
            c = float(np.mean([r["time_coarsening_ms"] for r in grp]))
            i = float(np.mean([r["time_initial_ms"] for r in grp]))
            u = float(np.mean([r["time_uncoarsening_ms"] for r in grp]))
            t = float(np.mean([r["time_total_ms"] for r in grp]))
            coarsen_times.append(c)
            initial_times.append(i)
            uncoarsen_times.append(u)
            total_times.append(t)

        # Stacked bars
        b_coarsen = ax.bar(x, coarsen_times, width, label="Coarsening" if idx == 0 else "", color="#3498db")
        b_initial = ax.bar(x, initial_times, width, bottom=coarsen_times, label="Initial Partition" if idx == 0 else "", color="#f39c12")
        bottom_unc = [c + i for c, i in zip(coarsen_times, initial_times)]
        b_uncoarsen = ax.bar(x, uncoarsen_times, width, bottom=bottom_unc, label="Uncoarsening (FM)" if idx == 0 else "", color="#e74c3c")

        # Annotate total time on top, and uncoarsening percentage inside bar
        # Annotate total time on top, and uncoarsening percentage inside bar
        for i_pos, (c, i, unc, tot) in enumerate(zip(coarsen_times, initial_times, uncoarsen_times, total_times)):
            bar_top = c + i + unc  # реальная высота столбца
            ax.annotate(
                f"{tot:.1f} ms",
                xy=(i_pos, bar_top),
                xytext=(0, 3),  # отступ ровно 3 пикселя над столбцом
                textcoords="offset points",
                ha="center",
                va="bottom",
                fontsize=9,
                weight="bold",
            )
            if tot > 0:
                pct = (unc / tot) * 100.0
                if pct > 20:
                    red_center = c + i + (unc * 0.5)
                    ax.text(i_pos, red_center, f"{pct:.1f}%", ha="center", va="center", color="white", weight="bold", fontsize=10)
                    
        # Plot METIS total time as reference dashed line if available
        if (g_name, "METIS") in grouped:
            metis_tot = float(np.mean([r["time_total_ms"] for r in grouped[(g_name, "METIS")]]))
            ax.axhline(metis_tot, color=ALGO_COLORS["METIS"], linestyle="--", linewidth=1.8, label="METIS Total" if idx == 0 else "")
            ax.text(x[-1] + 0.35, metis_tot, f"METIS\n{metis_tot:.1f}ms", va="center", color=ALGO_COLORS["METIS"], fontsize=8, weight="bold")

        ax.set_xticks(x)
        ax.set_xticklabels([ALGO_LABELS.get(a, a) for a in algorithms], fontsize=10, weight="bold")
        ax.set_title(f"Graph: {g_name}", fontsize=11, weight="bold")
        ax.set_ylabel("Execution Time (ms)", fontsize=10)
        ax.grid(axis="y", linestyle=":", alpha=0.6)

    # Hide extra unused subplots
    for idx in range(num_graphs, rows * cols):
        r, c = divmod(idx, cols)
        axes[r][c].set_visible(False)

    fig.legend(loc="upper right", bbox_to_anchor=(0.99, 0.99), fontsize=9)
    plt.tight_layout(rect=[0, 0, 1, 0.92])
    out_path = output_dir / "phase_breakdown.png"
    plt.savefig(out_path, dpi=300)
    plt.close()
    return out_path


def plot_pareto(records: list[dict[str, Any]], output_dir: Path) -> Path | None:
    """Plot 3: Clear 2D Trade-off plot (Runtime vs Cut Weight) for each graph."""

    by_graph: dict[str, dict[str, list[dict[str, Any]]]] = defaultdict(lambda: defaultdict(list))
    for r in records:
        algo = r["algorithm"].upper()
        by_graph[r["graph_name"]][algo].append(r)

    graphs = list(by_graph.keys())
    if not graphs:
        return None

    num_graphs = len(graphs)
    cols = min(3, num_graphs)
    rows = (num_graphs + cols - 1) // cols

    fig, axes = plt.subplots(rows, cols, figsize=(5.8 * cols, 4.8 * rows), squeeze=False)
    fig.suptitle("Pareto Trade-off: Cut Weight vs. Execution Time\n(Lower-Left is Optimal: Faster and Better Cut)", fontsize=13, weight="bold")

    for idx, g_name in enumerate(graphs):
        r, c = divmod(idx, cols)
        ax = axes[r][c]

        algo_data = by_graph[g_name]

        all_times = []
        all_cuts = []

        for algo in ["MY_SORTED", "MY_RANDOM", "METIS"]:
            if algo not in algo_data:
                continue

            runs = algo_data[algo]
            cuts = [run["cut_weight"] for run in runs]
            times = [run["time_total_ms"] for run in runs]
            all_times.extend(times)
            all_cuts.extend(cuts)

            color = ALGO_COLORS.get(algo, "#555555")
            label = ALGO_LABELS.get(algo, algo)

            # Individual runs as translucent dots
            ax.scatter(times, cuts, color=color, alpha=0.35, s=40, zorder=3)

            # Mean centroid as large bold star
            mean_time = float(np.mean(times))
            mean_cut = float(np.mean(cuts))
            ax.scatter(
                mean_time,
                mean_cut,
                color=color,
                edgecolors="black",
                linewidths=1.2,
                s=100,
                marker="o",
                zorder=5,
                label=f"{label} ({mean_cut:.0f} cut, {mean_time:.1f}ms)"
            )

        ax.set_title(f"Graph: {g_name}", fontsize=11, weight="bold")
        ax.set_xlabel("Total Runtime (ms)", fontsize=10)
        ax.set_ylabel("Cut Weight (Edges Cut)", fontsize=10)
        ax.grid(True, linestyle=":", alpha=0.6)
        ax.legend(fontsize=8, loc="best")

        # Set sensible axis limits with padding
        if all_times and all_cuts:
            t_min, t_max = min(all_times), max(all_times)
            c_min, c_max = min(all_cuts), max(all_cuts)

            # If times span multiple orders of magnitude, use log scale
            if t_max / max(1e-4, t_min) > 20:
                ax.set_xscale("log")
            else:
                t_pad = max(1.0, (t_max - t_min) * 0.15)
                ax.set_xlim(max(0.0, t_min - t_pad), t_max + t_pad)

            c_pad = max(2.0, (c_max - c_min) * 0.15)
            ax.set_ylim(max(0.0, c_min - c_pad), c_max + c_pad)

    # Hide extra subplots
    for idx in range(num_graphs, rows * cols):
        r, c = divmod(idx, cols)
        axes[r][c].set_visible(False)

    plt.tight_layout()
    out_path = output_dir / "pareto_tradeoff.png"
    plt.savefig(out_path, dpi=300)
    plt.close()
    return out_path


def plot_coarsening_progression(
    records: list[dict[str, Any]],
    output_dir: Path,
    min_coarse: int = 100
) -> Path | None:
    """Plot 4: Coarsening contraction progression level-by-level (Sorted vs Random)."""

    paths_by_graph: dict[str, dict[str, list[int]]] = defaultdict(dict)

    for r in records:
        algo = r["algorithm"].upper()
        g_name = r["graph_name"]
        if algo in ["MY_SORTED", "MY_RANDOM"] and "coarsen_vertices" in r and r["coarsen_vertices"]:
            if algo not in paths_by_graph[g_name]:
                paths_by_graph[g_name][algo] = r["coarsen_vertices"]

    graphs = [g for g, algos in paths_by_graph.items() if len(algos) >= 2]
    if not graphs:
        graphs = [g for g, algos in paths_by_graph.items() if len(algos) >= 1]

    if not graphs:
        return None

    num_graphs = len(graphs)
    cols = min(3, num_graphs)
    rows = (num_graphs + cols - 1) // cols

    fig, axes = plt.subplots(rows, cols, figsize=(6.2 * cols, 4.8 * rows), squeeze=False)
    fig.suptitle(
        "Multilevel Graph Contraction: Sorted (Min-Degree) vs. Random Traversal\n"
        "(Visualizing Low-Degree Starvation and Premature Stalling)",
        fontsize=13,
        weight="bold"
    )

    for idx, g_name in enumerate(graphs):
        r, c = divmod(idx, cols)
        ax = axes[r][c]

        algo_data = paths_by_graph[g_name]

        # Draw Coarsest target threshold (100 vertices)
        ax.axhline(min_coarse, color="#777777", linestyle=":", linewidth=1.5, zorder=2)
        ax.text(
            0.2,
            min_coarse * 1.1,  # Относительный отступ (10% вверх по лог-шкале) вместо жестких 110
            f"Target coarse threshold (N={min_coarse})",
            fontsize=8,
            color="#555555",
            style="italic",
        )

        # Plot Sorted (Min-Degree)
        if "MY_SORTED" in algo_data:
            v_sorted = algo_data["MY_SORTED"]
            levels_sorted = list(range(len(v_sorted)))
            ax.plot(
                levels_sorted,
                v_sorted,
                marker="o",
                markersize=6,
                linewidth=2.2,
                color=ALGO_COLORS["MY_SORTED"],
                label=f"MY (Sorted): {len(v_sorted)-1} levels -> {v_sorted[-1]} vtx",
                zorder=4
            )
            ax.annotate(
                f" {v_sorted[-1]} vtx",
                (levels_sorted[-1], v_sorted[-1]),
                fontsize=8.5,
                weight="bold",
                color=ALGO_COLORS["MY_SORTED"],
                xytext=(4, -8),
                textcoords="offset points"
            )

        # Plot Random
        if "MY_RANDOM" in algo_data:
            v_random = algo_data["MY_RANDOM"]
            levels_random = list(range(len(v_random)))
            ax.plot(
                levels_random,
                v_random,
                marker="s",
                markersize=6,
                linewidth=2.2,
                linestyle="--",
                color=ALGO_COLORS["MY_RANDOM"],
                label=f"MY (Random): {len(v_random)-1} levels -> {v_random[-1]} vtx",
                zorder=3
            )
            ax.annotate(
                f" {v_random[-1]} vtx",
                (levels_random[-1], v_random[-1]),
                fontsize=8.5,
                weight="bold",
                color=ALGO_COLORS["MY_RANDOM"],
                xytext=(4, 5),
                textcoords="offset points"
            )

        ax.set_title(f"Graph: {g_name}", fontsize=11, weight="bold")
        ax.set_xlabel("Coarsening Step (Level)", fontsize=10)
        ax.set_ylabel("Vertices $|V_i|$ (Log Scale)", fontsize=10)
        ax.set_yscale("log")
        ax.grid(True, which="both", linestyle=":", alpha=0.5)
        ax.legend(fontsize=8.5, loc="upper right")

    for idx in range(num_graphs, rows * cols):
        r, c = divmod(idx, cols)
        axes[r][c].set_visible(False)

    plt.tight_layout()
    out_path = output_dir / "coarsening_progression.png"
    plt.savefig(out_path, dpi=300)
    plt.close()
    return out_path


def plot_imbalance_distribution(
    records: list[dict[str, Any]],
    output_dir: Path,
    balance_factor: float = 0.03
) -> Path | None:
    """Plot 5: Point cloud comparing Partition Imbalance (%) across algorithms."""
    target_pct = balance_factor * 100.0

    by_graph: dict[str, dict[str, list[float]]] = defaultdict(lambda: defaultdict(list))
    for r in records:
        algo = r["algorithm"].upper()
        by_graph[r["graph_name"]][algo].append(r["imbalance"] * 100.0)

    graphs = list(by_graph.keys())
    if not graphs:
        return None

    num_graphs = len(graphs)
    cols = min(3, num_graphs)
    rows = (num_graphs + cols - 1) // cols

    fig, axes = plt.subplots(rows, cols, figsize=(5.8 * cols, 4.8 * rows), squeeze=False)
    fig.suptitle(
        f"Partition Imbalance Comparison (ε) Across Random Seeds\n"
        f"(Lower is better; Target limit: ≤ {target_pct:.1f}%)",
        fontsize=13,
        weight="bold",
    )

    for idx, g_name in enumerate(graphs):
        r, c = divmod(idx, cols)
        ax = axes[r][c]

        algo_data = by_graph[g_name]
        algos_present = [a for a in ["MY_SORTED", "MY_RANDOM", "METIS"] if a in algo_data]

        all_vals = []
        for x_pos, algo in enumerate(algos_present):
            vals = algo_data[algo]
            all_vals.extend(vals)
            color = ALGO_COLORS.get(algo, "#555555")

            # Point cloud with horizontal jitter
            jitter = np.random.uniform(-0.12, 0.12, size=len(vals))
            ax.scatter(
                [x_pos + j for j in jitter],
                vals,
                color=color,
                edgecolors="black",
                linewidths=0.8,
                s=70,
                alpha=0.85,
                zorder=3,
                label=ALGO_LABELS.get(algo, algo) if idx == 0 else ""
            )

            # Draw solid bar for the mean
            mean_val = float(np.mean(vals))
            ax.hlines(mean_val, x_pos - 0.22, x_pos + 0.22, colors="black", linewidth=2.5, zorder=4)
            ax.text(
                x_pos + 0.25,
                mean_val,
                f"{mean_val:.2f}%",
                va="center",
                ha="left",
                fontsize=8.5,
                weight="bold",
                color="#111111",
                bbox=dict(boxstyle="round,pad=0.15", facecolor="white", edgecolor="none", alpha=0.8),
                zorder=5,
            )

        # 3% threshold line
        line_limit = ax.axhline(
            target_pct,
            color="#d9534f",
            linestyle="--",
            linewidth=1.5,
            alpha=0.85,
            zorder=2,
            label=f"Target Limit ({target_pct:.1f}%)" if idx == 0 else "",
        )

        ax.set_xticks(range(len(algos_present)))
        ax.set_xticklabels([ALGO_LABELS.get(a, a) for a in algos_present], fontsize=10, weight="bold")
        ax.set_title(f"Graph: {g_name}", fontsize=11, weight="bold", pad=8)
        ax.set_ylabel("Imbalance ε (%)", fontsize=10)
        ax.grid(axis="y", linestyle=":", alpha=0.6)

        # Set sensible Y limits
        max_y = max(all_vals) if all_vals else target_pct * 1.15
        ax.set_ylim(-0.2, max(target_pct * 1.33, max_y * 1.15))

    # Hide extra unused subplots
    for idx in range(num_graphs, rows * cols):
        r, c = divmod(idx, cols)
        axes[r][c].set_visible(False)

    fig.legend(loc="upper right", bbox_to_anchor=(0.99, 0.99), fontsize=9)
    plt.tight_layout(rect=[0, 0, 1, 0.92])

    plt.tight_layout()
    out_path = output_dir / "imbalance_distribution.png"
    plt.savefig(out_path, dpi=300)
    plt.close()
    return out_path
