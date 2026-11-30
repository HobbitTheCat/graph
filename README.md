 # Multilevel Graph Partitioning Engine & CUDA Force-Directed Visualizer

A high-performance C++20 and CUDA framework for multilevel graph bisection (matching and in several topologies outperforming METIS 5.1 in edge-cut quality), featuring real-time GPU-accelerated force-directed visualization and an automated Python benchmarking pipeline.

---

## Executive Summary

This project implements a multilevel graph partitioning pipeline based on the principles of Edmond Bichot & Patrick Siarry (*Graph Partitioning*). It is designed to evaluate algorithmic trade-offs across distinct graph topologies against the industry standard **METIS 5.1**.

### Key Engineering & Empirical Highlights

| Highlight | Empirical Result | Engineering Impact |
| :--- | :--- | :--- |
| **Cut Quality Parity & Domain Superiority** | **Up to 21% lower cut weight** than METIS on structural meshes (`fe_ocean`, `wing`) and **~5% lower** on complex networks (`CA-GrQc`). | Strict balance enforcement ($ \epsilon \le 3\% $) while discovering narrower natural graph bottlenecks. |
| **Topology Starvation Discovery** | Uncovered that uniform random matching degenerates on power-law graphs (**+108% hierarchy depth**, premature stalling at 1,090 nodes). | Resolved via **Min-Degree topological prioritization**, restoring $O(\log |V|)$ contraction. |
| **Memory Engineering** | Peak memory reduced from **16 GB to 55 MB** (**250× reduction**); refinement speedup of up to **33×**. | Refactored textbook Fiduccia-Mattheyses priority queues from $O(N \cdot \text{max\_gain})$ to compact intrusive lists $O(N + \text{max\_gain})$. |

# System Architecture

The project is structured into three subsystems:

```mermaid
flowchart LR
    subgraph Core ["Core Partitioning Engine (C++20)"]
        direction TB
        C["1. Coarsening<br/>(HEM: Min-Degree / Random)"] --> I["2. Initial
                  Partitioning"]
        I --> U["3. Uncoarsening & Refinement<br/>"]
        Obs["Zero-Cost Telemetry<br/>(NullObserver vs BenchmarkObserver)"] -.-> C
        Obs -.-> I
        Obs -.-> U
    end
    subgraph GPU ["GPGPU Visualizer (CUDA / OpenGL)"]
        direction TB
        Phys["Force-Directed Simulation<br/>(Shared Memory Kernel)"] --> Ren["OpenGL
        Interop Rendering<br/>(Centering Gravity & Damping)"]
    end
    subgraph Bench ["Testing Pipeline"]
        direction TB
        Py["scripts/main.py<br/>(Trial Orchestration)"] --> Plots["Target
        Figures<br/>(Coarsening, Cut, Imbalance, Pareto, Phases)"]
    end
    Core --> GPU
    Core --> Bench
```

### 1. Core Partitioning Engine (`src/partitioning/`)
* **Coarsening:** Heavy Edge Matching (HEM) supporting dual traversal policies:
  * `Min-Degree`: Ascending vertex degree priority. Essential for scale-free/social graphs to prevent hub-induced low-degree starvation.
  * `Random`: Uniform random permutation. Classic policy suited for regular meshes.
* **Initial Partitioning:** Greedy Graph Growing Partitioning (GGGP) operating on the coarsest graph ($N \le 100$) with pseudo-random source vertex seeding.
* **Refinement:** 2-way Fiduccia–Mattheyses (FM) local search utilizing compact bucket arrays with $O(N + \text{max\_gain})$ memory footprint and $O(1)$ updates.
* **Zero-Cost Telemetry:** Observer pattern implemented via C++ templates. `NullObserver` contains empty `inline` hooks completely elided by the compiler under `-O3`.`BenchmarkObserver` captures exact per-phase timings and contraction trajectories.

### 2. GPGPU Visualization Engine (`src/visual/`)
* **CUDA Force Layout:** Computes $N$-body attractive and repulsive forces on the GPU using CUDA shared memory tiles.
* **Physical Stability:** Implements velocity-based integration with distance softening ($\epsilon = 1.0$), global centering gravity ($F_{\text{grav}} = -\gamma \cdot \vec{p}$), and kinetic energy damping.
* **Real-time Rendering:** Direct CUDA-OpenGL buffer interoperability displaying partition coloring in real-time.

| My Implementation (Bisection) | METIS Baseline | My Implementation (4-WayPartitioning)|
| :---: | :---: | :---: |
| <img src="./img/MY_CA-Gr.png" width="280"> | <img src="./img/METIS_CA-Gr.png" width="280"> | <img src="./img/MY_4WayCA-Gr.png" width="280"> |

### 3. Automated Benchmark Pipeline (`scripts/`)
Python orchestration driver (`scripts/main.py`) executing batch trials across pseudo-random seeds against `libmetis`.
* Generates figures in `img/cmp/` analyzing cut quality, imbalance, runtime Pareto efficiency, and level-by-level contraction curves.

