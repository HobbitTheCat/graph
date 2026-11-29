#include <metis.h>
#include <chrono>
#include <cmath>
#include <stdexcept>

#include "partitioning/metis_adapter.h"

MetisResult run_metis(const Graph& graph, std::vector<int>& partition, const MetisConfig& config) {
    if (graph.num_vertices == 0) return {};

    partition.assign(graph.num_vertices, 0);

    idx_t nvtxs = static_cast<idx_t>(graph.num_vertices);
    idx_t ncon = 1;
    idx_t nparts = static_cast<idx_t>(config.num_parts);
    idx_t objval = 0;

    idx_t options[METIS_NOPTIONS];
    METIS_SetDefaultOptions(options);

    // METIS ufactor: 1 unit = 0.1% = 0.001. So 0.03 (3%) -> 30
    options[METIS_OPTION_UFACTOR] = static_cast<idx_t>(std::max(1.0, std::round(config.balance_factor * 1000.0)));
    options[METIS_OPTION_SEED] = static_cast<idx_t>(config.seed);
    options[METIS_OPTION_NITER] = static_cast<idx_t>(config.niter);

    auto t0 = std::chrono::high_resolution_clock::now();

    int status = METIS_PartGraphKway(
        &nvtxs,
        &ncon,
        const_cast<idx_t*>(reinterpret_cast<const idx_t*>(graph.offsets.data())),
        const_cast<idx_t*>(reinterpret_cast<const idx_t*>(graph.edges.data())),
        graph.vertex_weights.empty() ? NULL : const_cast<idx_t*>(reinterpret_cast<const idx_t*>(graph.vertex_weights.data())),
        NULL,
        graph.edge_weights.empty() ? NULL : const_cast<idx_t*>(reinterpret_cast<const idx_t*>(graph.edge_weights.data())),
        &nparts,
        NULL,
        NULL,
        options,
        &objval,
        reinterpret_cast<idx_t*>(partition.data())
    );

    auto t1 = std::chrono::high_resolution_clock::now();

    if (status != METIS_OK) {
        throw std::runtime_error("METIS partitioning failed with error code: " + std::to_string(status));
    }

    MetisResult result;
    result.time_total_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    result.cut_weight = objval;
    result.quality = evaluate_partition(graph, partition, config.num_parts);

    return result;
}
