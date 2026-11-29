#ifndef PROJECT_GRAPH_MULTILEVEL_PARTITION_H
#define PROJECT_GRAPH_MULTILEVEL_PARTITION_H

#include "Graph.h"
#include "statistics/observer.h"

struct PartitionConfig {
    int max_passes = 10;
    double balance_factor = 0.03;
    int min_coarse_vertices = 100;
    unsigned int random_seed = 42;
    bool randomize_matching = false;
};

template<typename Observer = NullObserver>
void multilevel_partition(
    Graph& G,
    std::vector<int>& partition,
    const PartitionConfig& config = {},
    Observer&& obs = {}
);

void kway_partition(const Graph& g, std::vector<int> current_nodes, int num_parts, int part_offset,
                         std::vector<int>& final_parts);

void two_way_partition(const Graph& G, std::vector<int>& part, unsigned int seed = 42);
void two_way_refinement(const Graph& G, std::vector<int>& part, int max_passes = 10, double balance_factor = 0.1f);

void bridge_islands(const Graph& G, std::vector<int>& partition, int num_parts);

#endif //PROJECT_GRAPH_MULTILEVEL_PARTITION_H
