#include "disksim/app/Commands.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

#include "disksim/app/Application.hpp"
#include "disksim/app/Screens.hpp"
#include "disksim/core/Policies.hpp"
#include "disksim/io/ConsoleView.hpp"
#include "disksim/io/Export.hpp"
#include "disksim/io/MlView.hpp"
#include "disksim/io/TextTable.hpp"
#include "disksim/io/WorkloadFile.hpp"

namespace disksim::app {

namespace {

namespace fs = std::filesystem;

// Workloads used by the demo, in presentation order.
const std::vector<std::string> kDemoFiles = {"textbook.txt",   "clustered.txt",       "sequential.txt",
                                             "edge_heavy.txt", "random_arrivals.txt", "starvation_sstf.txt"};

std::vector<Workload> loadDemoWorkloads(const AppSettings& settings) {
    std::vector<Workload> workloads;
    for (const std::string& file : kDemoFiles) {
        const fs::path path = fs::path(settings.dataDirectory) / file;
        if (fs::exists(path)) workloads.push_back(io::loadWorkload(path.string()));
    }
    if (workloads.empty()) workloads.push_back(defaultWorkload());  // data folder missing: still demo something
    return workloads;
}

void exportWorkload(const AppSettings& settings, const Workload& workload, std::ostream& out) {
    const std::string directory = (fs::path(settings.exportDirectory) / workload.name).string();
    const auto outcomes = compareAllPolicies(workload, Simulator(settings.simulation), settings.metrics);
    io::exportAll(directory, workload, outcomes, settings.objective);
    out << "  exported " << directory << '\n';
}

struct RecommendationRow {
    std::string workload;
    ml::Recommendation recommendation;
    ml::Verification verification;
};

void printRecommendationSummary(std::ostream& out, const std::vector<RecommendationRow>& rows) {
    io::TextTable table({"Workload", "ML recommends", "Vote share", "Measured best", "Same?", "Optimal?", "Gap"});
    int optimal = 0;
    for (const RecommendationRow& row : rows) {
        if (row.verification.optimal) ++optimal;
        table.addRow({row.workload, row.recommendation.policy,
                      io::formatNumber(row.recommendation.confidence * 100.0, 0) + "%", row.verification.measuredBest,
                      row.verification.exactMatch ? "yes" : "no", row.verification.optimal ? "yes" : "NO",
                      io::formatNumber(row.verification.regretPercent, 1) + "%"});
    }
    table.print(out);
    out << "\n  Optimal picks: " << optimal << " / " << rows.size() << '\n';
}

void saveRecommendationCsv(const std::string& path, const std::vector<RecommendationRow>& rows) {
    std::ofstream file(path);
    if (!file) throw std::runtime_error("cannot write '" + path + "'");
    file << "workload,recommended,confidence,measured_best,exact_match,optimal,regret_percent\n";
    for (const RecommendationRow& row : rows) {
        file << row.workload << ',' << row.recommendation.policy << ','
             << io::formatNumber(row.recommendation.confidence, 4) << ',' << row.verification.measuredBest << ','
             << row.verification.exactMatch << ',' << row.verification.optimal << ','
             << io::formatNumber(row.verification.regretPercent, 3) << '\n';
    }
}

void saveEvaluationCsv(const std::string& path, const ml::EvaluationReport& report) {
    std::ofstream file(path);
    if (!file) throw std::runtime_error("cannot write '" + path + "'");
    file << "item,value\n"
         << "chosen_k," << report.chosenK << '\n'
         << "train_size," << report.trainSize << '\n'
         << "test_size," << report.testSize << '\n'
         << "accuracy," << io::formatNumber(report.accuracy, 4) << '\n'
         << "optimal_rate," << io::formatNumber(report.optimalRate, 4) << '\n'
         << "mean_regret_percent," << io::formatNumber(report.meanRegretPercent, 4) << '\n';
    for (const auto& [k, rate] : report.crossValidation) file << "cv_k_" << k << ',' << io::formatNumber(rate, 4) << '\n';
    for (const auto& [policy, rate] : report.fixedPolicyOptimalRate) {
        file << "always_" << policy << ',' << io::formatNumber(rate, 4) << '\n';
    }
    for (std::size_t actual = 0; actual < report.confusion.size(); ++actual) {
        for (std::size_t predicted = 0; predicted < report.confusion[actual].size(); ++predicted) {
            file << "confusion_" << policyNames()[actual] << "_" << policyNames()[predicted] << ','
                 << report.confusion[actual][predicted] << '\n';
        }
    }
}

void showStarvation(std::ostream& out, const Workload& workload, const AppSettings& settings) {
    io::printWorkload(out, workload);
    out << '\n';
    showComparison(out, workload, settings);

    // Follow the far request #1 through every policy.
    out << "\n  Waiting time of request #1 (cylinder " << workload.requests.front().cylinder << ") per policy:\n";
    io::TextTable table({"Policy", "Request #1 served at", "Request #1 waited", "Starved?"});
    for (const PolicyPtr& policy : makeAllPolicies()) {
        const ScheduleResult result = Simulator(settings.simulation).run(*policy, workload);
        const Time threshold = settings.metrics.thresholdFor(workload);
        for (const ServiceRecord& service : result.services) {
            if (service.request.id != 1) continue;
            table.addRow({policy->name(), std::to_string(service.completionTime), std::to_string(service.waitingTime),
                          service.waitingTime > threshold ? "YES" : "no"});
        }
    }
    table.print(out);
}

void showReturnJumpConvention(std::ostream& out, const Workload& workload, const AppSettings& settings) {
    io::TextTable table({"Policy", "Jump counted", "Jump not counted"});
    for (const std::string& name : {std::string("C-SCAN"), std::string("C-LOOK")}) {
        const PolicyPtr policy = makePolicy(name);
        const long long counted = Simulator(SimulationOptions{true}).run(*policy, workload).totalSeekDistance();
        const long long notCounted = Simulator(SimulationOptions{false}).run(*policy, workload).totalSeekDistance();
        table.addRow({name, std::to_string(counted), std::to_string(notCounted)});
    }
    table.print(out);
    out << "\n  Current setting: return jump " << (settings.simulation.countReturnJump ? "IS" : "is NOT")
        << " counted (change with --no-jump or in the Settings menu).\n";
}

}  // namespace

int runDemo(const AppSettings& settings, std::ostream& out, bool exportFiles) {
    const std::vector<Workload> workloads = loadDemoWorkloads(settings);
    const Workload& textbook = workloads.front();

    printTitle(out, "PART 1 - Classical algorithms on the textbook queue");
    io::printWorkload(out, textbook);
    for (const PolicyPtr& policy : makeAllPolicies()) showPolicyRun(out, *policy, textbook, settings);

    printTitle(out, "PART 2 - Every policy on the SAME queues");
    for (const Workload& workload : workloads) {
        printSection(out, "Workload: " + workload.name);
        io::printWorkload(out, workload);
        out << '\n';
        showComparison(out, workload, settings);
    }

    for (const Workload& workload : workloads) {
        if (workload.name != "starvation_sstf") continue;
        printTitle(out, "PART 3 - Starvation and fairness");
        showStarvation(out, workload, settings);
    }

    printTitle(out, "PART 4 - Counting the C-SCAN / C-LOOK return jump");
    showReturnJumpConvention(out, textbook, settings);

    printTitle(out, "PART 5 - ML add-on: k-NN policy recommender");
    ml::PolicyRecommender recommender(settings.recommenderConfig());
    const ml::EvaluationReport report = recommender.train();
    io::printEvaluation(out, report, recommender.config());

    std::vector<RecommendationRow> rows;
    for (const Workload& workload : workloads) {
        printSection(out, "Recommendation for: " + workload.name);
        const ml::Recommendation recommendation = recommender.recommend(workload);
        io::printRecommendation(out, recommendation, recommender);
        out << "\n  Checking the hint against the classical simulation:\n\n";
        const ml::Verification verification = recommender.verify(workload, recommendation);
        io::printVerification(out, verification);
        rows.push_back({workload.name, recommendation, verification});
    }

    // Fresh workloads from a different seed: never part of training or testing.
    ml::WorkloadGenerator fresh(ml::GeneratorConfig::withSeed(settings.seed + 999));
    for (int i = 1; i <= 10; ++i) {
        Workload workload = fresh.generateAny();
        workload.name = "unseen-" + std::to_string(i) + "-" + ml::toString(fresh.lastPattern());
        const ml::Recommendation recommendation = recommender.recommend(workload);
        rows.push_back({workload.name, recommendation, recommender.verify(workload, recommendation)});
    }
    printSection(out, "Summary: recommendation vs. measured best policy");
    printRecommendationSummary(out, rows);

    if (exportFiles) {
        printTitle(out, "Exported files");
        for (const Workload& workload : workloads) exportWorkload(settings, workload, out);
        fs::create_directories(settings.exportDirectory);
        const fs::path base(settings.exportDirectory);
        ml::saveDatasetCsv((base / "knn_dataset.csv").string(), recommender.dataset());
        saveEvaluationCsv((base / "ml_evaluation.csv").string(), report);
        saveRecommendationCsv((base / "ml_recommendations.csv").string(), rows);
        out << "  exported " << (base / "knn_dataset.csv").string() << ", ml_evaluation.csv, ml_recommendations.csv\n";
    }
    return 0;
}

int runCompareFile(const AppSettings& settings, std::ostream& out, const std::string& path,
                   const std::string& policyName, bool exportFiles) {
    const Workload workload = io::loadWorkload(path);
    printTitle(out, "Workload " + workload.name);
    io::printWorkload(out, workload);

    if (!policyName.empty()) {
        const PolicyPtr policy = makePolicy(policyName);
        if (!policy) throw std::invalid_argument("unknown policy '" + policyName + "'");
        showPolicyRun(out, *policy, workload, settings);
    } else {
        printSection(out, "Comparison");
        showComparison(out, workload, settings);
    }
    if (exportFiles) exportWorkload(settings, workload, out);
    return 0;
}

int runEvaluation(const AppSettings& settings, std::ostream& out, bool exportFiles) {
    printTitle(out, "k-NN recommender - training and evaluation");
    ml::PolicyRecommender recommender(settings.recommenderConfig());
    const ml::EvaluationReport report = recommender.train();
    io::printEvaluation(out, report, recommender.config());
    if (exportFiles) {
        fs::create_directories(settings.exportDirectory);
        const fs::path base(settings.exportDirectory);
        ml::saveDatasetCsv((base / "knn_dataset.csv").string(), recommender.dataset());
        saveEvaluationCsv((base / "ml_evaluation.csv").string(), report);
        out << "\n  exported " << (base / "knn_dataset.csv").string() << " and ml_evaluation.csv\n";
    }
    return 0;
}

}  // namespace disksim::app
