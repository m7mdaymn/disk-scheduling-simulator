#include "disksim/ml/Evaluation.hpp"

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <random>

#include "disksim/core/Policies.hpp"

namespace disksim::ml {

namespace {

constexpr double kTolerance = 1e-9;

int classCount() { return static_cast<int>(policyNames().size()); }

double bestScore(const Sample& sample) { return *std::min_element(sample.scores.begin(), sample.scores.end()); }

// Fisher-Yates on std::mt19937 (std::shuffle differs between standard libraries).
void shuffle(std::vector<std::size_t>& items, unsigned seed) {
    std::mt19937 rng(seed);
    for (std::size_t i = items.size(); i > 1; --i) {
        const std::size_t j = rng() % static_cast<std::uint32_t>(i);
        std::swap(items[i - 1], items[j]);
    }
}

double optimalRateOn(const KnnClassifier& model, const std::vector<Sample>& data) {
    if (data.empty()) return 0.0;
    int optimal = 0;
    for (const Sample& sample : data) {
        if (isOptimalChoice(sample, model.predict(sample.features).label)) ++optimal;
    }
    return static_cast<double>(optimal) / static_cast<double>(data.size());
}

}  // namespace

bool isOptimalChoice(const Sample& sample, int label) {
    return sample.scores.at(static_cast<std::size_t>(label)) <= bestScore(sample) + kTolerance;
}

void fitModel(KnnClassifier& model, const std::vector<Sample>& train) {
    std::vector<FeatureVector> features;
    std::vector<int> labels;
    for (const Sample& sample : train) {
        features.push_back(sample.features);
        labels.push_back(sample.label);
    }
    model.fit(features, labels, classCount());
}

void splitDataset(const std::vector<Sample>& data, double testFraction, unsigned seed, std::vector<Sample>& train,
                  std::vector<Sample>& test) {
    std::vector<std::size_t> order(data.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    shuffle(order, seed);
    const auto testSize = static_cast<std::size_t>(static_cast<double>(data.size()) * testFraction);
    train.clear();
    test.clear();
    for (std::size_t i = 0; i < order.size(); ++i) (i < testSize ? test : train).push_back(data[order[i]]);
}

int selectK(const std::vector<Sample>& train, const std::vector<int>& candidates, int folds,
            std::vector<std::pair<int, double>>* scores) {
    int bestK = candidates.front();
    double bestRate = -1.0;
    for (const int k : candidates) {
        double rateSum = 0.0;
        for (int fold = 0; fold < folds; ++fold) {
            std::vector<Sample> fit;
            std::vector<Sample> validate;
            for (std::size_t i = 0; i < train.size(); ++i) {
                (static_cast<int>(i % static_cast<std::size_t>(folds)) == fold ? validate : fit).push_back(train[i]);
            }
            KnnClassifier model(k);
            fitModel(model, fit);
            rateSum += optimalRateOn(model, validate);
        }
        const double rate = rateSum / folds;
        if (scores) scores->push_back({k, rate});
        if (rate > bestRate + kTolerance) {
            bestRate = rate;
            bestK = k;
        }
    }
    return bestK;
}

EvaluationReport evaluate(KnnClassifier& model, const std::vector<Sample>& train, const std::vector<Sample>& test) {
    EvaluationReport report;
    report.chosenK = model.k();
    report.trainSize = train.size();
    report.testSize = test.size();
    report.confusion.assign(static_cast<std::size_t>(classCount()),
                            std::vector<int>(static_cast<std::size_t>(classCount()), 0));
    fitModel(model, train);
    if (test.empty()) return report;

    int correct = 0;
    int optimal = 0;
    double regretSum = 0.0;
    for (const Sample& sample : test) {
        const int predicted = model.predict(sample.features).label;
        if (predicted == sample.label) ++correct;
        if (isOptimalChoice(sample, predicted)) ++optimal;
        const double best = bestScore(sample);
        if (best > 0.0) regretSum += (sample.scores[static_cast<std::size_t>(predicted)] - best) / best * 100.0;
        ++report.confusion[static_cast<std::size_t>(sample.label)][static_cast<std::size_t>(predicted)];
    }
    const double n = static_cast<double>(test.size());
    report.accuracy = correct / n;
    report.optimalRate = optimal / n;
    report.meanRegretPercent = regretSum / n;

    for (int policy = 0; policy < classCount(); ++policy) {
        int wins = 0;
        for (const Sample& sample : test) {
            if (isOptimalChoice(sample, policy)) ++wins;
        }
        report.fixedPolicyOptimalRate.push_back({policyNames()[static_cast<std::size_t>(policy)], wins / n});
    }
    return report;
}

}  // namespace disksim::ml
