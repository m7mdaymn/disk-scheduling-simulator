#include "disksim/io/MlView.hpp"

#include <algorithm>
#include <string>

#include "disksim/core/Policies.hpp"
#include "disksim/io/TextTable.hpp"

namespace disksim::io {

namespace {

std::string percent(double fraction) { return formatNumber(fraction * 100.0, 1) + "%"; }

}  // namespace

void printEvaluation(std::ostream& out, const ml::EvaluationReport& report, const ml::RecommenderConfig& config) {
    out << "  Objective (what \"best\" means): " << toString(config.labeling.objective) << '\n'
        << "  Return jump counted          : " << (config.labeling.simulation.countReturnJump ? "yes" : "no") << '\n'
        << "  Data set                     : " << config.sampleCount << " generated workloads, seed "
        << config.generator.seed << '\n'
        << "  Train / test split           : " << report.trainSize << " / " << report.testSize << "\n\n";

    if (!report.crossValidation.empty()) {
        out << "  Choosing k by " << config.folds << "-fold cross-validation (share of optimal picks):\n";
        TextTable table({"k", "Validation optimal rate"});
        for (const auto& [k, rate] : report.crossValidation) {
            table.addRow({std::to_string(k), percent(rate) + (k == report.chosenK ? "  <== chosen" : "")});
        }
        table.print(out);
        out << '\n';
    } else {
        out << "  k fixed by settings: " << report.chosenK << "\n\n";
    }

    out << "  Results on the held-out test set (never seen during training):\n"
        << "    Exact match with measured best policy : " << percent(report.accuracy) << '\n'
        << "    Optimal pick (ties count, e.g. SCAN=LOOK): " << percent(report.optimalRate) << '\n'
        << "    Average regret vs. best policy         : " << formatNumber(report.meanRegretPercent) << "%\n\n";

    out << "  Baselines - always using one fixed policy on the same test set:\n";
    TextTable baselines({"Strategy", "Optimal rate"});
    baselines.addRow({"k-NN recommender (k=" + std::to_string(report.chosenK) + ")", percent(report.optimalRate)});
    for (const auto& [policy, rate] : report.fixedPolicyOptimalRate) baselines.addRow({"always " + policy, percent(rate)});
    baselines.print(out);

    out << "\n  Confusion matrix (rows = measured best, columns = predicted):\n";
    std::vector<std::string> header = {"best \\ pred"};
    for (const std::string& name : policyNames()) header.push_back(name);
    TextTable confusion(header);
    for (std::size_t actual = 0; actual < report.confusion.size(); ++actual) {
        std::vector<std::string> row = {policyNames()[actual]};
        for (const int count : report.confusion[actual]) row.push_back(std::to_string(count));
        confusion.addRow(row);
    }
    confusion.print(out);
}

void printRecommendation(std::ostream& out, const ml::Recommendation& recommendation,
                         const ml::PolicyRecommender& recommender) {
    out << "  Features of this queue:\n";
    TextTable features({"Feature", "Value"});
    for (std::size_t f = 0; f < ml::kFeatureCount; ++f) {
        features.addRow({ml::featureName(f), formatNumber(recommendation.features[f], 3)});
    }
    features.print(out);

    out << "\n  " << recommendation.prediction.neighbors.size() << " nearest training workloads:\n";
    TextTable neighbors({"#", "Distance", "Pattern", "Requests", "Best policy"});
    int rank = 0;
    for (const ml::Neighbor& neighbor : recommendation.prediction.neighbors) {
        const ml::Sample& sample = recommender.trainingSet()[neighbor.index];
        neighbors.addRow({std::to_string(++rank), formatNumber(neighbor.distance, 3), ml::toString(sample.pattern),
                          std::to_string(sample.workload.requests.size()),
                          policyNames()[static_cast<std::size_t>(neighbor.label)]});
    }
    neighbors.print(out);

    out << "\n  >>> ML RECOMMENDATION: " << recommendation.policy << "  (vote share "
        << percent(recommendation.confidence) << ")\n";
}

void printVerification(std::ostream& out, const ml::Verification& verification) {
    out << "  Recommended policy     : " << verification.recommended << '\n'
        << "  Measured best (exact)  : " << verification.measuredBest << '\n'
        << "  Same policy?           : " << (verification.exactMatch ? "YES" : "no") << '\n'
        << "  As good as the best?   : " << (verification.optimal ? "YES" : "no") << '\n'
        << "  Score gap to the best  : " << formatNumber(verification.regretPercent) << "%\n"
        << "  (The classical simulation decides; the recommendation is only a hint.)\n";
}

}  // namespace disksim::io
