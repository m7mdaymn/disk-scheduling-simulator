// Screens shared by the interactive menu and the scripted demo.
#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "disksim/app/Settings.hpp"
#include "disksim/core/SchedulingPolicy.hpp"

namespace disksim::app {

void printTitle(std::ostream& out, const std::string& title);
void printSection(std::ostream& out, const std::string& title);

// Runs one policy and prints service order, waiting times, metrics and the head chart.
void showPolicyRun(std::ostream& out, const SchedulingPolicy& policy, const Workload& workload,
                   const AppSettings& settings);

// Runs all six policies on the same workload and prints the comparison table.
std::vector<PolicyOutcome> showComparison(std::ostream& out, const Workload& workload, const AppSettings& settings);

// Sorted list of *.txt workload files in `directory` (empty if it does not exist).
std::vector<std::string> listWorkloadFiles(const std::string& directory);

}  // namespace disksim::app
