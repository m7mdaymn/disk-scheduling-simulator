// Everything the program prints about workloads, schedules and comparisons.
#pragma once

#include <ostream>
#include <vector>

#include "disksim/core/Comparison.hpp"
#include "disksim/core/Metrics.hpp"
#include "disksim/core/ScheduleResult.hpp"
#include "disksim/core/Types.hpp"

namespace disksim::io {

void printWorkload(std::ostream& out, const Workload& workload);

// Service order, per-request waiting times and the metrics block.
void printSchedule(std::ostream& out, const ScheduleResult& result, const Metrics& metrics);

// Text chart of the head path (time grows downward, like the textbook figures).
void printHeadChart(std::ostream& out, const ScheduleResult& result, const Workload& workload,
                    int width = 60);

// One row per policy plus the best policy for `objective`.
void printComparison(std::ostream& out, const std::vector<PolicyOutcome>& outcomes, Objective objective);

}  // namespace disksim::io
