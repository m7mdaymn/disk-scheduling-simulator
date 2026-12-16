#include "disksim/core/Metrics.hpp"

#include <algorithm>
#include <cmath>

namespace disksim {

namespace {

// Counts how many times the head changed direction while seeking.
// Jumps are not reversals: the circular policies never sweep backwards.
int countReversals(const ScheduleResult& result) {
    int reversals = 0;
    int lastStep = 0;
    for (const HeadMove& move : result.moves) {
        if (move.kind == MoveKind::Jump) {
            lastStep = 0;
            continue;
        }
        const int step = move.to > move.from ? +1 : -1;
        if (lastStep != 0 && step != lastStep) ++reversals;
        lastStep = step;
    }
    return reversals;
}

}  // namespace

Metrics computeMetrics(const ScheduleResult& result, const Workload& workload, const MetricsOptions& options) {
    Metrics metrics;
    metrics.requestCount = static_cast<int>(result.services.size());
    metrics.totalSeek = result.totalSeekDistance();
    metrics.finishTime = result.finishTime();
    metrics.reversals = countReversals(result);
    metrics.starvationThreshold = options.thresholdFor(workload);
    if (metrics.requestCount == 0) return metrics;

    const double n = metrics.requestCount;
    double waitSum = 0.0;
    double waitSquareSum = 0.0;
    for (const ServiceRecord& service : result.services) {
        const double wait = static_cast<double>(service.waitingTime);
        waitSum += wait;
        waitSquareSum += wait * wait;
        metrics.maxWait = std::max(metrics.maxWait, service.waitingTime);
        if (service.waitingTime > metrics.starvationThreshold) ++metrics.starvedCount;
    }

    metrics.averageSeek = static_cast<double>(metrics.totalSeek) / n;
    metrics.averageWait = waitSum / n;
    const double variance = std::max(0.0, waitSquareSum / n - metrics.averageWait * metrics.averageWait);
    metrics.waitStdDev = std::sqrt(variance);
    // Jain's fairness index: (sum x)^2 / (n * sum x^2), 1.0 when all waits are equal.
    metrics.fairnessIndex = waitSquareSum > 0.0 ? (waitSum * waitSum) / (n * waitSquareSum) : 1.0;
    return metrics;
}

}  // namespace disksim
