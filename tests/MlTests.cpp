// Tests for the ML add-on: features, k-NN, data generation and the recommender.
#include <cmath>

#include "TestFramework.hpp"
#include "disksim/core/Policies.hpp"
#include "disksim/io/WorkloadFile.hpp"
#include "disksim/ml/Recommender.hpp"

using namespace disksim;
using namespace disksim::ml;

namespace {

Workload textbookUp() {
    Workload workload;
    workload.cylinders = 200;
    workload.initialHead = 53;
    workload.initialDirection = Direction::Up;
    workload.requests = io::makeRequests({98, 183, 37, 122, 14, 124, 65, 67});
    return workload;
}

bool near(double a, double b) { return std::abs(a - b) < 1e-9; }

FeatureVector point(double value) {
    FeatureVector features{};
    features.fill(value);
    return features;
}

}  // namespace

TEST("Features of the textbook queue") {
    const FeatureVector f = extractFeatures(textbookUp());
    CHECK_EQ(f[QueueLength], 8.0);
    CHECK(near(f[Spread], (183.0 - 14.0) / 199.0));
    CHECK(near(f[AheadFraction], 6.0 / 8.0));  // 65 67 98 122 124 183 are above 53
    CHECK(near(f[HeadPosition], 53.0 / 199.0));
    CHECK(near(f[EdgeGapAhead], (199.0 - 183.0) / 199.0));
    CHECK_EQ(f[ArrivalSpread], 0.0);
}

TEST("k-NN separates two obvious groups") {
    std::vector<FeatureVector> samples;
    std::vector<int> labels;
    for (int i = 0; i < 10; ++i) {
        samples.push_back(point(0.0 + i * 0.01));
        labels.push_back(0);
        samples.push_back(point(5.0 + i * 0.01));
        labels.push_back(1);
    }
    KnnClassifier model(3);
    model.fit(samples, labels, 2);
    CHECK_EQ(model.predict(point(0.2)).label, 0);
    CHECK_EQ(model.predict(point(4.8)).label, 1);
    CHECK(model.predict(point(4.8)).confidence > 0.99);
    CHECK_EQ(model.predict(point(4.8)).neighbors.size(), std::size_t{3});
}

TEST("k-NN refuses to predict before training") {
    KnnClassifier model;
    CHECK_THROWS(model.predict(point(1.0)));
}

TEST("Same seed generates the same workloads") {
    WorkloadGenerator first(GeneratorConfig::withSeed(42));
    WorkloadGenerator second(GeneratorConfig::withSeed(42));
    for (int i = 0; i < 50; ++i) {
        const Workload a = first.generateAny();
        const Workload b = second.generateAny();
        CHECK_EQ(a.initialHead, b.initialHead);
        CHECK_EQ(a.requests.size(), b.requests.size());
        CHECK_EQ(a.requests.back().cylinder, b.requests.back().cylinder);
        a.validate();
    }
}

TEST("Every generated pattern produces valid workloads") {
    WorkloadGenerator generator;
    for (int p = 0; p < static_cast<int>(Pattern::kPatternCount); ++p) {
        for (int i = 0; i < 40; ++i) generator.generate(static_cast<Pattern>(p)).validate();
    }
}

TEST("Labels are the measured best policy") {
    const std::vector<Sample> samples = buildDataset(200, GeneratorConfig{}, LabelingConfig{});
    for (const Sample& sample : samples) {
        CHECK(sample.label >= 0 && sample.label < 6);
        CHECK(isOptimalChoice(sample, sample.label));
        CHECK_EQ(sample.scores.size(), std::size_t{6});
    }
}

TEST("Recommender learns something useful and never changes classical results") {
    RecommenderConfig config;
    config.sampleCount = 800;
    PolicyRecommender recommender(config);
    const EvaluationReport report = recommender.train();
    CHECK(report.chosenK >= 1);
    CHECK_EQ(report.trainSize + report.testSize, std::size_t{800});
    CHECK(report.optimalRate > 0.5);

    const Workload workload = textbookUp();
    const Recommendation recommendation = recommender.recommend(workload);
    const Verification verification = recommender.verify(workload, recommendation);
    CHECK(makePolicy(recommendation.policy) != nullptr);

    // The ML hint is advisory only: the classical numbers are untouched.
    const auto direct = compareAllPolicies(workload, Simulator());
    for (std::size_t i = 0; i < direct.size(); ++i) {
        CHECK_EQ(verification.outcomes[i].metrics.totalSeek, direct[i].metrics.totalSeek);
    }
}
