#include "PolicyHelpers.hpp"
#include "disksim/core/Policies.hpp"

namespace disksim {

// Like SCAN, but turn around as soon as there is nothing more to serve ahead.
Decision LookPolicy::decide(const HeadState& head, const std::vector<Request>& ready, int /*cylinders*/) const {
    if (const auto next = detail::nearestAhead(ready, head.position, head.direction)) {
        return Decision::seekTo(*next, head.direction);
    }
    // Every ready request is behind the head: reverse in place (zero distance).
    return Decision::seekTo(head.position, opposite(head.direction));
}

}  // namespace disksim
