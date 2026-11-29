#include <algorithm>

#include "statistics/compute.h"

PartitionQuality evaluate_partition(const Graph &graph, const std::vector<int> &partition, int num_parts) {
    PartitionQuality result;
    result.part_weights.assign(num_parts, 0);

    for (int u = 0; u < graph.num_vertices; ++u) {
        int part_u = partition[u];
        long long vw = graph.vertex_weights.empty() ? 1 : graph.vertex_weights[u];

        if (part_u >= 0 && part_u < num_parts) result.part_weights[part_u] += vw;
        result.total_vertex_weight += vw;

        for (int i = graph.offsets[u]; i < graph.offsets[u + 1]; ++i) {
            int v = graph.edges[i];
            int part_v = partition[v];

            if (part_u != part_v)
                result.cut_weight += (!graph.edge_weights.empty()) ? graph.edge_weights[i] : 1;
        }
    }

    result.cut_weight /= 2;

    if (result.total_vertex_weight > 0 && num_parts > 0) {
        double target_weight = static_cast<double>(result.total_vertex_weight) / num_parts;
        long long max_part = *std::max_element(result.part_weights.begin(), result.part_weights.end());
        result.imbalance = (max_part / target_weight) - 1.0;
        if (result.imbalance < 0.0) result.imbalance = 0.0;
    }

    return result;
}

long long compute_cut(const Graph &graph, const std::vector<int> &partition) {
    long long cut = 0;
    for (int u = 0; u < graph.num_vertices; ++u) {
        int part_u = partition[u];
        for (int i = graph.offsets[u]; i < graph.offsets[u + 1]; ++i) {
            if (part_u != partition[graph.edges[i]])
                cut += (!graph.edge_weights.empty()) ? graph.edge_weights[i] : 1;
        }
    }

    return cut / 2;
}