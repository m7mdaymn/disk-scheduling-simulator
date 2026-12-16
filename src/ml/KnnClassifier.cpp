#include "disksim/ml/KnnClassifier.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace disksim::ml {

namespace {

constexpr double kEpsilon = 1e-9;

double euclidean(const FeatureVector& a, const FeatureVector& b) {
    double sum = 0.0;
    for (std::size_t i = 0; i < kFeatureCount; ++i) sum += (a[i] - b[i]) * (a[i] - b[i]);
    return std::sqrt(sum);
}

}  // namespace

void Standardizer::fit(const std::vector<FeatureVector>& samples) {
    mean_.fill(0.0);
    scale_.fill(1.0);
    if (samples.empty()) return;
    const double n = static_cast<double>(samples.size());
    for (std::size_t f = 0; f < kFeatureCount; ++f) {
        double sum = 0.0;
        for (const FeatureVector& sample : samples) sum += sample[f];
        mean_[f] = sum / n;
        double squares = 0.0;
        for (const FeatureVector& sample : samples) squares += (sample[f] - mean_[f]) * (sample[f] - mean_[f]);
        const double deviation = std::sqrt(squares / n);
        scale_[f] = deviation > kEpsilon ? deviation : 1.0;  // constant feature: leave unscaled
    }
}

FeatureVector Standardizer::transform(const FeatureVector& raw) const {
    FeatureVector scaled{};
    for (std::size_t f = 0; f < kFeatureCount; ++f) scaled[f] = (raw[f] - mean_[f]) / scale_[f];
    return scaled;
}

void KnnClassifier::fit(const std::vector<FeatureVector>& samples, const std::vector<int>& labels, int classCount) {
    if (samples.size() != labels.size()) throw std::invalid_argument("samples and labels differ in size");
    if (samples.empty()) throw std::invalid_argument("cannot train k-NN on an empty data set");
    classCount_ = classCount;
    labels_ = labels;
    scaler_.fit(samples);
    samples_.clear();
    samples_.reserve(samples.size());
    for (const FeatureVector& sample : samples) samples_.push_back(scaler_.transform(sample));
}

KnnPrediction KnnClassifier::predict(const FeatureVector& sample) const {
    if (!isTrained()) throw std::logic_error("k-NN classifier used before training");
    const FeatureVector query = scaler_.transform(sample);

    std::vector<Neighbor> all;
    all.reserve(samples_.size());
    for (std::size_t i = 0; i < samples_.size(); ++i) all.push_back({i, euclidean(query, samples_[i]), labels_[i]});

    const std::size_t k = std::min<std::size_t>(static_cast<std::size_t>(k_), all.size());
    std::partial_sort(all.begin(), all.begin() + static_cast<std::ptrdiff_t>(k), all.end(),
                      [](const Neighbor& a, const Neighbor& b) { return a.distance < b.distance; });

    KnnPrediction prediction;
    prediction.neighbors.assign(all.begin(), all.begin() + static_cast<std::ptrdiff_t>(k));
    prediction.votes.assign(static_cast<std::size_t>(classCount_), 0.0);
    double totalVotes = 0.0;
    for (const Neighbor& neighbor : prediction.neighbors) {
        const double weight = 1.0 / (neighbor.distance + kEpsilon);
        prediction.votes[static_cast<std::size_t>(neighbor.label)] += weight;
        totalVotes += weight;
    }

    // Highest vote wins; on an exact tie the class of the nearest neighbour wins.
    int winner = prediction.neighbors.front().label;
    for (int label = 0; label < classCount_; ++label) {
        if (prediction.votes[static_cast<std::size_t>(label)] > prediction.votes[static_cast<std::size_t>(winner)]) {
            winner = label;
        }
    }
    prediction.label = winner;
    prediction.confidence = totalVotes > 0.0 ? prediction.votes[static_cast<std::size_t>(winner)] / totalVotes : 0.0;
    return prediction;
}

}  // namespace disksim::ml
