#pragma once

#include <string>
#include <vector>

#include "statistics/observer.h"

struct BenchmarkRecord {
    std::string graph_name;             // GraphPath
    std::string algorithm;              // Name of chosen algorithm
    int num_vertices = 0;               // Number of vertices
    int num_edges = 0;                  // Number of edges
    unsigned int seed = 0;              // Random seed that was used
    
    long long cut_weight = 0;           // Obtained cut weight
    double imbalance = 0.0;             // Obtained imbalance
    
    double time_total_ms = 0.0;         // Total time
    double time_coarsening_ms = 0.0;    // Time for coarsening
    double time_initial_ms = 0.0;       // Time for first level partition
    double time_uncoarsening_ms = 0.0;  // Time for uncoarsening

    std::vector<int> coarsen_vertices;  // Number of vertices at each coarsening level [V0, V1, ...]
};

struct SeriesSummary {
    std::string graph_name;             // GraphPath
    std::string algorithm;              // Name of chosen algorithm
    int num_runs = 0;                   // Number of runs

    long long cut_min = 0;              // Minimal cut weight
    double cut_mean = 0.0;              // Mean cut weight
    double cut_std = 0.0;               // Standart deviation of cut weight

    double imbalance_min = 0.0;         // Minimal imbalance
    double imbalance_mean = 0.0;        // Mean imbalance
    double imbalance_std = 0.0;         // Standart deviation of imbalance

    double time_total_mean = 0.0;       // Mean total time
    double time_coarsen_mean = 0.0;     // Mean time for coarsening step
    double time_init_mean = 0.0;        // Mean time for first level partition
    double time_uncoarsen_mean = 0.0;   // Mean time for uncoarsening step
};

void append_record_to_csv(const std::string& csv_path, const BenchmarkRecord& record);
void append_summary_to_csv(const std::string& csv_path, const SeriesSummary& summary);

void export_levels_to_csv(
    const std::string& csv_path,
    const std::string& graph_name,
    const std::string& algo_name,
    unsigned int seed,
    const std::vector<UncoarsenLevelStats>& levels
);

SeriesSummary compute_series_summary(const std::vector<BenchmarkRecord>& records);

BenchmarkRecord make_benchmark_record(
    const BenchmarkObserver& obs,
    const std::string& graph_name,
    int num_vertices,
    int num_edges,
    unsigned int seed,
    const std::string& algo
);
