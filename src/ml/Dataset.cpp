#include "disksim/ml/Dataset.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>

#include "disksim/core/Policies.hpp"
#include "disksim/io/TextTable.hpp"

namespace disksim::ml {

namespace {

constexpr std::array<int, 5> kDiskSizes = {200, 500, 1000, 2000, 5000};

}  // namespace

std::string toString(Pattern pattern) {
    switch (pattern) {
        case Pattern::Uniform: return "uniform";
        case Pattern::Clustered: return "clustered";
        case Pattern::Sequential: return "sequential";
        case Pattern::EdgeHeavy: return "edge-heavy";
        case Pattern::NearHead: return "near-head";
        case Pattern::kPatternCount: break;
    }
    return "unknown";
}

WorkloadGenerator::WorkloadGenerator(GeneratorConfig config) : config_(config), rng_(config.seed) {}

// The distributions below are written by hand on top of std::mt19937 (whose
// output is fixed by the C++ standard), so the same seed gives the same data
// set with g++, clang and MSVC. std::*_distribution may differ per compiler.
int WorkloadGenerator::randomInt(int low, int high) {
    const auto range = static_cast<std::uint32_t>(high - low) + 1u;
    return low + static_cast<int>(rng_() % range);
}

double WorkloadGenerator::randomReal(double low, double high) {
    return low + (high - low) * (static_cast<double>(rng_()) / 4294967296.0);  // [low, high)
}

double WorkloadGenerator::randomNormal(double mean, double deviation) {
    // Box-Muller transform.
    constexpr double kTwoPi = 6.283185307179586;
    const double u1 = 1.0 - randomReal(0.0, 1.0);  // (0, 1], safe for log
    const double u2 = randomReal(0.0, 1.0);
    return mean + deviation * std::sqrt(-2.0 * std::log(u1)) * std::cos(kTwoPi * u2);
}

double WorkloadGenerator::randomExponential(double mean) { return -mean * std::log(1.0 - randomReal(0.0, 1.0)); }

int WorkloadGenerator::clampCylinder(double value, int cylinders) const {
    return std::clamp(static_cast<int>(std::lround(value)), 0, cylinders - 1);
}

std::vector<int> WorkloadGenerator::cylindersFor(Pattern pattern, int count, int cylinders, int head) {
    const int last = cylinders - 1;
    std::vector<int> result;
    switch (pattern) {
        case Pattern::Uniform:
            for (int i = 0; i < count; ++i) result.push_back(randomInt(0, last));
            break;
        case Pattern::Clustered: {
            std::vector<double> centers(static_cast<std::size_t>(randomInt(1, 3)));
            for (double& center : centers) center = randomReal(0, last);
            const double spread = last * randomReal(0.01, 0.05);
            for (int i = 0; i < count; ++i) {
                const double center = centers[static_cast<std::size_t>(randomInt(0, static_cast<int>(centers.size()) - 1))];
                result.push_back(clampCylinder(randomNormal(center, spread), cylinders));
            }
            break;
        }
        case Pattern::Sequential: {
            // Mostly sorted access (e.g. reading a file block after block) with a few swaps.
            for (int i = 0; i < count; ++i) result.push_back(randomInt(0, last));
            std::sort(result.begin(), result.end());
            if (randomInt(0, 1) == 1) std::reverse(result.begin(), result.end());
            for (int swaps = count / 10; swaps > 0; --swaps) {
                // Two statements: argument evaluation order differs between compilers.
                const auto first = static_cast<std::size_t>(randomInt(0, count - 1));
                const auto second = static_cast<std::size_t>(randomInt(0, count - 1));
                std::swap(result[first], result[second]);
            }
            break;
        }
        case Pattern::EdgeHeavy:
            for (int i = 0; i < count; ++i) {
                const int band = std::max(1, last / 10);
                result.push_back(randomInt(0, 1) == 0 ? randomInt(0, band) : randomInt(last - band, last));
            }
            break;
        case Pattern::NearHead: {
            const double spread = last * randomReal(0.02, 0.10);
            for (int i = 0; i < count; ++i) {
                result.push_back(clampCylinder(randomNormal(head, spread), cylinders));
            }
            break;
        }
        case Pattern::kPatternCount: throw std::invalid_argument("invalid pattern");
    }
    return result;
}

std::vector<Time> WorkloadGenerator::arrivalTimes(int count, int cylinders) {
    std::vector<Time> arrivals(static_cast<std::size_t>(count), 0);
    if (randomReal(0, 1) >= config_.arrivalProbability) return arrivals;
    // Poisson-like arrivals: exponential gaps, the first request is present at time 0.
    const double meanGap = static_cast<double>(cylinders) / count * randomReal(0.3, 2.0);
    double time = 0.0;
    for (std::size_t i = 1; i < arrivals.size(); ++i) {
        time += randomExponential(meanGap);
        arrivals[i] = static_cast<Time>(time);
    }
    return arrivals;
}

Workload WorkloadGenerator::generate(Pattern pattern) {
    lastPattern_ = pattern;
    Workload workload;
    workload.name = "generated-" + toString(pattern);
    workload.cylinders = kDiskSizes[static_cast<std::size_t>(randomInt(0, static_cast<int>(kDiskSizes.size()) - 1))];
    workload.initialHead = randomInt(0, workload.lastCylinder());
    workload.initialDirection = randomInt(0, 1) == 0 ? Direction::Up : Direction::Down;

    const int count = randomInt(config_.minRequests, config_.maxRequests);
    const std::vector<int> cylinders = cylindersFor(pattern, count, workload.cylinders, workload.initialHead);
    const std::vector<Time> arrivals = arrivalTimes(count, workload.cylinders);
    for (int i = 0; i < count; ++i) {
        const auto index = static_cast<std::size_t>(i);
        workload.requests.push_back({i + 1, cylinders[index], arrivals[index]});
    }
    return workload;
}

Workload WorkloadGenerator::generateAny() {
    const int patternCount = static_cast<int>(Pattern::kPatternCount);
    return generate(static_cast<Pattern>(randomInt(0, patternCount - 1)));
}

Sample labelWorkload(const Workload& workload, const LabelingConfig& config) {
    const Simulator simulator(config.simulation);
    const std::vector<PolicyOutcome> outcomes = compareAllPolicies(workload, simulator, config.metrics);
    Sample sample;
    sample.workload = workload;
    sample.features = extractFeatures(workload);
    sample.label = static_cast<int>(bestOutcomeIndex(outcomes, config.objective));
    sample.scores = scoreOutcomes(outcomes, config.objective);
    return sample;
}

std::vector<Sample> buildDataset(int count, const GeneratorConfig& generatorConfig, const LabelingConfig& labeling) {
    WorkloadGenerator generator(generatorConfig);
    std::vector<Sample> samples;
    samples.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const Workload workload = generator.generateAny();
        Sample sample = labelWorkload(workload, labeling);
        sample.pattern = generator.lastPattern();
        samples.push_back(std::move(sample));
    }
    return samples;
}

void saveDatasetCsv(const std::string& path, const std::vector<Sample>& samples) {
    std::ofstream file(path);
    if (!file) throw std::runtime_error("cannot write '" + path + "'");
    for (std::size_t f = 0; f < kFeatureCount; ++f) file << featureName(f) << ',';
    file << "pattern,label";
    for (const std::string& name : policyNames()) file << ",score_" << name;
    file << '\n';
    for (const Sample& sample : samples) {
        for (const double value : sample.features) file << io::formatNumber(value, 5) << ',';
        file << toString(sample.pattern) << ',' << policyNames()[static_cast<std::size_t>(sample.label)];
        for (const double score : sample.scores) file << ',' << io::formatNumber(score, 5);
        file << '\n';
    }
}

}  // namespace disksim::ml
