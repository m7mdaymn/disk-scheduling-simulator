// Small helpers shared by the policy implementations (internal header).
#pragma once

#include <optional>
#include <vector>

#include "disksim/core/Types.hpp"

namespace disksim::detail {

// Closest ready cylinder in `direction`, counting the current position as "ahead".
std::optional<int> nearestAhead(const std::vector<Request>& ready, int position, Direction direction);

// Ready cylinder farthest behind the head (lowest when moving Up, highest when moving Down).
std::optional<int> farthestBehind(const std::vector<Request>& ready, int position, Direction direction);

// Direction of travel from `from` to `to`; keeps `current` when they are equal.
Direction directionToward(int from, int to, Direction current);

// Cylinder at the end of the disk in `direction`.
int edgeInDirection(Direction direction, int cylinders);

}  // namespace disksim::detail
