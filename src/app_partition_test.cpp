#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <sstream>

#include "Graph.h"
#include "import/load_dimacs.h"
#include "partitioning/multilevel_partition.h"
#include "partitioning/metis_adapter.h"
#include "statistics/export.h"
#include "statistics/observer.h"

namespace fs = std::filesystem;

struct CliOptions {
    std::string input_path;
    std::string output_csv;
    std::string levels_csv;
    std::string algorithm = "my_sorted"; // my_sorted, my_random, metis, all
    int max_passes = 10;
    double balance_factor = 0.03;
    int min_coarse_vertices = 100;
    unsigned int random_seed = 42;
    int num_parts = 2;
    bool quiet = false;
    bool json_output = false;
};

void print_usage(const char* prog_name) {
    std::cout << "Usage:\n"
              << "  " << prog_name << " <file_path> [options]\n\n"
              << "Positional arguments:\n"
              << "  file_path                     Path to graph file (.mtx, .txt, .col, .dimacs)\n\n"
              << "Options:\n"
              << "  -o, --output <path>           CSV file path to append benchmark record\n"
              << "  -a, --algorithm <algo>        Algorithm: my_sorted (default), my_random, metis, all\n"
              << "  -m, --max-passes <int>        Max refinement passes (default: 10)\n"
              << "  -b, --balance-factor <float>  Allowed imbalance factor (default: 0.03)\n"
              << "  -v, --min-coarse <int>        Stop coarsening when vertices <= N (default: 100)\n"
              << "  -r, --seed <int>              Random seed (default: 42)\n"
              << "  -k, --num-parts <int>         Number of partitions for k-way/METIS (default: 2)\n"
              << "  -l, --levels <path>           CSV file path to export level-by-level uncoarsening stats\n"
              << "  -q, --quiet                   Suppress verbose progress prints\n"
              << "      --json                    Output final metrics in JSON format to stdout\n"
              << "  -h, --help                    Show this help message\n\n"
              << "Examples:\n"
              << "  " << prog_name << " graph/SNAP/p2p-Gnutella30.txt -o results.csv -a my_sorted\n"
              << "  " << prog_name << " graph/DIMACS10th_Challenge/chesapeake_dimacs.mtx -a all -r 100\n";
}

bool parse_args(int argc, char* argv[], CliOptions& opt) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            exit(0);
        } else if (arg == "-o" || arg == "--output") {
            if (++i >= argc) { std::cerr << "Error: Missing argument for " << arg << "\n"; return false; }
            opt.output_csv = argv[i];
        } else if (arg == "-a" || arg == "--algorithm") {
            if (++i >= argc) { std::cerr << "Error: Missing argument for " << arg << "\n"; return false; }
            opt.algorithm = argv[i];
            std::transform(opt.algorithm.begin(), opt.algorithm.end(), opt.algorithm.begin(), ::tolower);
        } else if (arg == "-m" || arg == "--max-passes") {
            if (++i >= argc) { std::cerr << "Error: Missing argument for " << arg << "\n"; return false; }
            opt.max_passes = std::stoi(argv[i]);
        } else if (arg == "-b" || arg == "--balance-factor") {
            if (++i >= argc) { std::cerr << "Error: Missing argument for " << arg << "\n"; return false; }
            opt.balance_factor = std::stod(argv[i]);
        } else if (arg == "-v" || arg == "--min-coarse" || arg == "--min-coarse-vertices") {
            if (++i >= argc) { std::cerr << "Error: Missing argument for " << arg << "\n"; return false; }
            opt.min_coarse_vertices = std::stoi(argv[i]);
        } else if (arg == "-r" || arg == "--seed" || arg == "--random-seed") {
            if (++i >= argc) { std::cerr << "Error: Missing argument for " << arg << "\n"; return false; }
            opt.random_seed = static_cast<unsigned int>(std::stoul(argv[i]));
        } else if (arg == "-k" || arg == "--num-parts") {
            if (++i >= argc) { std::cerr << "Error: Missing argument for " << arg << "\n"; return false; }
            opt.num_parts = std::stoi(argv[i]);
        } else if (arg == "-l" || arg == "--levels") {
            if (++i >= argc) { std::cerr << "Error: Missing argument for " << arg << "\n"; return false; }
            opt.levels_csv = argv[i];
        } else if (arg == "-q" || arg == "--quiet") {
            opt.quiet = true;
        } else if (arg == "--json") {
            opt.json_output = true;
        } else if (!arg.empty() && arg[0] != '-') {
            if (opt.input_path.empty()) {
                opt.input_path = arg;
            } else {
                std::cerr << "Error: Unexpected additional positional argument: " << arg << "\n";
                return false;
            }
        } else {
            std::cerr << "Error: Unknown argument: " << arg << "\n";
            return false;
        }
    }

    if (opt.input_path.empty()) {
        std::cerr << "Error: No input graph file specified.\n\n";
        print_usage(argv[0]);
        return false;
    }

    if (opt.algorithm != "my_sorted" && opt.algorithm != "my_random" && 
        opt.algorithm != "metis" && opt.algorithm != "all") {
        std::cerr << "Error: Unknown algorithm '" << opt.algorithm 
                  << "'. Valid options are: my_sorted, my_random, metis, all\n";
        return false;
    }

    if (opt.max_passes <= 0 || opt.balance_factor < 0.0 || opt.min_coarse_vertices < 2 || opt.num_parts < 2) {
        std::cerr << "Error: Invalid numerical parameters. Check max-passes > 0, balance >= 0, min-coarse >= 2, num-parts >= 2\n";
        return false;
    }

    return true;
}

