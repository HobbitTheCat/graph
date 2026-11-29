#pragma once

#include <vector>

#include "Graph.h"

struct PartitionQuality {
    long long cut_weight = 0;
    double imbalance = 0.0;

    std::vector<long long> part_weights;
    long long total_vertex_weight = 0;
};

PartitionQuality evaluate_partition(const Graph& graph, const std::vector<int>& partition, int num_parts = 2);
long long compute_cut(const Graph& graph, const std::vector<int>& partition);