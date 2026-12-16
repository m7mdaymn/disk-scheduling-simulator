// Parsing of the program arguments (see usage()).
#pragma once

#include <string>

#include "disksim/app/Settings.hpp"

namespace disksim::app {

struct CommandLine {
    enum class Mode { Interactive, Demo, Compare, Evaluate, Help };

    Mode mode = Mode::Interactive;
    std::string workloadFile;
    std::string policy;
    bool exportFiles = false;
    AppSettings settings;
};

// Throws std::invalid_argument with a readable message on bad arguments.
CommandLine parseCommandLine(int argc, const char* const argv[]);

std::string usage();

// Finds the sample workload folder when the program is started from another directory.
std::string resolveDataDirectory(const std::string& requested, const char* programPath);

}  // namespace disksim::app
