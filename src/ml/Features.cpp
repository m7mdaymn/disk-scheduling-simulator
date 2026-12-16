#include "disksim/ml/Features.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace disksim::ml {

namespace {

double mean(const std::vector<double>& values) {
    if (values.empty()) return 0.0;
    double sum = 0.0;
    for (const double value : values) sum += value;
    return sum / static_cast<double>(values.size());
}

double standardDeviation(const std::vector<double>& values) {
    if (values.empty()) return 0.0;
    const double average = mean(values);
    double squares = 0.0;
    for (const double value : values) squares += (value - average) * (value - average);
    return std::sqrt(squares / static_cast<double>(values.size()));
}

std::vector<int> cylindersInArrivalOrder(const Workload& workload) {
    std::vector<Request> requests = workload.requests;
    std::stable_sort(requests.begin(), requests.end(),
                     [](const Request& a, const Request& b) { return a.arrival < b.arrival; });
    std::vector<int> cylinders;
    for (const Request& request : requests) cylinders.push_back(request.cylinder);
    return cylinders;
}

double clustering(std::vector<int> sorted) {
    std::sort(sorted.begin(), sorted.end());
    std::vector<double> gaps;
    for (std::size_t i = 1; i < sorted.size(); ++i) gaps.push_back(sorted[i] - sorted[i - 1]);
    const double averageGap = mean(gaps);
    return averageGap > 0.0 ? standardDeviation(gaps) / averageGap : 0.0;
}

double orderLocality(const std::vector<int>& ordered, int start, double diskSize) {
    double travel = 0.0;
    int previous = start;
    for (const int cylinder : ordered) {
        travel += std::abs(cylinder - previous);
        previous = cylinder;
    }
    return travel / static_cast<double>(ordered.size()) / diskSize;
}

double monotonicity(const std::vector<int>& ordered, Direction direction) {
    if (ordered.size() < 2) return 1.0;
    int withDirection = 0;
    for (std::size_t i = 1; i < ordered.size(); ++i) {
        if ((ordered[i] - ordered[i - 1]) * stepOf(direction) >= 0) ++withDirection;
    }
    return static_cast<double>(withDirection) / static_cast<double>(ordered.size() - 1);
}

}  // namespace

const char* featureName(std::size_t feature) {
    static const char* const names[kFeatureCount] = {
        "queue_length", "spread",       "clustering",     "order_locality", "monotonicity",
        "head_position", "ahead_fraction", "head_in_range", "edge_gap_ahead", "arrival_spread"};
    return feature < kFeatureCount ? names[feature] : "?";
}

FeatureVector extractFeatures(const Workload& workload) {
    FeatureVector features{};
    const double diskSize = workload.lastCylinder();
    const int head = workload.initialHead;
    const Direction direction = workload.initialDirection;
    const std::vector<int> ordered = cylindersInArrivalOrder(workload);
    if (ordered.empty()) return features;

    const auto [minIt, maxIt] = std::minmax_element(ordered.begin(), ordered.end());
    const int low = *minIt;
    const int high = *maxIt;

    int ahead = 0;
    Time lastArrival = 0;
    for (const Request& request : workload.requests) {
        if ((request.cylinder - head) * stepOf(direction) >= 0) ++ahead;
        lastArrival = std::max(lastArrival, request.arrival);
    }

    double headInRange = 0.5;
    if (high > low) {
        const double fromLow = static_cast<double>(head - low) / (high - low);
        headInRange = direction == Direction::Up ? fromLow : 1.0 - fromLow;
        headInRange = std::clamp(headInRange, -1.0, 2.0);
    }

    const double edgeGap = direction == Direction::Up ? workload.lastCylinder() - std::max(head, high)
                                                      : std::min(head, low);

    features[QueueLength] = static_cast<double>(ordered.size());
    features[Spread] = (high - low) / diskSize;
    features[Clustering] = clustering(ordered);
    features[OrderLocality] = orderLocality(ordered, head, diskSize);
    features[Monotonicity] = monotonicity(ordered, direction);
    features[HeadPosition] = head / diskSize;
    features[AheadFraction] = static_cast<double>(ahead) / static_cast<double>(ordered.size());
    features[HeadInRange] = headInRange;
    features[EdgeGapAhead] = edgeGap / diskSize;
    features[ArrivalSpread] = static_cast<double>(lastArrival) / diskSize;
    return features;
}

}  // namespace disksim::ml
