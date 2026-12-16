#include <cstdlib>

#include "PolicyHelpers.hpp"
#include "disksim/core/Policies.hpp"

namespace disksim {

namespace {

// Tie rule when two requests are equally close: keep moving the way the head
// already goes (no needless reversal); if still tied, the earlier arrival wins.
bool isBetterCandidate(const Request& candidate, const Request& best, const HeadState& head) {
    const int candidateDistance = std::abs(candidate.cylinder - head.position);
    const int bestDistance = std::abs(best.cylinder - head.position);
    if (candidateDistance != bestDistance) return candidateDistance < bestDistance;

    const bool candidateAhead = (candidate.cylinder - head.position) * stepOf(head.direction) > 0;
    const bool bestAhead = (best.cylinder - head.position) * stepOf(head.direction) > 0;
    return candidateAhead && !bestAhead;  // otherwise keep `best` (earlier in arrival order)
}

}  // namespace

Decision SstfPolicy::decide(const HeadState& head, const std::vector<Request>& ready, int /*cylinders*/) const {
    const Request* closest = &ready.front();
    for (const Request& request : ready) {
        if (isBetterCandidate(request, *closest, head)) closest = &request;
    }
    return Decision::serve(*closest, detail::directionToward(head.position, closest->cylinder, head.direction));
}

}  // namespace disksim
