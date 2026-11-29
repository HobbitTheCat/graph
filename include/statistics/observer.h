#pragma once

#include <chrono>
#include <vector>
#include <iostream>
#include <iomanip>

#include "Graph.h"
#include "statistics/compute.h"

struct CoarsenLevelStats {
    int level = 0;
    int vertices = 0;
    int edges = 0;
    double duration_ms = 0.0;
};

struct UncoarsenLevelStats {
    int level = 0;
    int vertices = 0;
    int edges = 0;
    PartitionQuality quality_projected;
    PartitionQuality quality_refined;
    double duration_ms = 0.0;
};

struct NullObserver {
    inline void on_start(const Graph&) {}
    inline void on_coarsen_step_start() {}
    inline void on_coarsen_step_end(int, const Graph&) {}
    inline void on_initial_partition_start() {}
    inline void on_initial_partition_end(const Graph&, const std::vector<int>&) {}
    inline void on_uncoarsen_step_start(int, const Graph&, const std::vector<int>&) {}
    inline void on_uncoarsen_step_end(int, const Graph&, const std::vector<int>&) {}
    inline void on_finish(const Graph&, const std::vector<int>&) {}
};

struct BenchmarkObserver {
    std::chrono::high_resolution_clock::time_point total_start;
    std::chrono::high_resolution_clock::time_point step_start;

    double time_coarsening_ms = 0.0;
    double time_initial_ms = 0.0;
    double time_uncoarsening_ms = 0.0;
    double time_total_ms = 0.0;

    std::vector<CoarsenLevelStats> coarsen_levels;
    PartitionQuality initial_quality;
    std::vector<UncoarsenLevelStats> uncoarsen_levels;
    PartitionQuality final_quality;

    UncoarsenLevelStats current_uncoarsen;

    void on_start(const Graph& G) {
        total_start = std::chrono::high_resolution_clock::now();
        coarsen_levels.clear();
        uncoarsen_levels.clear();
        time_coarsening_ms = 0.0;
        time_initial_ms = 0.0;
        time_uncoarsening_ms = 0.0;
        time_total_ms = 0.0;
        coarsen_levels.push_back({0, G.num_vertices, (int)(G.edges.size() / 2), 0.0});
    }

    void on_coarsen_step_start() {
        step_start = std::chrono::high_resolution_clock::now();
    }

    void on_coarsen_step_end(int level, const Graph& coarse_G) {
        auto now = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(now - step_start).count();
        time_coarsening_ms += ms;
        coarsen_levels.push_back({level, coarse_G.num_vertices, (int)coarse_G.edges.size(), ms});
    }

    void on_initial_partition_start() {
        step_start = std::chrono::high_resolution_clock::now();
    }

    void on_initial_partition_end(const Graph& coarsest_G, const std::vector<int>& partition) {
        auto now = std::chrono::high_resolution_clock::now();
        time_initial_ms = std::chrono::duration<double, std::milli>(now - step_start).count();
        initial_quality = evaluate_partition(coarsest_G, partition, 2);
    }

    void on_uncoarsen_step_start(int level, const Graph& fine_G, const std::vector<int>& projected_partition) {
        step_start = std::chrono::high_resolution_clock::now();
        current_uncoarsen = UncoarsenLevelStats{};
        current_uncoarsen.level = level;
        current_uncoarsen.vertices = fine_G.num_vertices;
        current_uncoarsen.edges = (int)fine_G.edges.size();
        current_uncoarsen.quality_projected = evaluate_partition(fine_G, projected_partition, 2);
    }

    void on_uncoarsen_step_end(int, const Graph& fine_G, const std::vector<int>& refined_partition) {
        auto now = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(now - step_start).count();
        time_uncoarsening_ms += ms;
        current_uncoarsen.duration_ms = ms;
        current_uncoarsen.quality_refined = evaluate_partition(fine_G, refined_partition, 2);
        uncoarsen_levels.push_back(current_uncoarsen);
    }

    void on_finish(const Graph& G, const std::vector<int>& partition) {
        auto now = std::chrono::high_resolution_clock::now();
        time_total_ms = std::chrono::duration<double, std::milli>(now - total_start).count();
        final_quality = evaluate_partition(G, partition, 2);
    }

    void print_summary() const {
        std::cout << "\n================ MULTILEVEL PARTITION REPORT ================\n";
        std::cout << "Final Cut Weight: " << final_quality.cut_weight 
                  << " | Imbalance: " << std::fixed << std::setprecision(4) << final_quality.imbalance * 100.0 << "%\n";
        std::cout << "Times (ms): Coarsening: " << time_coarsening_ms 
                  << " | Initial: " << time_initial_ms 
                  << " | Uncoarsening: " << time_uncoarsening_ms 
                  << " | Total: " << time_total_ms << " ms\n\n";

        std::cout << "--- Coarsening Progression ---\n";
        for (const auto& l : coarsen_levels) {
            std::cout << "  Level " << l.level << ": " << l.vertices << " vertices, " 
                      << l.edges << " edges (" << l.duration_ms << " ms)\n";
        }

        std::cout << "\n--- Uncoarsening & Refinement Progression ---\n";
        for (const auto& l : uncoarsen_levels) {
            std::cout << "  Level " << l.level << " (" << l.vertices << " vtx): Cut " 
                      << l.quality_projected.cut_weight << " -> " << l.quality_refined.cut_weight
                      << " | Imbalance: " << l.quality_projected.imbalance * 100.0 << "% -> "
                      << l.quality_refined.imbalance * 100.0 << "% (" << l.duration_ms << " ms)\n";
        }
        std::cout << "=============================================================\n\n";
    }
};