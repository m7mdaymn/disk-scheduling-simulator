// Run every policy on the same workload and decide which one is "best".
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "disksim/core/Metrics.hpp"
#include "disksim/core/ScheduleResult.hpp"
#include "disksim/core/Simulator.hpp"

namespace disksim {

// What "best" means. The ML recommender learns whichever objective is chosen.
enum class Objective {
    MinSeek,         // smallest total seek distance
    MinAverageWait,  // smallest average waiting time
    Balanced         // 50% seek + 25% average wait + 25% worst wait (starvation)
};

std::string toString(Objective objective);

struct PolicyOutcome {
    std::string policyName;
    ScheduleResult result;
    Metrics metrics;
};

// Simulates all six policies (textbook order) on the same workload.
std::vector<PolicyOutcome> compareAllPolicies(const Workload& workload, const Simulator& simulator,
                                              const MetricsOptions& metricsOptions = {});

// One score per outcome, lower is better. The best policy always scores the minimum.
std::vector<double> scoreOutcomes(const std::vector<PolicyOutcome>& outcomes, Objective objective);

// Index of the best outcome. Ties are broken by smaller worst-case wait, then textbook order.
std::size_t bestOutcomeIndex(const std::vector<PolicyOutcome>& outcomes, Objective objective);

// True if outcome `index` is as good as the best one (handles ties such as SCAN == LOOK).
bool isOptimal(const std::vector<PolicyOutcome>& outcomes, std::size_t index, Objective objective);

}  // namespace disksim