---

## Experimental Methodology

Benchmarks were conducted across 6 graphs from the **Stanford SNAP** collection and the **10th DIMACS Implementation Challenge**, capturing diverse topological structures:

| Graph Instance | Vertices $|V|$ | Edges $|E|$ | Topology Class & Domain |
| :--- | :---: | :---: | :--- |
| **`CA-GrQc`** | 4,158 | 26,844 | General Relativity Collaboration Network (Scale-free, high clustering) |
| **`p2p-Gnutella30`** | 36,646 | 88,303 | Gnutella Peer-to-Peer Topology (Scale-free, degree power-law) |
| **`delaunay_n15`** | 32,768 | 98,274 | 2D Delaunay Triangulation (Planar geometric mesh) |
| **`fe_ocean`** | 143,437 | 409,593 | Ocean Circulation Modeling (2D/3D FEM Triangular Mesh) |
| **`vsp_south31_slptsk`** | 35,000 | 88,273 | Vehicle Scheduling LP Constraint Matrix (Bipartite-like hypergraph structure) |
| **`wing`** | 62,032 | 242,525 | Aircraft Wing Structural Analysis (Irregular 3D FEM Mesh) |

**Experimental Protocol:**
* Multi-trial evaluation ($N = 20$ seeds per configuration).
* Imbalance tolerance: $\epsilon \le 0.03$ (max $3\%$ deviation from $50/50$ partition weight).
* Coarsening termination threshold: $|V_{\text{coarse}}| \le 100$ vertices or contraction reduction rate $< 5\%$.

---

## Empirical Evaluation & Scientific Insights

### RQ1: Impact of Traversal Order in Coarsening (Topology Starvation)

<p align="center">
  <img src="./img/cmp/coarsening_progression.png" width="850" alt="Coarsening Contraction Progression">
</p>

* **Observation:** On regular finite-element meshes (`fe_ocean`, `wing`, `delaunay_n15`), both `Min-Degree` and `Random` matching policies produce identical logarithmic contraction curves ($|V_{i+1}| \approx |V_i| / 2$). Conversely, on scale-free graphs (`p2p-Gnutella30`, `CA-GrQc`), `Random` traversal flattens prematurely and stalls.
* **Theoretical Explanation:** In scale-free networks, vertex degrees follow a power-law distribution $P(k) \sim k^{-\gamma}$. When high-degree hubs are matched early by random order, they consume the only available neighbors of adjacent degree-1 and degree-2 vertices (*low-degree starvation*). These orphaned vertices cannot form pairs and are carried over uncontracted as singletons.
* **Quantitative Impact:** On `p2p-Gnutella30`, `Random` takes **25 levels** and halts prematurely at **1,090 vertices**, whereas `Min-Degree` successfully contracts to **65 vertices in 12 levels**, guaranteeing optimal coarsest partitioning.

---

### RQ2: Edge-Cut Quality and Balance Constraint Satisfaction

<p align="center">
  <img src="./img/cmp/cut_distribution.png" width="850" alt="Edge Cut Distribution Across Seeds">
</p>
<p align="center">
  <img src="./img/cmp/imbalance_distribution.png" width="850" alt="Partition Imbalance Distribution">
</p>

* **Cut Quality:**
  * **Finite-Element Meshes:** On `fe_ocean` and `wing`, our solver consistently finds cuts that are **10% to 21% smaller** than METIS 5.1.
  * **Scale-Free Topologies:** On `CA-GrQc`, `Min-Degree` achieves a mean cut of **939.3**, outperforming METIS (**990.0**) by **5.1%** and showing narrow variance ($\sigma = 8.1$) compared to `Random` ($\sigma = 194.7$).
* **Constraint Compliance:** All runs strictly adhere to the $\epsilon \le 3.0\%$ imbalance ceiling.
* **The Pareto Balance Trade-off:** The imbalance distribution reveals that METIS enforces near-zero imbalance ($\epsilon \approx 0.0\dots 0.4\%$). Our solver permits partition weight to explore the authorized $2.5\dots 3.0\%$ margin, enabling Fiduccia-Mattheyses passes to cut across narrower natural bottlenecks.

---

### RQ3: Runtime Profiling and the Frontier Against METIS

<p align="center">
  <img src="./img/cmp/phase_breakdown.png" width="850" alt="Phase Runtime Breakdown">
</p>
<p align="center">
  <img src="./img/cmp/pareto_tradeoff.png" width="850" alt="Pareto Trade-off: Cut vs Runtime">
</p>

