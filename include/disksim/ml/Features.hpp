// Turns a request queue into numbers the k-NN classifier can compare.
//
// The project brief asks for features "such as locality, queue length and
// cylinder spread"; we add a few that capture what makes each policy win
// (where the head is, which way it moves, how far the disk edge is).
#pragma once

#include <array>
#include <cstddef>

#include "disksim/core/Types.hpp"

namespace disksim::ml {

enum Feature : std::size_t {
    QueueLength,      // number of requests
    Spread,           // (max - min) / disk size: how much of the disk is used
    Clustering,       // coefficient of variation of the gaps between sorted requests (high = clustered)
    OrderLocality,    // mean jump between consecutive requests in ARRIVAL order / disk size (FCFS cost)
    Monotonicity,     // share of consecutive arrivals moving in the head's direction (sequential access)
    HeadPosition,     // head / disk size
    AheadFraction,    // share of requests in front of the head
    HeadInRange,      // head position inside [min, max] of the requests, seen from its direction
    EdgeGapAhead,     // distance from the last request ahead to the disk edge / disk size (SCAN's extra trip)
    ArrivalSpread,    // last arrival time / disk size (0 = all requests present at the start)
    kFeatureCount
};

using FeatureVector = std::array<double, kFeatureCount>;

const char* featureName(std::size_t feature);

FeatureVector extractFeatures(const Workload& workload);

}  // namespace disksim::ml
