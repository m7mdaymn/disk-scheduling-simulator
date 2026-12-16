// The ML add-on as one object: train once, then recommend a policy for any workload.
//
// The recommendation is only a HINT. The classical simulator stays the source
// of truth: verify() runs all six policies and reports whether the hint matched
// the measured best policy.
#pragma once

#include <string>
#include <vector>

#include "disksim/ml/Dataset.hpp"
#include "disksim/ml/Evaluation.hpp"
#include "disksim/ml/KnnClassifier.hpp"

namespace disksim::ml {

struct RecommenderConfig {
    int sampleCount = 3000;
    double testFraction = 0.25;
    int k = 0;  // 0 = choose by cross-validation
    std::vector<int> kCandidates = {1, 3, 5, 7, 9, 11, 15, 21};
    int folds = 5;
    GeneratorConfig generator;
    LabelingConfig labeling;
};

struct Recommendation {
    std::string policy;
    int label = 0;
    double confidence = 0.0;
    FeatureVector features{};
    KnnPrediction prediction;
};

struct Verification {
    std::string recommended;
    std::string measuredBest;
    bool exactMatch = false;       // same policy as the measured best
    bool optimal = false;          // as good as the best (ties count)
    double regretPercent = 0.0;    // score gap to the best policy
    std::vector<PolicyOutcome> outcomes;
};

class PolicyRecommender {
public:
    explicit PolicyRecommender(RecommenderConfig config = {}) : config_(std::move(config)) {}

    // Builds the data set, chooses k, trains on the training split and returns the test-set report.
    EvaluationReport train();

    bool isTrained() const { return model_.isTrained(); }
    const RecommenderConfig& config() const { return config_; }
    const std::vector<Sample>& dataset() const { return dataset_; }
    const std::vector<Sample>& trainingSet() const { return train_; }
    const EvaluationReport& lastReport() const { return report_; }

    Recommendation recommend(const Workload& workload) const;
    Verification verify(const Workload& workload, const Recommendation& recommendation) const;

private:
    RecommenderConfig config_;
    KnnClassifier model_;
    std::vector<Sample> dataset_;
    std::vector<Sample> train_;
    std::vector<Sample> test_;
    EvaluationReport report_;
};

}  // namespace disksim::ml
