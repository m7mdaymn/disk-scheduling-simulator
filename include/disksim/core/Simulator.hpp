// The engine that moves the disk head according to a SchedulingPolicy.
//
// Loop:
//   1. admit requests whose arrival time has come
//   2. if nothing is ready -> the head idles until the next arrival
//   3. ask the policy for a Decision and move the head
//      - committed decisions (FCFS, SSTF) travel straight to their request
//      - sweep decisions (SCAN, LOOK, ...) stop early when a new request
//        arrives, so the policy can include it in the current sweep
//   4. record the served requests and the head movement
#pragma once

#include <vector>

#include "disksim/core/ScheduleResult.hpp"
#include "disksim/core/SchedulingPolicy.hpp"
#include "disksim/core/Types.hpp"

namespace disksim {

class Simulator {
public:
    explicit Simulator(SimulationOptions options = {}) : options_(options) {}

    ScheduleResult run(const SchedulingPolicy& policy, const Workload& workload) const;

    const SimulationOptions& options() const { return options_; }

private:
    SimulationOptions options_;
};

}  // namespace disksim
