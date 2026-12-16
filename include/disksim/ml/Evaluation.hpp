// Honest measurement of the recommender on data it has never seen.
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "disksim/ml/Dataset.hpp"
#include "disksim/ml/KnnClassifier.hpp"

namespace disksim::ml {

struct EvaluationReport {
    int chosenK = 0;
    std::vector<std::pair<int, double>> crossValidation;  // (k, optimal-rate on validation folds)
    std::size_t trainSize = 0;
    std::size_t testSize = 0;

    double accuracy = 0.0;     // predicted label == measured-best label
    double optimalRate = 0.0;  // predicted policy is AS GOOD AS the best (counts ties like SCAN == LOOK)
    double meanRegretPercent = 0.0;  // how much worse than the best, on average

    // "Always use policy X" baselines on the same test set: (policy, optimal rate).
    std::vector<std::pair<std::string, double>> fixedPolicyOptimalRate;

    std::vector<std::vector<int>> confusion;  // [measured best][predicted]
};

// Deterministic split: the same seed always gives the same train/test sets.
void splitDataset(const std::vector<Sample>& data, double testFraction, unsigned seed, std::vector<Sample>& train,
                  std::vector<Sample>& test);

// Picks k by `folds`-fold cross-validation on the training set (smaller k wins ties).
int selectK(const std::vector<Sample>& train, const std::vector<int>& candidates, int folds,
            std::vector<std::pair<int, double>>* scores = nullptr);

// Trains `model` on `train` and measures it on `test`.
EvaluationReport evaluate(KnnClassifier& model, const std::vector<Sample>& train, const std::vector<Sample>& test);

// True if `label` scores as well as the best policy for `sample`.
bool isOptimalChoice(const Sample& sample, int label);

void fitModel(KnnClassifier& model, const std::vector<Sample>& train);

}  // namespace disksim::ml
