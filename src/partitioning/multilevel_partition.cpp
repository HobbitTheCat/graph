#include <vector>

#include "Graph.h"
#include "partitioning/coarsening.h"
#include "partitioning/multilevel_partition.h"
#include "statistics/observer.h"


std::vector<int> project_partition(int num_vertices, const std::vector<int>& coarse_partition, const std::vector<int>& cmap) {
    std::vector<int> fine_partition(num_vertices);
    for (int v = 0; v < num_vertices; v++) {
        int super_v = cmap[v];
        fine_partition[v] = coarse_partition[super_v];
    }
    return fine_partition;
}

bool stop_condition(const Graph& current_G, int prev_vertices, int k, int min_coarse_vertices = 100) {
    if (current_G.num_vertices <= min_coarse_vertices) return true;
    if (current_G.num_vertices <= 20 * k) return true;
    if (prev_vertices > 0) {
        double reduction_rate = static_cast<double>(current_G.num_vertices) / prev_vertices;
        if (reduction_rate > 0.95) return true;
    }
    return false;
}

template <typename Observer>
void multilevel_partition(
    Graph& G, 
    std::vector<int>& partition,
    const PartitionConfig& config,
    Observer&& obs
) {
    obs.on_start(G);
    
    std::vector<CoarseLevel> hierarchy;
    Graph* current_G = &G;
    int prev_vertices = -1;

    // Coarsening
    while (!stop_condition(*current_G, prev_vertices, 2, config.min_coarse_vertices)) {
        obs.on_coarsen_step_start();
        
        prev_vertices = current_G->num_vertices;
        CoarseLevel level;

        coarse_step(*current_G, level, config.random_seed + static_cast<unsigned int>(hierarchy.size()), config.randomize_matching);
        hierarchy.push_back(std::move(level));
        current_G = &hierarchy.back().graph;

        obs.on_coarsen_step_end((int)hierarchy.size(), *current_G);
    }

    // Initial partitioning
    obs.on_initial_partition_start();
    
    int num_vertices = current_G->num_vertices;
    partition.resize(num_vertices, 0);
    two_way_partition(*current_G, partition, config.random_seed);
    two_way_refinement(*current_G, partition, config.max_passes, config.balance_factor);

    obs.on_initial_partition_end(*current_G, partition);

    // Uncoarsening & Refinement
    for (int i = (int)hierarchy.size() - 1; i >= 0; i--) {
        const Graph& fine_G = (i == 0) ? G : hierarchy[i - 1].graph;
        const std::vector<int>& cmap = hierarchy[i].cmap;

        std::vector<int> next_partition = project_partition(fine_G.num_vertices, partition, cmap);

        obs.on_uncoarsen_step_start(i, fine_G, next_partition);
        two_way_refinement(fine_G, next_partition, config.max_passes, config.balance_factor);
        obs.on_uncoarsen_step_end(i, fine_G, next_partition);
        
        partition = std::move(next_partition);
    }

    bridge_islands(G, partition, 2);

    obs.on_finish(G, partition);
}

template void multilevel_partition<NullObserver>(Graph &G, std::vector<int> &partition, const PartitionConfig& config, NullObserver&& obs);
// template void multilevel_partition<BenchmarkObserver>(Graph &G, std::vector<int> &partition, const PartitionConfig& config, BenchmarkObserver&& obs);
template void multilevel_partition<BenchmarkObserver&>(Graph &G, std::vector<int> &partition, const PartitionConfig& config, BenchmarkObserver& obs);