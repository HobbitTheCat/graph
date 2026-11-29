#include <iostream>
#include <cstdio>
#include <vector>

#include "Graph.h"
#include "visual/visualisation.h"
#include "import/load_dimacs.h"

#include "partitioning/coarsening.h"
#include "partitioning/multilevel_partition.h"
#include "partitioning/metis_adapter.h"
#include "statistics/export.h"

int main() {
    setenv("__NV_PRIME_RENDER_OFFLOAD", "1", 1);
    setenv("__GLX_VENDOR_LIBRARY_NAME", "nvidia", 1);

    Graph hGraph;
    try {
        hGraph = load_txt("graph/SNAP/p2p-Gnutella30.txt");
        // hGraph = load_txt("graph/graph.txt");
        // hGraph = load_dimacs("jean.col");
        std::cout << "Vertices: " << hGraph.num_vertices << ", Edges: " << hGraph.edges.size() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }

    Graph graph;
    clean_disconnected_parts(hGraph, graph);

    std::vector<int> parts;
    std::vector<int> parts_2;

    PartitionConfig config{.max_passes = 10, .balance_factor = 0.03, .random_seed = 42};
    BenchmarkObserver obs;
    multilevel_partition(graph, parts, config, obs);
    obs.print_summary();

    MetisConfig m_cfg{.num_parts = 2, .balance_factor = 0.03, .seed = 42};
    MetisResult m_res = run_metis(graph, parts_2, m_cfg);
    std::cout << "METIS: Cut: " << m_res.cut_weight 
              << ", Imbalance: " << m_res.quality.imbalance * 100.0 
              << "%, Time: " << m_res.time_total_ms << " ms\n";

    runVisualisation(graph, parts_2);

    return 0;
}

void k_way_test() {
    Graph hGraph;
    try {
        hGraph = load_txt("graph/CA-GrQc.txt");
        // hGraph = load_dimacs("jean.col");
        std::cout << "Vertices: " << hGraph.num_vertices << ", Edges: " << hGraph.edges.size() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }

    Graph graph;
    clean_disconnected_parts(hGraph, graph);

    std::vector<int> parts(graph.num_vertices, -1);
    std::vector<int> parts_2;
    std::vector<int> current_nodes(graph.num_vertices);
    for (int i = 0; i < graph.num_vertices; ++i) current_nodes[i] = i;
    kway_partition(graph, current_nodes, 4, 0, parts);

    MetisConfig m4_cfg{.num_parts = 4, .balance_factor = 0.03, .seed = 42};
    run_metis(graph, parts_2, m4_cfg);

    runVisualisation(graph, parts);
}
