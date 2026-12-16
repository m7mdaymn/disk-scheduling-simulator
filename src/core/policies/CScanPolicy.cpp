#include "PolicyHelpers.hpp"
#include "disksim/core/Policies.hpp"

namespace disksim {

// Serve only while moving in the initial direction. At the edge, jump to the
// opposite edge without serving and start the next sweep from there.
Decision CScanPolicy::decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const {
    if (const auto next = detail::nearestAhead(ready, head.position, head.direction)) {
        return Decision::seekTo(*next, head.direction);
    }
    const int edge = detail::edgeInDirection(head.direction, cylinders);
    if (head.position != edge) {
        return Decision::seekTo(edge, head.direction);
    }
    const int startEdge = detail::edgeInDirection(opposite(head.direction), cylinders);
    return Decision::jumpTo(startEdge, head.direction);
}

}  // namespace disksim
