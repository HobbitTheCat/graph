#include <fstream>
#include <cmath>

#include "statistics/export.h"

void append_record_to_csv(const std::string& csv_path, const BenchmarkRecord& record) {
    bool file_exists = false;
    {
        std::ifstream check(csv_path);
        file_exists = check.good() && check.peek() != std::ifstream::traits_type::eof();
    }

    std::ofstream out(csv_path, std::ios::app);
    if (!out.is_open()) return;

    if (!file_exists) {
        out << "graph_name,num_vertices,num_edges,algorithm,seed,cut_weight,imbalance,time_total_ms,time_coarsening_ms,time_initial_ms,time_uncoarsening_ms\n";
    }

    out << record.graph_name << ","
        << record.num_vertices << ","
        << record.num_edges << ","
        << record.algorithm << ","
        << record.seed << ","
        << record.cut_weight << ","
        << record.imbalance << ","
        << record.time_total_ms << ","
        << record.time_coarsening_ms << ","
        << record.time_initial_ms << ","
        << record.time_uncoarsening_ms << "\n";
}

void append_summary_to_csv(const std::string& csv_path, const SeriesSummary& summary) {
    bool file_exists = false;
    {
        std::ifstream check(csv_path);
        file_exists = check.good() && check.peek() != std::ifstream::traits_type::eof();
    }

    std::ofstream out(csv_path, std::ios::app);
    if (!out.is_open()) return;

    if (!file_exists) {
        out << "graph_name,algorithm,num_runs,cut_min,cut_mean,cut_std,imbalance_min,imbalance_mean,imbalance_std,time_total_mean,time_coarsen_mean,time_init_mean,time_uncoarsen_mean\n";
    }

    out << summary.graph_name << ","
        << summary.algorithm << ","
        << summary.num_runs << ","
        << summary.cut_min << ","
        << summary.cut_mean << ","
        << summary.cut_std << ","
        << summary.imbalance_min << ","
        << summary.imbalance_mean << ","
        << summary.imbalance_std << ","
        << summary.time_total_mean << ","
        << summary.time_coarsen_mean << ","
        << summary.time_init_mean << ","
        << summary.time_uncoarsen_mean << "\n";
}

void export_levels_to_csv(const std::string& csv_path, const std::string& graph_name, const std::string& algo_name, unsigned int seed, const std::vector<UncoarsenLevelStats>& levels) {
    bool file_exists = false;
    {
        std::ifstream check(csv_path);
        file_exists = check.good() && check.peek() != std::ifstream::traits_type::eof();
    }

    std::ofstream out(csv_path, std::ios::app);
    if (!out.is_open()) return;

    if (!file_exists) {
        out << "graph_name,algorithm,seed,level,vertices,edges,cut_projected,cut_refined,imbalance_projected,imbalance_refined,duration_ms\n";
    }

    for (const auto& l : levels) {
        out << graph_name << ","
            << algo_name << ","
            << seed << ","
            << l.level << ","
            << l.vertices << ","
            << l.edges << ","
            << l.quality_projected.cut_weight << ","
            << l.quality_refined.cut_weight << ","
            << l.quality_projected.imbalance << ","
            << l.quality_refined.imbalance << ","
            << l.duration_ms << "\n";
    }
}

SeriesSummary compute_series_summary(const std::vector<BenchmarkRecord>& records) {
    SeriesSummary s;
    if (records.empty()) return s;

    s.graph_name = records.front().graph_name;
    s.algorithm = records.front().algorithm;
    s.num_runs = static_cast<int>(records.size());

    s.cut_min = records.front().cut_weight;
    s.imbalance_min = records.front().imbalance;

    double cut_sum = 0.0;
    double imb_sum = 0.0;
    double time_tot_sum = 0.0;
    double time_crs_sum = 0.0;
    double time_ini_sum = 0.0;
    double time_unc_sum = 0.0;

    for (const auto& r : records) {
        if (r.cut_weight < s.cut_min) s.cut_min = r.cut_weight;
        if (r.imbalance < s.imbalance_min) s.imbalance_min = r.imbalance;

        cut_sum += static_cast<double>(r.cut_weight);
        imb_sum += r.imbalance;
        time_tot_sum += r.time_total_ms;
        time_crs_sum += r.time_coarsening_ms;
        time_ini_sum += r.time_initial_ms;
        time_unc_sum += r.time_uncoarsening_ms;
    }

    int N = s.num_runs;
    s.cut_mean = cut_sum / N;
    s.imbalance_mean = imb_sum / N;
    s.time_total_mean = time_tot_sum / N;
    s.time_coarsen_mean = time_crs_sum / N;
    s.time_init_mean = time_ini_sum / N;
    s.time_uncoarsen_mean = time_unc_sum / N;

    double cut_var_sum = 0.0;
    double imb_var_sum = 0.0;
    for (const auto& r : records) {
        double d_cut = static_cast<double>(r.cut_weight) - s.cut_mean;
        cut_var_sum += d_cut * d_cut;

        double d_imb = r.imbalance - s.imbalance_mean;
        imb_var_sum += d_imb * d_imb;
    }

    s.cut_std = std::sqrt(cut_var_sum / N);
    s.imbalance_std = std::sqrt(imb_var_sum / N);

    return s;
}

BenchmarkRecord make_benchmark_record(
    const BenchmarkObserver& obs,
    const std::string& graph_name,
    int num_vertices,
    int num_edges,
    unsigned int seed,
    const std::string& algo
) {
    BenchmarkRecord rec;
    rec.graph_name = graph_name;
    rec.num_vertices = num_vertices;
    rec.num_edges = num_edges;
    rec.algorithm = algo;
    rec.seed = seed;
    rec.cut_weight = obs.final_quality.cut_weight;
    rec.imbalance = obs.final_quality.imbalance;
    rec.time_total_ms = obs.time_total_ms;
    rec.time_coarsening_ms = obs.time_coarsening_ms;
    rec.time_initial_ms = obs.time_initial_ms;
    rec.time_uncoarsening_ms = obs.time_uncoarsening_ms;
    for (const auto& cl : obs.coarsen_levels) {
        rec.coarsen_vertices.push_back(cl.vertices);
    }
    return rec;
}
