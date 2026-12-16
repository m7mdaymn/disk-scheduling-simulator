// Every user-adjustable option of the program in one place.
#pragma once

#include <string>

#include "disksim/core/Comparison.hpp"
#include "disksim/ml/Recommender.hpp"

namespace disksim::app {

struct AppSettings {
    SimulationOptions simulation;           // count the C-SCAN / C-LOOK return jump?
    MetricsOptions metrics;                 // starvation threshold
    Objective objective = Objective::Balanced;
    int knnK = 0;                           // 0 = choose by cross-validation
    int trainingSamples = 3000;
    unsigned seed = 2026;
    int chartWidth = 60;
    std::string dataDirectory = "data";
    std::string exportDirectory = "results";

    ml::RecommenderConfig recommenderConfig() const {
        ml::RecommenderConfig config;
        config.sampleCount = trainingSamples;
        config.k = knnK;
        config.generator.seed = seed;
        config.labeling.simulation = simulation;
        config.labeling.metrics = metrics;
        config.labeling.objective = objective;
        return config;
    }
};

}  // namespace disksim::app
