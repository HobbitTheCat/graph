#pragma once

#include <vector>

#include "Graph.h"
#include "statistics/compute.h"

struct MetisConfig {
    int num_parts = 2;
    double balance_factor = 0.03; // e.g., 0.03 = 3%
    unsigned int seed = 42;
    int niter = 10;
};

struct MetisResult {
    PartitionQuality quality;
    double time_total_ms = 0.0;
    long long cut_weight = 0;
};

MetisResult run_metis(const Graph& graph, std::vector<int>& partition, const MetisConfig& config = {});
