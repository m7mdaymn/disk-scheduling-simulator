// Performance, fairness and starvation measures for one schedule.
#pragma once

#include "disksim/core/ScheduleResult.hpp"
#include "disksim/core/Types.hpp"

namespace disksim {

struct MetricsOptions {
    // A request that waits longer than this is counted as "starved".
    // 0 means automatic: 2 x cylinders (longer than a full back-and-forth sweep,
    // which SCAN guarantees never to exceed).
    Time starvationThreshold = 0;

    Time thresholdFor(const Workload& workload) const {
        return starvationThreshold > 0 ? starvationThreshold : 2LL * workload.cylinders;
    }
};

struct Metrics {
    int requestCount = 0;
    long long totalSeek = 0;     // cylinders travelled (counted moves only)
    double averageSeek = 0.0;    // totalSeek / requestCount
    double averageWait = 0.0;    // mean of (completion - arrival)
    Time maxWait = 0;            // worst-case wait: the starvation indicator
    double waitStdDev = 0.0;     // spread of waits: lower = fairer
    double fairnessIndex = 1.0;  // Jain's index over waits, 1.0 = everyone waited the same
    int starvedCount = 0;        // requests that waited longer than the threshold
    Time starvationThreshold = 0;
    int reversals = 0;           // direction changes of the head (mechanical wear)
    Time finishTime = 0;         // time the last request was served
};

Metrics computeMetrics(const ScheduleResult& result, const Workload& workload,
                       const MetricsOptions& options = {});

}  // namespace disksim
