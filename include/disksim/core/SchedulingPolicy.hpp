// The interface every disk-scheduling algorithm implements.
//
// A policy never moves the head itself. The Simulator asks it "where should the
// head go next?" and the policy answers with a Decision. This keeps every
// algorithm small (one decide() function) and lets all of them share the same
// engine, metrics and charts.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "disksim/core/Types.hpp"

namespace disksim {

struct HeadState {
    int position = 0;
    Direction direction = Direction::Up;
};

struct Decision {
    enum class Kind {
        Seek,  // move to target; serve requests there
        Jump   // circular return (C-SCAN / C-LOOK); serves nothing on the way
    };

    Kind kind = Kind::Seek;
    int target = 0;                        // cylinder to move to
    Direction directionAfter = Direction::Up;  // head direction once target is reached

    // FCFS / SSTF pick ONE specific request and go straight to it.
    // Sweep policies (SCAN, LOOK, ...) leave this empty: the head may be
    // re-routed if a new request arrives, and serves every request at target.
    std::optional<int> committedRequestId;

    static Decision seekTo(int target, Direction after) { return {Kind::Seek, target, after, std::nullopt}; }
    static Decision serve(const Request& request, Direction after) {
        return {Kind::Seek, request.cylinder, after, request.id};
    }
    static Decision jumpTo(int target, Direction after) { return {Kind::Jump, target, after, std::nullopt}; }
};

class SchedulingPolicy {
public:
    virtual ~SchedulingPolicy() = default;

    virtual std::string name() const = 0;         // e.g. "C-SCAN"
    virtual std::string description() const = 0;  // one line, shown in the menu

    // Called only when at least one request is ready.
    // `ready` is ordered by arrival time (ties: by id), i.e. FCFS order.
    virtual Decision decide(const HeadState& head, const std::vector<Request>& ready,
                            int cylinders) const = 0;
};

}  // namespace disksim
