// Reading and writing workload files.
//
// Format (one key per line, '#' starts a comment, order does not matter):
//
//     name       textbook
//     cylinders  200
//     head       53
//     direction  up                         # up | down
//     requests   98 183 37 122 14 124 65 67  # spaces or commas
//     arrivals   0 0 0 0 0 0 0 0             # optional, one per request
#pragma once

#include <string>
#include <vector>

#include "disksim/core/Types.hpp"

namespace disksim::io {

Workload loadWorkload(const std::string& path);
void saveWorkload(const Workload& workload, const std::string& path);

// "98, 183 37" -> {98, 183, 37}. Throws std::invalid_argument on bad input.
std::vector<long long> parseNumberList(const std::string& text);

// "up", "u", "+", "down", "d", "-" (any case). Throws std::invalid_argument otherwise.
Direction parseDirection(const std::string& text);

// Builds requests with ids 1..n; `arrivals` may be empty (everything arrives at time 0).
std::vector<Request> makeRequests(const std::vector<long long>& cylinders,
                                  const std::vector<long long>& arrivals = {});

}  // namespace disksim::io
