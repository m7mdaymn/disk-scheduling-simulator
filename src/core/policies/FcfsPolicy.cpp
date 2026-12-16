#include "PolicyHelpers.hpp"
#include "disksim/core/Policies.hpp"

namespace disksim {

// `ready` is already in arrival order, so FCFS simply takes the first request.
Decision FcfsPolicy::decide(const HeadState& head, const std::vector<Request>& ready, int /*cylinders*/) const {
    const Request& next = ready.front();
    return Decision::serve(next, detail::directionToward(head.position, next.cylinder, head.direction));
}

}  // namespace disksim
