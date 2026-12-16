#include "disksim/app/CommandLine.hpp"

#include <filesystem>
#include <stdexcept>
#include <vector>

namespace disksim::app {

namespace {

int toInt(const std::string& option, const std::string& value, int min, int max) {
    try {
        std::size_t used = 0;
        const int number = std::stoi(value, &used);
        if (used == value.size() && number >= min && number <= max) return number;
    } catch (const std::exception&) {
        // fall through to the error below
    }
    throw std::invalid_argument(option + " needs a whole number from " + std::to_string(min) + " to " +
                                std::to_string(max));
}

Objective toObjective(const std::string& value) {
    if (value == "seek") return Objective::MinSeek;
    if (value == "wait") return Objective::MinAverageWait;
    if (value == "balanced") return Objective::Balanced;
    throw std::invalid_argument("--objective must be seek, wait or balanced");
}

}  // namespace

CommandLine parseCommandLine(int argc, const char* const argv[]) {
    CommandLine command;
    AppSettings& settings = command.settings;
    const std::vector<std::string> args(argv + 1, argv + argc);

    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& option = args[i];
        auto value = [&]() -> const std::string& {
            if (i + 1 >= args.size()) throw std::invalid_argument(option + " needs a value");
            return args[++i];
        };

        if (option == "--help" || option == "-h") command.mode = CommandLine::Mode::Help;
        else if (option == "--demo") command.mode = CommandLine::Mode::Demo;
        else if (option == "--evaluate") command.mode = CommandLine::Mode::Evaluate;
        else if (option == "--file") {
            command.mode = CommandLine::Mode::Compare;
            command.workloadFile = value();
        }
        else if (option == "--policy") command.policy = value();
        else if (option == "--export") {
            command.exportFiles = true;
            if (i + 1 < args.size() && args[i + 1].rfind("--", 0) != 0) settings.exportDirectory = args[++i];
        }
        else if (option == "--no-jump") settings.simulation.countReturnJump = false;
        else if (option == "--objective") settings.objective = toObjective(value());
        else if (option == "--threshold") settings.metrics.starvationThreshold = toInt(option, value(), 0, 100'000'000);
        else if (option == "--k") settings.knnK = toInt(option, value(), 0, 101);
        else if (option == "--samples") settings.trainingSamples = toInt(option, value(), 100, 50'000);
        else if (option == "--seed") settings.seed = static_cast<unsigned>(toInt(option, value(), 0, 2'000'000'000));
        else if (option == "--width") settings.chartWidth = toInt(option, value(), 20, 200);
        else if (option == "--data") settings.dataDirectory = value();
        else throw std::invalid_argument("unknown option '" + option + "'");
    }
    if (!command.policy.empty() && command.mode != CommandLine::Mode::Compare) {
        throw std::invalid_argument("--policy is used together with --file");
    }
    return command;
}

std::string usage() {
    return R"(Disk Scheduling Simulator - CSE353 Project 6

Usage:
  disksim                          interactive menu
  disksim --demo [--export [DIR]]  scripted walk-through of every project requirement
  disksim --file FILE              compare all six policies on a workload file
  disksim --file FILE --policy P   run one policy (FCFS, SSTF, SCAN, C-SCAN, LOOK, C-LOOK)
  disksim --evaluate               train the k-NN recommender and print its evaluation

Options:
  --no-jump              do not count the C-SCAN / C-LOOK return jump in seek distance
  --objective X          what "best" means: seek | wait | balanced (default balanced)
  --threshold N          starvation threshold in time units (default 2 x cylinders)
  --k N                  k for k-NN (default: chosen by cross-validation)
  --samples N            number of generated training workloads (default 3000)
  --seed N               random seed (default 2026)
  --width N              text chart width (default 60)
  --data DIR             folder with sample workloads (default data)
  --export [DIR]         also write CSV files and SVG charts (default folder results)
  --help                 show this text
)";
}

std::string resolveDataDirectory(const std::string& requested, const char* programPath) {
    namespace fs = std::filesystem;
    std::error_code error;
    if (fs::is_directory(requested, error) || fs::path(requested).is_absolute()) return requested;

    const fs::path programDir = fs::path(programPath ? programPath : "").parent_path();
    for (const fs::path& candidate : {programDir / requested, programDir / ".." / requested}) {
        if (fs::is_directory(candidate, error)) return candidate.lexically_normal().string();
    }
    return requested;
}

}  // namespace disksim::app
