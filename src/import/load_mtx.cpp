#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Graph.h"
#include "import/load_dimacs.h"

Graph load_mtx(const std::string &filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + filePath);
    }

    std::string line;
    bool is_symmetric = false;

    if (std::getline(file, line)) {
        std::transform(line.begin(), line.end(), line.begin(), ::tolower);
        if (line.find("symmetric") != std::string::npos) {
            is_symmetric = true;
        }
    }

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '%') continue;
        break;
    }

    std::istringstream dim_stream(line);
    int num_rows = 0, num_cols = 0;
    long long num_entries = 0;
    if (!(dim_stream >> num_rows >> num_cols >> num_entries)) {
        throw std::runtime_error("Invalid MatrixMarket size line in: " + filePath);
    }

    int V = num_rows;
    std::vector<std::vector<std::pair<int, int>>> adj(V);

    int u, v;
    double weight_val = 1.0;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '%') continue;
        std::istringstream edge_stream(line);
        if (!(edge_stream >> u >> v)) continue;

        u -= 1;
        v -= 1;

        if (u < 0 || u >= V || v < 0 || v >= V) continue;
        if (u == v) continue;

        int w = 1;
        if (edge_stream >> weight_val)
            w = std::max(1, static_cast<int>(std::round(weight_val)));

        adj[u].push_back({v, w});
        if (is_symmetric)
            adj[v].push_back({u, w});
    }

    int actual_e = 0;
    for (int i = 0; i < V; ++i) actual_e += adj[i].size();

    Graph g(V, actual_e);
    g.vertex_weights.assign(V, 1);
    g.edge_weights.resize(actual_e);

    int current_offset = 0;
    for (int i = 0; i < V; ++i) {
        g.offsets[i] = current_offset;
        std::sort(adj[i].begin(), adj[i].end());
        for (const auto& [neighbor, weight] : adj[i]) {
            g.edges[current_offset] = neighbor;
            g.edge_weights[current_offset] = weight;
            current_offset++;
        }
    }
    g.offsets[V] = current_offset;
    return g;
}