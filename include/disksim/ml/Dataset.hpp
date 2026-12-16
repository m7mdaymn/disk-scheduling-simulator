// Builds the labelled training data for the recommender.
//
// 1. Generate many random request queues of different shapes (patterns).
// 2. Run all six classical policies on each queue.
// 3. The label is the policy that measured best for the chosen objective.
// The k-NN model therefore only ever recommends one of the existing policies.
#pragma once

#include <random>
#include <string>
#include <vector>

#include "disksim/core/Comparison.hpp"
#include "disksim/ml/Features.hpp"

namespace disksim::ml {

enum class Pattern { Uniform, Clustered, Sequential, EdgeHeavy, NearHead, kPatternCount };

std::string toString(Pattern pattern);

struct GeneratorConfig {
    unsigned seed = 2026;
    int minRequests = 5;
    int maxRequests = 40;
    double arrivalProbability = 0.3;  // share of queues whose requests arrive over time

    static GeneratorConfig withSeed(unsigned seed) {
        GeneratorConfig config;
        config.seed = seed;
        return config;
    }
};

// Random workloads with controllable shape; same seed -> same workloads.
class WorkloadGenerator {
public:
    explicit WorkloadGenerator(GeneratorConfig config = {});

    Workload generate(Pattern pattern);
    Workload generateAny();  // random pattern
    Pattern lastPattern() const { return lastPattern_; }

private:
    int randomInt(int low, int high);
    double randomReal(double low, double high);
    double randomNormal(double mean, double deviation);
    double randomExponential(double mean);
    int clampCylinder(double value, int cylinders) const;
    std::vector<int> cylindersFor(Pattern pattern, int count, int cylinders, int head);
    std::vector<Time> arrivalTimes(int count, int cylinders);

    GeneratorConfig config_;
    std::mt19937 rng_;
    Pattern lastPattern_ = Pattern::Uniform;
};

struct Sample {
    Workload workload;
    Pattern pattern = Pattern::Uniform;
    FeatureVector features{};
    int label = 0;               // index into policyNames()
    std::vector<double> scores;  // objective score of every policy (lower is better)
};

struct LabelingConfig {
    SimulationOptions simulation;
    MetricsOptions metrics;
    Objective objective = Objective::Balanced;
};

Sample labelWorkload(const Workload& workload, const LabelingConfig& config);

std::vector<Sample> buildDataset(int count, const GeneratorConfig& generator, const LabelingConfig& labeling);

// features..., pattern, label, one score column per policy
void saveDatasetCsv(const std::string& path, const std::vector<Sample>& samples);

}  // namespace disksim::ml