Graph load_graph_auto(const std::string& path) {
    fs::path p(path);
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == ".mtx") {
        return load_mtx(path);
    } else if (ext == ".col" || ext == ".dimacs") {
        return load_dimacs(path);
    } else {
        return load_txt(path);
    }
}

std::string get_graph_basename(const std::string& path) {
    fs::path p(path);
    return p.stem().string();
}

void print_json_record(const BenchmarkRecord& rec) {
    std::cout << "{\n"
              << "  \"graph_name\": \"" << rec.graph_name << "\",\n"
              << "  \"algorithm\": \"" << rec.algorithm << "\",\n"
              << "  \"num_vertices\": " << rec.num_vertices << ",\n"
              << "  \"num_edges\": " << rec.num_edges << ",\n"
              << "  \"seed\": " << rec.seed << ",\n"
              << "  \"cut_weight\": " << rec.cut_weight << ",\n"
              << "  \"imbalance\": " << std::fixed << std::setprecision(6) << rec.imbalance << ",\n"
              << "  \"time_total_ms\": " << std::setprecision(4) << rec.time_total_ms << ",\n"
              << "  \"time_coarsening_ms\": " << rec.time_coarsening_ms << ",\n"
              << "  \"time_initial_ms\": " << rec.time_initial_ms << ",\n"
              << "  \"time_uncoarsening_ms\": " << rec.time_uncoarsening_ms << ",\n"
              << "  \"coarsen_vertices\": [";
    for (size_t i = 0; i < rec.coarsen_vertices.size(); ++i) {
        std::cout << rec.coarsen_vertices[i];
        if (i + 1 < rec.coarsen_vertices.size()) std::cout << ", ";
    }
    std::cout << "]\n}\n";
}

