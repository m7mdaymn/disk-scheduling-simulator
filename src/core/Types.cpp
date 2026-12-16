#include "disksim/core/Types.hpp"

#include <stdexcept>
#include <string>

namespace disksim {

Direction opposite(Direction direction) {
    return direction == Direction::Up ? Direction::Down : Direction::Up;
}

int stepOf(Direction direction) { return direction == Direction::Up ? +1 : -1; }

std::string toString(Direction direction) { return direction == Direction::Up ? "up" : "down"; }

bool Workload::hasArrivals() const {
    for (const Request& request : requests) {
        if (request.arrival > 0) return true;
    }
    return false;
}

void Workload::validate() const {
    if (cylinders < 2) {
        throw std::invalid_argument("disk must have at least 2 cylinders");
    }
    if (initialHead < 0 || initialHead > lastCylinder()) {
        throw std::invalid_argument("head position " + std::to_string(initialHead) +
                                    " is outside 0.." + std::to_string(lastCylinder()));
    }
    if (requests.empty()) {
        throw std::invalid_argument("request queue is empty");
    }
    for (const Request& request : requests) {
        if (request.cylinder < 0 || request.cylinder > lastCylinder()) {
            throw std::invalid_argument("request #" + std::to_string(request.id) + " (cylinder " +
                                        std::to_string(request.cylinder) + ") is outside 0.." +
                                        std::to_string(lastCylinder()));
        }
        if (request.arrival < 0) {
            throw std::invalid_argument("request #" + std::to_string(request.id) +
                                        " has a negative arrival time");
        }
    }
}

}  // namespace disksim
