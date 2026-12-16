// k-Nearest-Neighbours classifier, written from scratch.
//
// Training = remembering the examples (after scaling every feature to mean 0,
// standard deviation 1 so no feature dominates the distance).
// Prediction = find the k closest examples (Euclidean distance) and let them
// vote; closer neighbours get a bigger vote (weight 1 / distance).
#pragma once

#include <cstddef>
#include <vector>

#include "disksim/ml/Features.hpp"

namespace disksim::ml {

// Learns per-feature mean and standard deviation, then rescales vectors.
class Standardizer {
public:
    void fit(const std::vector<FeatureVector>& samples);
    FeatureVector transform(const FeatureVector& raw) const;

private:
    FeatureVector mean_{};
    FeatureVector scale_{};
};

struct Neighbor {
    std::size_t index = 0;  // position in the training set
    double distance = 0.0;
    int label = 0;
};

struct KnnPrediction {
    int label = 0;
    double confidence = 0.0;      // winning vote share, 0..1
    std::vector<double> votes;    // weighted votes per class
    std::vector<Neighbor> neighbors;
};

class KnnClassifier {
public:
    explicit KnnClassifier(int k = 5) : k_(k) {}

    void fit(const std::vector<FeatureVector>& samples, const std::vector<int>& labels, int classCount);
    KnnPrediction predict(const FeatureVector& sample) const;

    int k() const { return k_; }
    void setK(int k) { k_ = k < 1 ? 1 : k; }
    bool isTrained() const { return !samples_.empty(); }
    std::size_t trainingSize() const { return samples_.size(); }

private:
    int k_;
    int classCount_ = 0;
    Standardizer scaler_;
    std::vector<FeatureVector> samples_;  // already standardized
    std::vector<int> labels_;
};

}  // namespace disksim::ml
