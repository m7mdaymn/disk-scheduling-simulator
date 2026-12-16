// Printing for the ML add-on, kept apart from the ML code itself.
#pragma once

#include <ostream>

#include "disksim/ml/Recommender.hpp"

namespace disksim::io {

void printEvaluation(std::ostream& out, const ml::EvaluationReport& report, const ml::RecommenderConfig& config);

// Shows the hint and its evidence (features + nearest neighbours) WITHOUT the measured result.
void printRecommendation(std::ostream& out, const ml::Recommendation& recommendation,
                         const ml::PolicyRecommender& recommender);

// Shows the check against the classical simulation.
void printVerification(std::ostream& out, const ml::Verification& verification);

}  // namespace disksim::io
