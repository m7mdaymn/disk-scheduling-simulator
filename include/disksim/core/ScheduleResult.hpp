// What a simulation run produces: the order requests were served in and the
// exact path the disk head travelled.
#pragma once

#include <string>
#include <vector>

#include "disksim/core/Types.hpp"

namespace disksim {

enum class MoveKind {
    Seek,  // normal head movement (may serve requests on arrival)
    Jump   // C-SCAN / C-LOOK return to the other end, serves nothing on the way
};

// One straight piece of head movement.
struct HeadMove {
    int from = 0;
    int to = 0;
    Time startTime = 0;
    Time endTime = 0;
    MoveKind kind = MoveKind::Seek;
    bool counted = true;  // false only for an uncounted return jump

    int distance() const { return from > to ? from - to : to - from; }
    int countedDistance() const { return counted ? distance() : 0; }
};

// One request that has been served.
struct ServiceRecord {
    Request request;
    int order = 0;            // 1 = served first
    Time completionTime = 0;  // time the head reached the request
    Time waitingTime = 0;     // completionTime - arrival
};

struct ScheduleResult {
    std::string policyName;
    int initialHead = 0;
    std::vector<ServiceRecord> services;  // in service order
    std::vector<HeadMove> moves;          // in time order

    long long totalSeekDistance() const;
    Time finishTime() const;
    std::vector<int> serviceOrderCylinders() const;
};

}  // namespace disksim
