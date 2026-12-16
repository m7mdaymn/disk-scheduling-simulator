#include "disksim/core/Simulator.hpp"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <vector>

namespace disksim {

namespace {

// All mutable state of one run, kept together so each step is a small method.
class Run {
public:
    Run(const SchedulingPolicy& policy, const Workload& workload, const SimulationOptions& options)
        : policy_(policy), workload_(workload), options_(options), incoming_(workload.requests) {
        std::stable_sort(incoming_.begin(), incoming_.end(),
                         [](const Request& a, const Request& b) { return a.arrival < b.arrival; });
        head_ = {workload.initialHead, workload.initialDirection};
        result_.policyName = policy.name();
        result_.initialHead = workload.initialHead;
    }

    ScheduleResult execute() {
        // Every iteration either serves a request, moves the head or turns it.
        // A correct policy finishes far below this bound; it only guards against bugs.
        const std::size_t maxSteps = 16 * (incoming_.size() + 4);
        for (std::size_t step = 0; !finished(); ++step) {
            if (step > maxSteps) {
                throw std::logic_error("policy " + policy_.name() + " made no progress");
            }
            admitArrivals();
            if (ready_.empty()) {
                idleUntilNextArrival();
                continue;
            }
            apply(policy_.decide(head_, ready_, workload_.cylinders));
        }
        return std::move(result_);
    }

private:
    bool finished() const { return result_.services.size() == incoming_.size(); }

    void admitArrivals() {
        while (nextArrival_ < incoming_.size() && incoming_[nextArrival_].arrival <= time_) {
            ready_.push_back(incoming_[nextArrival_++]);
        }
    }

    bool moreArrivalsBefore(Time moment) const {
        return nextArrival_ < incoming_.size() && incoming_[nextArrival_].arrival < moment;
    }

    void idleUntilNextArrival() { time_ = incoming_[nextArrival_].arrival; }

    void apply(const Decision& decision) {
        if (decision.kind == Decision::Kind::Jump) {
            jumpTo(decision.target, decision.directionAfter);
            serveAllAtHead();
        } else if (decision.committedRequestId) {
            // FCFS / SSTF: travel straight to the chosen request.
            moveTo(decision.target);
            head_.direction = decision.directionAfter;
            serveRequest(*decision.committedRequestId);
        } else {
            sweepToward(decision);
        }
    }

    // Sweep policies: if a request arrives while the head is on its way, stop at
    // that moment so the policy can decide again (the new request may be closer).
    void sweepToward(const Decision& decision) {
        const Time arrivalTime = time_ + std::abs(decision.target - head_.position);
        if (moreArrivalsBefore(arrivalTime)) {
            const Time travel = incoming_[nextArrival_].arrival - time_;
            const int step = decision.target > head_.position ? +1 : -1;
            moveTo(head_.position + step * static_cast<int>(travel));
            return;
        }
        moveTo(decision.target);
        head_.direction = decision.directionAfter;
        serveAllAtHead();
    }

    void moveTo(int target) {
        if (target == head_.position) return;
        const Direction travel = target > head_.position ? Direction::Up : Direction::Down;
        HeadMove move{head_.position, target, time_, time_, MoveKind::Seek, true};
        time_ += move.distance();
        move.endTime = time_;
        result_.moves.push_back(move);
        head_ = {target, travel};
    }

    void jumpTo(int target, Direction directionAfter) {
        HeadMove move{head_.position, target, time_, time_, MoveKind::Jump, options_.countReturnJump};
        time_ += move.countedDistance();
        move.endTime = time_;
        result_.moves.push_back(move);
        head_ = {target, directionAfter};
    }

    void serveAllAtHead() {
        // `ready_` is in arrival order, so requests on the same cylinder are served FCFS.
        auto atHead = [this](const Request& r) { return r.cylinder == head_.position; };
        for (const Request& request : ready_) {
            if (atHead(request)) record(request);
        }
        ready_.erase(std::remove_if(ready_.begin(), ready_.end(), atHead), ready_.end());
    }

    void serveRequest(int requestId) {
        const auto it = std::find_if(ready_.begin(), ready_.end(),
                                     [requestId](const Request& r) { return r.id == requestId; });
        if (it == ready_.end()) {
            throw std::logic_error("policy " + policy_.name() + " chose a request that is not ready");
        }
        record(*it);
        ready_.erase(it);
    }

    void record(const Request& request) {
        const int order = static_cast<int>(result_.services.size()) + 1;
        result_.services.push_back({request, order, time_, time_ - request.arrival});
    }

    const SchedulingPolicy& policy_;
    const Workload& workload_;
    const SimulationOptions& options_;

    std::vector<Request> incoming_;  // all requests sorted by arrival
    std::size_t nextArrival_ = 0;    // first request of `incoming_` not yet admitted
    std::vector<Request> ready_;     // admitted, not yet served (arrival order)
    HeadState head_;
    Time time_ = 0;
    ScheduleResult result_;
};

}  // namespace

ScheduleResult Simulator::run(const SchedulingPolicy& policy, const Workload& workload) const {
    workload.validate();
    return Run(policy, workload, options_).execute();
}

}  // namespace disksim