int main(int argc, char* argv[]) {
    CliOptions opt;
    if (!parse_args(argc, argv, opt)) {
        return 1;
    }

    if (!fs::exists(opt.input_path)) {
        std::cerr << "Error: Input file does not exist: " << opt.input_path << "\n";
        return 1;
    }

    Graph raw_graph;
    try {
        if (!opt.quiet && !opt.json_output) {
            std::cout << "[INFO] Loading graph from " << opt.input_path << "..." << std::endl;
        }
        raw_graph = load_graph_auto(opt.input_path);
    } catch (const std::exception& e) {
        std::cerr << "Error loading graph: " << e.what() << "\n";
        return 1;
    }

    Graph clean_graph;
    clean_disconnected_parts(raw_graph, clean_graph);

    std::string graph_name = get_graph_basename(opt.input_path);
    int num_v = clean_graph.num_vertices;
    int num_e = static_cast<int>(clean_graph.edges.size() / 2);

    if (!opt.quiet && !opt.json_output) {
        std::cout << "[INFO] Cleaned Graph: " << graph_name 
                  << " | Vertices: " << num_v 
                  << " | Undirected Edges: " << num_e << std::endl;
    }

    std::vector<std::string> algorithms_to_run;
    if (opt.algorithm == "all") {
        algorithms_to_run = {"my_sorted", "my_random", "metis"};
    } else {
        algorithms_to_run = {opt.algorithm};
    }

    std::vector<BenchmarkRecord> records;

    for (const auto& algo : algorithms_to_run) {
        if (algo == "my_sorted" || algo == "my_random") {
            bool randomize = (algo == "my_random");
            std::string algo_label = randomize ? "MY_RANDOM" : "MY_SORTED";

            PartitionConfig cfg{
                .max_passes = opt.max_passes,
                .balance_factor = opt.balance_factor,
                .min_coarse_vertices = opt.min_coarse_vertices,
                .random_seed = opt.random_seed,
                .randomize_matching = randomize
            };

            std::vector<int> partition;
            BenchmarkObserver obs;

            multilevel_partition(clean_graph, partition, cfg, obs);

            if (!opt.quiet && !opt.json_output) {
                std::cout << "\n--- Result for " << algo_label << " ---" << std::endl;
                obs.print_summary();
            }

            BenchmarkRecord rec = make_benchmark_record(
                obs, graph_name, num_v, num_e, opt.random_seed, algo_label
            );
            records.push_back(rec);

            if (!opt.output_csv.empty()) {
                append_record_to_csv(opt.output_csv, rec);
            }

            if (!opt.levels_csv.empty()) {
                export_levels_to_csv(opt.levels_csv, graph_name, algo_label, opt.random_seed, obs.uncoarsen_levels);
            }

        } else if (algo == "metis") {
            std::vector<int> partition;
            MetisConfig m_cfg{
                .num_parts = opt.num_parts,
                .balance_factor = opt.balance_factor,
                .seed = opt.random_seed,
                .niter = opt.max_passes
            };

            MetisResult m_res = run_metis(clean_graph, partition, m_cfg);

            if (!opt.quiet && !opt.json_output) {
                std::cout << "\n--- Result for METIS ---" << std::endl;
                std::cout << "Cut: " << m_res.cut_weight 
                          << " | Imbalance: " << std::fixed << std::setprecision(4) 
                          << m_res.quality.imbalance * 100.0 << "%"
                          << " | Time: " << std::setprecision(2) << m_res.time_total_ms << " ms\n";
            }

            BenchmarkRecord rec;
            rec.graph_name = graph_name;
            rec.num_vertices = num_v;
            rec.num_edges = num_e;
            rec.algorithm = "METIS";
            rec.seed = opt.random_seed;
            rec.cut_weight = m_res.cut_weight;
            rec.imbalance = m_res.quality.imbalance;
            rec.time_total_ms = m_res.time_total_ms;
            rec.time_coarsening_ms = 0.0;
            rec.time_initial_ms = 0.0;
            rec.time_uncoarsening_ms = 0.0;

            records.push_back(rec);

            if (!opt.output_csv.empty()) {
                append_record_to_csv(opt.output_csv, rec);
            }
        }
    }

    if (opt.json_output) {
        if (records.size() == 1) {
            print_json_record(records[0]);
        } else {
            std::cout << "[\n";
            for (size_t i = 0; i < records.size(); ++i) {
                print_json_record(records[i]);
                if (i + 1 < records.size()) std::cout << ",\n";
            }
            std::cout << "]\n";
        }
    } else if (!opt.quiet) {
        std::cout << "\n[SUMMARY TABLE]\n";
        std::cout << std::left << std::setw(12) << "Algorithm" 
                  << std::right << std::setw(12) << "Cut Weight"
                  << std::setw(14) << "Imbalance (%)"
                  << std::setw(14) << "Total Time(ms)"
                  << "\n";
        std::cout << std::string(52, '-') << "\n";
        for (const auto& r : records) {
            std::cout << std::left << std::setw(12) << r.algorithm
                      << std::right << std::setw(12) << r.cut_weight
                      << std::fixed << std::setprecision(2)
                      << std::setw(13) << (r.imbalance * 100.0) << "%"
                      << std::setprecision(2)
                      << std::setw(14) << r.time_total_ms
                      << "\n";
        }
    }

    return 0;
}
