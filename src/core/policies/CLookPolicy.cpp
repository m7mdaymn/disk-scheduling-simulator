#include "PolicyHelpers.hpp"
#include "disksim/core/Policies.hpp"

namespace disksim {

// Like C-SCAN, but the sweep ends at the last request and the jump lands on
// the first request at the other side instead of the disk edge.
Decision CLookPolicy::decide(const HeadState& head, const std::vector<Request>& ready, int /*cylinders*/) const {
    if (const auto next = detail::nearestAhead(ready, head.position, head.direction)) {
        return Decision::seekTo(*next, head.direction);
    }
    // Ready is never empty here and nothing is ahead, so something is behind.
    const int restart = *detail::farthestBehind(ready, head.position, head.direction);
    return Decision::jumpTo(restart, head.direction);
}

}  // namespace disksim
