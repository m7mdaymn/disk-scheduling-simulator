#include "disksim/core/Comparison.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "disksim/core/Policies.hpp"

namespace disksim {

namespace {

constexpr double kTolerance = 1e-9;

// value / best, shifted by +1 so a best value of 0 does not divide by zero.
double relativeToBest(double value, double best) { return (value + 1.0) / (best + 1.0); }

}  // namespace

std::string toString(Objective objective) {
    switch (objective) {
        case Objective::MinSeek: return "min total seek";
        case Objective::MinAverageWait: return "min average wait";
        case Objective::Balanced: return "balanced (seek + wait + starvation)";
    }
    return "unknown";
}

std::vector<PolicyOutcome> compareAllPolicies(const Workload& workload, const Simulator& simulator,
                                              const MetricsOptions& metricsOptions) {
    std::vector<PolicyOutcome> outcomes;
    for (const PolicyPtr& policy : makeAllPolicies()) {
        ScheduleResult result = simulator.run(*policy, workload);
        Metrics metrics = computeMetrics(result, workload, metricsOptions);
        outcomes.push_back({policy->name(), std::move(result), metrics});
    }
    return outcomes;
}

std::vector<double> scoreOutcomes(const std::vector<PolicyOutcome>& outcomes, Objective objective) {
    double bestSeek = std::numeric_limits<double>::max();
    double bestAverageWait = std::numeric_limits<double>::max();
    double bestMaxWait = std::numeric_limits<double>::max();
    for (const PolicyOutcome& outcome : outcomes) {
        bestSeek = std::min(bestSeek, static_cast<double>(outcome.metrics.totalSeek));
        bestAverageWait = std::min(bestAverageWait, outcome.metrics.averageWait);
        bestMaxWait = std::min(bestMaxWait, static_cast<double>(outcome.metrics.maxWait));
    }

    std::vector<double> scores;
    for (const PolicyOutcome& outcome : outcomes) {
        const Metrics& m = outcome.metrics;
        switch (objective) {
            case Objective::MinSeek: scores.push_back(static_cast<double>(m.totalSeek)); break;
            case Objective::MinAverageWait: scores.push_back(m.averageWait); break;
            case Objective::Balanced:
                scores.push_back(0.50 * relativeToBest(static_cast<double>(m.totalSeek), bestSeek) +
                                 0.25 * relativeToBest(m.averageWait, bestAverageWait) +
                                 0.25 * relativeToBest(static_cast<double>(m.maxWait), bestMaxWait));
                break;
        }
    }
    return scores;
}

std::size_t bestOutcomeIndex(const std::vector<PolicyOutcome>& outcomes, Objective objective) {
    const std::vector<double> scores = scoreOutcomes(outcomes, objective);
    std::size_t best = 0;
    for (std::size_t i = 1; i < outcomes.size(); ++i) {
        const bool clearlyBetter = scores[i] < scores[best] - kTolerance;
        const bool tiedButFairer = std::abs(scores[i] - scores[best]) <= kTolerance &&
                                   outcomes[i].metrics.maxWait < outcomes[best].metrics.maxWait;
        if (clearlyBetter || tiedButFairer) best = i;
    }
    return best;
}

bool isOptimal(const std::vector<PolicyOutcome>& outcomes, std::size_t index, Objective objective) {
    const std::vector<double> scores = scoreOutcomes(outcomes, objective);
    const double best = *std::min_element(scores.begin(), scores.end());
    return scores.at(index) <= best + kTolerance;
}

}  // namespace disksim
