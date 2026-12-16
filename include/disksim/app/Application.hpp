// The interactive console menu.
#pragma once

#include <istream>
#include <memory>
#include <ostream>

#include "disksim/app/Prompt.hpp"
#include "disksim/app/Settings.hpp"
#include "disksim/ml/Recommender.hpp"
#include "disksim/ml/Dataset.hpp"

namespace disksim::app {

class Application {
public:
    Application(AppSettings settings, std::istream& in, std::ostream& out);

    int run();  // returns the process exit code

private:
    void showMainMenu();
    bool handleChoice(int choice);  // false = exit

    void enterWorkload();
    void loadWorkload();
    void generateWorkload();
    void runOnePolicy();
    void compareAll();
    void recommendPolicy();
    void trainAndEvaluate();
    void exportResults();
    void editSettings();

    ml::PolicyRecommender& trainedRecommender();  // trains on first use
    void invalidateModel() { recommender_.reset(); }

    AppSettings settings_;
    Prompt prompt_;
    std::ostream& out_;
    Workload workload_;
    ml::WorkloadGenerator generator_;
    std::unique_ptr<ml::PolicyRecommender> recommender_;
};

// A small default workload so every menu option works immediately.
Workload defaultWorkload();

}  // namespace disksim::app
