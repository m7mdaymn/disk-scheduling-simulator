#include "PolicyHelpers.hpp"

namespace disksim::detail {

namespace {

bool isAhead(int cylinder, int position, Direction direction) {
    return direction == Direction::Up ? cylinder >= position : cylinder <= position;
}

int distance(int a, int b) { return a > b ? a - b : b - a; }

}  // namespace

std::optional<int> nearestAhead(const std::vector<Request>& ready, int position, Direction direction) {
    std::optional<int> best;
    for (const Request& request : ready) {
        if (!isAhead(request.cylinder, position, direction)) continue;
        if (!best || distance(request.cylinder, position) < distance(*best, position)) {
            best = request.cylinder;
        }
    }
    return best;
}

std::optional<int> farthestBehind(const std::vector<Request>& ready, int position, Direction direction) {
    std::optional<int> best;
    for (const Request& request : ready) {
        if (isAhead(request.cylinder, position, direction)) continue;
        if (!best || distance(request.cylinder, position) > distance(*best, position)) {
            best = request.cylinder;
        }
    }
    return best;
}

Direction directionToward(int from, int to, Direction current) {
    if (to > from) return Direction::Up;
    if (to < from) return Direction::Down;
    return current;
}

int edgeInDirection(Direction direction, int cylinders) {
    return direction == Direction::Up ? cylinders - 1 : 0;
}

}  // namespace disksim::detail
