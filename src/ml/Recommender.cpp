#include "disksim/ml/Recommender.hpp"

#include <algorithm>

#include "disksim/core/Policies.hpp"

namespace disksim::ml {

EvaluationReport PolicyRecommender::train() {
    dataset_ = buildDataset(config_.sampleCount, config_.generator, config_.labeling);
    splitDataset(dataset_, config_.testFraction, config_.generator.seed, train_, test_);

    std::vector<std::pair<int, double>> crossValidation;
    const int k = config_.k > 0 ? config_.k : selectK(train_, config_.kCandidates, config_.folds, &crossValidation);
    model_.setK(k);
    report_ = evaluate(model_, train_, test_);
    report_.crossValidation = crossValidation;
    return report_;
}

Recommendation PolicyRecommender::recommend(const Workload& workload) const {
    Recommendation recommendation;
    recommendation.features = extractFeatures(workload);
    recommendation.prediction = model_.predict(recommendation.features);
    recommendation.label = recommendation.prediction.label;
    recommendation.confidence = recommendation.prediction.confidence;
    recommendation.policy = policyNames()[static_cast<std::size_t>(recommendation.label)];
    return recommendation;
}

Verification PolicyRecommender::verify(const Workload& workload, const Recommendation& recommendation) const {
    const Simulator simulator(config_.labeling.simulation);
    Verification verification;
    verification.outcomes = compareAllPolicies(workload, simulator, config_.labeling.metrics);

    const Objective objective = config_.labeling.objective;
    const std::size_t best = bestOutcomeIndex(verification.outcomes, objective);
    const auto chosen = static_cast<std::size_t>(recommendation.label);
    const std::vector<double> scores = scoreOutcomes(verification.outcomes, objective);
    const double bestScore = *std::min_element(scores.begin(), scores.end());

    verification.recommended = recommendation.policy;
    verification.measuredBest = verification.outcomes[best].policyName;
    verification.exactMatch = chosen == best;
    verification.optimal = isOptimal(verification.outcomes, chosen, objective);
    verification.regretPercent = bestScore > 0 ? (scores[chosen] - bestScore) / bestScore * 100.0 : 0.0;
    return verification;
}

}  // namespace disksim::ml
