#include "disksim/app/Application.hpp"

#include <chrono>
#include <filesystem>
#include <string>

#include "disksim/app/Screens.hpp"
#include "disksim/core/Policies.hpp"
#include "disksim/io/ConsoleView.hpp"
#include "disksim/io/Export.hpp"
#include "disksim/io/MlView.hpp"
#include "disksim/io/TextTable.hpp"
#include "disksim/io/WorkloadFile.hpp"

namespace disksim::app {

namespace {

enum MenuChoice {
    Exit = 0,
    EnterWorkload,
    LoadWorkload,
    GenerateWorkload,
    RunOnePolicy,
    CompareAll,
    RecommendPolicy,
    TrainAndEvaluate,
    ExportResults,
    EditSettings,
};

const char* objectiveKey(Objective objective) {
    switch (objective) {
        case Objective::MinSeek: return "seek";
        case Objective::MinAverageWait: return "wait";
        case Objective::Balanced: return "balanced";
    }
    return "?";
}

}  // namespace

Workload defaultWorkload() {
    Workload workload;
    workload.name = "textbook";
    workload.cylinders = 200;
    workload.initialHead = 53;
    workload.initialDirection = Direction::Up;
    workload.requests = io::makeRequests({98, 183, 37, 122, 14, 124, 65, 67});
    return workload;
}

Application::Application(AppSettings settings, std::istream& in, std::ostream& out)
    : settings_(std::move(settings)),
      prompt_(in, out),
      out_(out),
      workload_(defaultWorkload()),
      generator_(ml::GeneratorConfig::withSeed(settings_.seed + 1)) {}

int Application::run() {
    printTitle(out_, "Disk Scheduling Simulator  -  Operating Systems (CSE353) Project 6");
    try {
        while (true) {
            showMainMenu();
            const int choice = prompt_.integer("  Choose an option: ", Exit, EditSettings);
            try {
                if (!handleChoice(choice)) break;
            } catch (const EndOfInput&) {
                throw;
            } catch (const std::exception& error) {
                out_ << "\n  Error: " << error.what() << '\n';
            }
        }
    } catch (const EndOfInput&) {
        out_ << '\n';
    }
    out_ << "  Goodbye.\n";
    return 0;
}

void Application::showMainMenu() {
    out_ << "\n  Current workload: " << workload_.name << " - " << workload_.requests.size() << " requests, head "
         << workload_.initialHead << " moving " << toString(workload_.initialDirection) << ", cylinders 0.."
         << workload_.lastCylinder() << (workload_.hasArrivals() ? ", with arrival times" : "") << "\n\n"
         << "   1) Enter a workload manually\n"
         << "   2) Load a workload file\n"
         << "   3) Generate a random workload\n"
         << "   4) Run ONE algorithm (service order, waiting times, head chart)\n"
         << "   5) Compare ALL algorithms on this workload\n"
         << "   6) ML: recommend a policy for this workload (k-NN)\n"
         << "   7) ML: train and evaluate the recommender\n"
         << "   8) Export results (CSV + SVG charts)\n"
         << "   9) Settings\n"
         << "   0) Exit\n\n";
}

bool Application::handleChoice(int choice) {
    switch (choice) {
        case EnterWorkload: enterWorkload(); break;
        case LoadWorkload: loadWorkload(); break;
        case GenerateWorkload: generateWorkload(); break;
        case RunOnePolicy: runOnePolicy(); break;
        case CompareAll: compareAll(); break;
        case RecommendPolicy: recommendPolicy(); break;
        case TrainAndEvaluate: trainAndEvaluate(); break;
        case ExportResults: exportResults(); break;
        case EditSettings: editSettings(); break;
        default: return false;
    }
    return true;
}

void Application::enterWorkload() {
    printSection(out_, "Enter a workload");
    Workload workload;
    workload.name = "manual";
    workload.cylinders = prompt_.integerOr("  Number of cylinders", 2, 1'000'000, 200);
    workload.initialHead = prompt_.integerOr("  Initial head position", 0, workload.lastCylinder(), 53);
    workload.initialDirection =
        prompt_.integerOr("  Head direction (1 = up/toward " + std::to_string(workload.lastCylinder()) +
                              ", 2 = down/toward 0)",
                          1, 2, 1) == 1
            ? Direction::Up
            : Direction::Down;

    while (true) {
        try {
            const auto cylinders = io::parseNumberList(prompt_.line("  Request queue (e.g. 98 183 37 122): "));
            const auto arrivals = io::parseNumberList(
                prompt_.line("  Arrival times, same count (Enter = all arrive at time 0): "));
            workload.requests = io::makeRequests(cylinders, arrivals);
            workload.validate();
            break;
        } catch (const std::invalid_argument& error) {
            out_ << "  " << error.what() << " - please try again.\n";
        }
    }
    workload_ = workload;
    out_ << '\n';
    io::printWorkload(out_, workload_);
}

void Application::loadWorkload() {
    printSection(out_, "Load a workload file");
    const std::vector<std::string> files = listWorkloadFiles(settings_.dataDirectory);
    for (std::size_t i = 0; i < files.size(); ++i) out_ << "   " << i + 1 << ") " << files[i] << '\n';
    const std::string answer = prompt_.line("\n  Number from the list, or a file path: ");
    std::string path = answer;
    try {
        const std::size_t index = std::stoul(answer);
        if (index >= 1 && index <= files.size()) path = files[index - 1];
    } catch (const std::exception&) {
        // not a number: treat the answer as a path
    }
    workload_ = io::loadWorkload(path);
    out_ << "\n  Loaded.\n";
    io::printWorkload(out_, workload_);
}

void Application::generateWorkload() {
    printSection(out_, "Generate a random workload");
    out_ << "   0) any pattern\n";
    const int patternCount = static_cast<int>(ml::Pattern::kPatternCount);
    for (int p = 0; p < patternCount; ++p) out_ << "   " << p + 1 << ") " << ml::toString(static_cast<ml::Pattern>(p)) << '\n';
    const int choice = prompt_.integerOr("  Pattern", 0, patternCount, 0);
    workload_ = choice == 0 ? generator_.generateAny() : generator_.generate(static_cast<ml::Pattern>(choice - 1));
    out_ << '\n';
    io::printWorkload(out_, workload_);
}

void Application::runOnePolicy() {
    printSection(out_, "Run one algorithm");
    const std::vector<PolicyPtr> policies = makeAllPolicies();
    for (std::size_t i = 0; i < policies.size(); ++i) {
        out_ << "   " << i + 1 << ") " << policies[i]->name() << "  - " << policies[i]->description() << '\n';
    }
    const int choice = prompt_.integer("  Algorithm: ", 1, static_cast<int>(policies.size()));
    showPolicyRun(out_, *policies[static_cast<std::size_t>(choice - 1)], workload_, settings_);
}

void Application::compareAll() {
    printSection(out_, "Compare all algorithms on the same workload");
    io::printWorkload(out_, workload_);
    out_ << '\n';
    showComparison(out_, workload_, settings_);
    if (prompt_.yesNo("\n  Show the head-movement chart of every algorithm?", false)) {
        for (const PolicyPtr& policy : makeAllPolicies()) {
            const ScheduleResult result = Simulator(settings_.simulation).run(*policy, workload_);
            out_ << '\n';
            io::printHeadChart(out_, result, workload_, settings_.chartWidth);
        }
    }
}

ml::PolicyRecommender& Application::trainedRecommender() {
    if (!recommender_) {
        out_ << "  Training the k-NN recommender on " << settings_.trainingSamples << " generated workloads...\n";
        const auto start = std::chrono::steady_clock::now();
        recommender_ = std::make_unique<ml::PolicyRecommender>(settings_.recommenderConfig());
        const ml::EvaluationReport report = recommender_->train();
        const auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
        out_ << "  Done in " << elapsed.count() << " ms: k = " << report.chosenK << ", optimal on test set "
             << io::formatNumber(report.optimalRate * 100.0, 1) << "% (option 7 shows the full evaluation).\n\n";
    }
    return *recommender_;
}

void Application::recommendPolicy() {
    printSection(out_, "ML recommendation (k-NN)");
    ml::PolicyRecommender& recommender = trainedRecommender();
    const ml::Recommendation recommendation = recommender.recommend(workload_);
    io::printRecommendation(out_, recommendation, recommender);

    prompt_.pause();
    printSection(out_, "Check against the classical simulation");
    const ml::Verification verification = recommender.verify(workload_, recommendation);
    io::printComparison(out_, verification.outcomes, settings_.objective);
    out_ << '\n';
    io::printVerification(out_, verification);
}

void Application::trainAndEvaluate() {
    printSection(out_, "Train and evaluate the k-NN recommender");
    invalidateModel();
    ml::PolicyRecommender& recommender = trainedRecommender();
    io::printEvaluation(out_, recommender.lastReport(), recommender.config());
}

void Application::exportResults() {
    printSection(out_, "Export results");
    const std::string directory =
        (std::filesystem::path(settings_.exportDirectory) / workload_.name).string();
    const auto outcomes = compareAllPolicies(workload_, Simulator(settings_.simulation), settings_.metrics);
    std::vector<std::string> files = io::exportAll(directory, workload_, outcomes, settings_.objective);

    const std::string workloadCopy = (std::filesystem::path(directory) / "workload.txt").string();
    io::saveWorkload(workload_, workloadCopy);
    files.push_back(workloadCopy);
    if (recommender_) {
        const std::string dataset = (std::filesystem::path(settings_.exportDirectory) / "knn_dataset.csv").string();
        ml::saveDatasetCsv(dataset, recommender_->dataset());
        files.push_back(dataset);
    }
    for (const std::string& file : files) out_ << "  wrote " << file << '\n';
    out_ << "  (open the .svg charts in any web browser)\n";
}

void Application::editSettings() {
    while (true) {
        printSection(out_, "Settings");
        out_ << "   1) Count C-SCAN / C-LOOK return jump : " << (settings_.simulation.countReturnJump ? "yes" : "no") << '\n'
             << "   2) Objective for \"best policy\"      : " << objectiveKey(settings_.objective) << " - "
             << toString(settings_.objective) << '\n'
             << "   3) Starvation threshold             : "
             << (settings_.metrics.starvationThreshold > 0 ? std::to_string(settings_.metrics.starvationThreshold)
                                                           : "auto (2 x cylinders)")
             << '\n'
             << "   4) k for k-NN                       : " << (settings_.knnK > 0 ? std::to_string(settings_.knnK) : "auto (cross-validation)") << '\n'
             << "   5) Training workloads               : " << settings_.trainingSamples << '\n'
             << "   6) Random seed                      : " << settings_.seed << '\n'
             << "   7) Chart width (characters)         : " << settings_.chartWidth << '\n'
             << "   8) Save current workload to a file\n"
             << "   0) Back\n\n";
        switch (prompt_.integer("  Change: ", 0, 8)) {
            case 0: return;
            case 1: settings_.simulation.countReturnJump = !settings_.simulation.countReturnJump; invalidateModel(); break;
            case 2:
                settings_.objective = static_cast<Objective>(
                    prompt_.integer("  1) min seek  2) min average wait  3) balanced: ", 1, 3) - 1);
                invalidateModel();
                break;
            case 3:
                settings_.metrics.starvationThreshold = prompt_.integerOr("  Threshold in time units (0 = auto)", 0, 100'000'000, 0);
                invalidateModel();
                break;
            case 4: settings_.knnK = prompt_.integerOr("  k (0 = auto)", 0, 101, 0); invalidateModel(); break;
            case 5: settings_.trainingSamples = prompt_.integerOr("  Workloads", 100, 50'000, 3000); invalidateModel(); break;
            case 6:
                settings_.seed = static_cast<unsigned>(prompt_.integerOr("  Seed", 0, 2'000'000'000, 2026));
                invalidateModel();
                break;
            case 7: settings_.chartWidth = prompt_.integerOr("  Width", 20, 200, 60); break;
            case 8: {
                const std::string path = prompt_.line("  File path (e.g. data/my_workload.txt): ");
                io::saveWorkload(workload_, path);
                out_ << "  Saved to " << path << '\n';
                break;
            }
        }
    }
}

}  // namespace disksim::app
