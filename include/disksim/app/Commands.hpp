// Non-interactive commands, handy for the presentation and for scripts.
#pragma once

#include <ostream>
#include <string>

#include "disksim/app/Settings.hpp"

namespace disksim::app {

// Walks through every requirement of the project brief in order:
// classical algorithms -> comparison on the same queues -> starvation/fairness
// -> return-jump convention -> ML recommendation checked against the measured best.
int runDemo(const AppSettings& settings, std::ostream& out, bool exportFiles);

// Compares all policies on one workload file (or runs a single policy if `policyName` is given).
int runCompareFile(const AppSettings& settings, std::ostream& out, const std::string& path,
                   const std::string& policyName, bool exportFiles);

// Trains the recommender and prints the full evaluation.
int runEvaluation(const AppSettings& settings, std::ostream& out, bool exportFiles);

}  // namespace disksim::app
