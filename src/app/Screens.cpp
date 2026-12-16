#include "disksim/app/Screens.hpp"

#include <algorithm>
#include <filesystem>

#include "disksim/core/Metrics.hpp"
#include "disksim/core/Simulator.hpp"
#include "disksim/io/ConsoleView.hpp"

namespace disksim::app {

void printTitle(std::ostream& out, const std::string& title) {
    const std::string bar(76, '=');
    out << '\n' << bar << "\n  " << title << '\n' << bar << '\n';
}

void printSection(std::ostream& out, const std::string& title) {
    out << "\n--- " << title << ' ' << std::string(title.size() < 70 ? 70 - title.size() : 2, '-') << "\n\n";
}

void showPolicyRun(std::ostream& out, const SchedulingPolicy& policy, const Workload& workload,
                   const AppSettings& settings) {
    const ScheduleResult result = Simulator(settings.simulation).run(policy, workload);
    const Metrics metrics = computeMetrics(result, workload, settings.metrics);
    printSection(out, policy.name() + " - " + policy.description());
    io::printSchedule(out, result, metrics);
    out << '\n';
    io::printHeadChart(out, result, workload, settings.chartWidth);
}

std::vector<PolicyOutcome> showComparison(std::ostream& out, const Workload& workload, const AppSettings& settings) {
    const std::vector<PolicyOutcome> outcomes =
        compareAllPolicies(workload, Simulator(settings.simulation), settings.metrics);
    io::printComparison(out, outcomes, settings.objective);
    return outcomes;
}

std::vector<std::string> listWorkloadFiles(const std::string& directory) {
    namespace fs = std::filesystem;
    std::vector<std::string> files;
    std::error_code error;
    if (!fs::is_directory(directory, error)) return files;
    for (const auto& entry : fs::directory_iterator(directory, error)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") files.push_back(entry.path().string());
    }
    std::sort(files.begin(), files.end());
    return files;
}

}  // namespace disksim::app
