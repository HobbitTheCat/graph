from pathlib import Path
from random import randint

from partition import run_suite
from plots import (
    plot_cut_distribution,
    plot_pareto,
    plot_phase_breakdown,
    plot_coarsening_progression,
    plot_imbalance_distribution,
)

# ==============================================================================
# CONFIGURATION
# ==============================================================================
ROOT_DIR = Path(__file__).resolve().parent.parent

# Graphs to test (must have > 100 vertices to exercise multilevel coarsening)
GRAPHS = [
    ROOT_DIR / "graph/SNAP/CA-GrQc.txt",
    ROOT_DIR / "graph/SNAP/p2p-Gnutella30.txt",

    ROOT_DIR / "graph/DIMACS10th_Challenge/delaunay_n15.mtx",
    ROOT_DIR / "graph/DIMACS10th_Challenge/fe_ocean.mtx",
    ROOT_DIR / "graph/DIMACS10th_Challenge/vsp_south31_slptsk.mtx",
    ROOT_DIR / "graph/DIMACS10th_Challenge/wing.mtx",
]

ALGORITHMS = ["my_sorted", "my_random", "metis"]
# SEEDS = [1340, 595, 1405, 1156, 1421, 598, 360, 1963, 1119, 755]  # Random seeds for evaluation
SEEDS = [1927, 1688, 1493, 215, 1253, 453, 529, 1356, 1486, 1818, 291, 628, 1469, 875, 1531, 1917, 1922, 1645, 971, 1013, 1513, 1752, 1385, 143, 1326]
OUTPUT_DIR = ROOT_DIR / "img/cmp"


def main() -> None:
    partition_bin = ROOT_DIR / "partition"
    if not partition_bin.exists():
        partition_bin = ROOT_DIR / "build" / "app_partition_test"

    if not partition_bin.exists():
        raise FileNotFoundError(
            f"Binary {partition_bin} not found. Please compile with 'make build/app_partition_test'."
        )

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

    print("=================================================================")
    print("           GRAPH PARTITIONING VISUAL BENCHMARK")
    print("=================================================================")
    print(f"Graphs:      {[g.name for g in GRAPHS]}")
    print(f"Algorithms:  {ALGORITHMS}")
    print(f"Seeds:       {SEEDS}")
    print(f"Output dir:  {OUTPUT_DIR}")
    print("=================================================================")

    # 1. Run partition tests
    print("[1/2] Running benchmark trials...")
    records = run_suite(
        partition_bin=str(partition_bin),
        graph_files=[str(g) for g in GRAPHS],
        algorithms=ALGORITHMS,
        seeds=SEEDS,
    )
    print(f"      Completed {len(records)} runs.")

    # 2. Generate plots
    print("[2/2] Generating visual plots in target/...")
    p1 = plot_cut_distribution(records, OUTPUT_DIR)
    p2 = plot_phase_breakdown(records, OUTPUT_DIR)
    p3 = plot_pareto(records, OUTPUT_DIR)
    p4 = plot_coarsening_progression(records, OUTPUT_DIR)
    p5 = plot_imbalance_distribution(records, OUTPUT_DIR)

    print("\nDone! Generated plots:")
    if p1:
        print(f"  -> {p1}")
    if p2:
        print(f"  -> {p2}")
    if p3:
        print(f"  -> {p3}")
    if p4:
        print(f"  -> {p4}")
    if p5:
        print(f"  -> {p5}")
    print("=================================================================")


if __name__ == "__main__":
    main()