* **Phase Bottleneck:** Profiling demonstrates that **65% to 80% of total runtime** is consumed by the **Uncoarsening (FM Refinement)** phase, while Coarsening and Initial Partitioning execute in milliseconds.
* **Why METIS Is Faster (The Boundary Refinement Gap):**
  * **Boundary Kernighan-Lin (BKL):** METIS maintains priority queues containing *only boundary vertices* ($ED(v) > 0$, typically $2\dots 5\%$ of all nodes). Internal vertices are excluded. Our baseline FM examines all vertices ($100\%$), incurring unnecessary scan overhead.
  * **Early-Exit Aborts:** METIS terminates refinement passes early if no improvement is detected after 50 consecutive moves, whereas our standard pass checks all candidate transitions before rolling back.

---

## Memory Engineering: 16 GB $\rightarrow$ 55 MB Case Study

During scale testing on weighted graphs (`wing.mtx`, coarse levels), memory consumption exhibited severe spikes from 30 MB up to **16 GB RAM** per pass.

```cpp
// BEFORE: Naive Nested DLL Structure
struct DLL {
    std::vector<int> prev, next; // Allocated N ints inside EVERY bucket
    int head;
    void init(int n) { prev.assign(n, -1); next.assign(n, -1); head = -1; }
};
struct BucketArray {
    std::vector<DLL> buckets; // Size: 2 * max_gain + 1
};
```

* **The Cause:** When super-vertices merge during coarsening, edge weights accumulate, driving `max_gain` to $30,000\dots 50,000$. With $N = 62,000$, allocating $(2 \cdot \text{max\_gain} + 1) \times 2 \times N \times 4\text{ bytes}$ requested **~29.7 GB of dynamic memory** on every single FM pass.
* **The Solution:** Since each vertex belongs to at most one bucket at any given time, `prev` and `next` arrays are globally shared ($O(N)$), while buckets are reduced to flat head pointers ($O(\text{max\_gain})$):

```cpp
// AFTER: Compact Intrusive Bucket Structure
struct BucketArray {
    int max_gain, best;
    std::vector<int> head; // Size: 2 * max_gain + 1 (head pointers only)
    std::vector<int> prev; // Size: N (shared across buckets)
    std::vector<int> next; // Size: N (shared across buckets)
    // All insertions, deletions, and updates remain O(1)
};
```

* **Result:** Memory complexity dropped from $O(N \cdot \text{max\_gain})$ to $O(N + \text{max\_gain})$. Peak RSS dropped from **16 GB to 55 MB (250× reduction)**, improving uncoarsening throughput by **up to 33×**.

---

## Build & Reproducibility

### Prerequisites
* **C++ Compiler:** `g++` (supporting C++20).
* **CUDA Toolkit:** `nvcc` and `libcudart` (tested on compute architecture `sm_86`).
* **Libraries:** `libmetis-dev`, `libglew-dev`, `libglfw3-dev`, `libgl1-mesa-dev`.
* **Python Environment:** Python 3 with `matplotlib` and `numpy`.

### Compilation

```bash
# Clone the repository
git clone https://github.com/your-username/Project_Graph.git
cd Project_Graph

# Compile the application
make clean && make -j$(nproc)
```

### Running the Partitioning CLI

```bash
# Run single partition trial on any graph (.mtx, .txt, .col)
./partition graph/SNAP/CA-GrQc.txt -a my_sorted -r 42

# Compare all algorithms with custom parameters
./partition graph/DIMACS10th_Challenge/delaunay_n15.mtx -a all -m 10 -b 0.03 -v 100 -r 42
```

### Automated Benchmark Suite

To run the multi-seed evaluation across all 6 benchmark instances and regenerate the figures:

```bash
python3 scripts/main.py
```
Generated figures are saved directly to `img/cmp/` and `target/`.

---

## Future Work & Research Roadmap

1. **Boundary FM (BKL) Adaptation:** Transitioning the priority queue to maintain solely boundary vertices ($ED(v) > 0$) with active boundary tracking, closing the runtime gap with METIS.
2. **Early-Exit FM Stopping:** Implementing a windowed non-improvement abort horizon ($k = 50$) to avoid non-productive vertex scans.
3. **GPU-Accelerated Refinement:** Offloading gain calculations and parallel independent-set vertex moves to CUDA kernels.
4. **Direct $K$-Way Refinement:** Generalizing the current 2-way bisection to simultaneous direct $k$-way optimization without recursive bisection artifacts.

---

## References

* Bichot, E., & Siarry, P. (Eds.). (2013). *Graph Partitioning*. John Wiley & Sons.
* Karypis, G., & Kumar, V. (1998). *A Fast and High Quality Multilevel Scheme for Partitioning Irregular Graphs*. SIAM Journal on Scientific Computing, 20(1), 359-392.
* Fiduccia, C. M., & Mattheyses, R. M. (1982). *A Linear-Time Heuristic for Improving Network Partitions*. In 19th Design Automation Conference (pp. 175-181).
* Bader, D. A., et al. (2012). *10th DIMACS Implementation Challenge: Graph Partitioning and Graph Clustering*.
* Leskovec, J., & Krevl, A. (2014). *SNAP Datasets: Stanford Large Network Dataset Collection*.
