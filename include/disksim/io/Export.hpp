// Saving results to files: CSV for spreadsheets/reports, SVG charts for viewing in a browser.
#pragma once

#include <string>
#include <vector>

#include "disksim/core/Comparison.hpp"

namespace disksim::io {

// One row per policy with every metric.
void exportComparisonCsv(const std::string& path, const std::vector<PolicyOutcome>& outcomes, Objective objective);

// One row per head movement (policy, step, from, to, start, end, kind, counted).
void exportHeadPathsCsv(const std::string& path, const std::vector<PolicyOutcome>& outcomes);

// One row per served request (policy, order, request, cylinder, arrival, served_at, waiting).
void exportServicesCsv(const std::string& path, const std::vector<PolicyOutcome>& outcomes);

// Textbook-style chart: cylinders on the x-axis, time growing downward.
void exportHeadChartSvg(const std::string& path, const ScheduleResult& result, const Workload& workload);

// Writes comparison.csv, head_paths.csv, services.csv and one <policy>.svg per policy into `directory`.
// Returns the list of files written.
std::vector<std::string> exportAll(const std::string& directory, const Workload& workload,
                                   const std::vector<PolicyOutcome>& outcomes, Objective objective);

}  // namespace disksim::io
