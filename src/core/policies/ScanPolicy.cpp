#include "PolicyHelpers.hpp"
#include "disksim/core/Policies.hpp"

namespace disksim {

// Serve everything in the current direction, then continue to the disk edge and reverse.
Decision ScanPolicy::decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const {
    if (const auto next = detail::nearestAhead(ready, head.position, head.direction)) {
        return Decision::seekTo(*next, head.direction);
    }
    // Nothing left ahead: travel to the edge (or turn around if already there).
    const int edge = detail::edgeInDirection(head.direction, cylinders);
    return Decision::seekTo(edge, opposite(head.direction));
}

}  // namespace disksim
