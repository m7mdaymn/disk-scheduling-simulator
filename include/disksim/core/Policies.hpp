// The six classical disk-scheduling algorithms.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "disksim/core/SchedulingPolicy.hpp"

namespace disksim {

// First-Come, First-Served: serve requests in arrival order.
class FcfsPolicy final : public SchedulingPolicy {
public:
    std::string name() const override { return "FCFS"; }
    std::string description() const override { return "First-Come First-Served: requests in arrival order"; }
    Decision decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const override;
};

// Shortest Seek Time First: always go to the closest request (may starve far requests).
class SstfPolicy final : public SchedulingPolicy {
public:
    std::string name() const override { return "SSTF"; }
    std::string description() const override { return "Shortest Seek Time First: closest request next"; }
    Decision decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const override;
};

// SCAN (elevator): sweep to the END of the disk, then reverse.
class ScanPolicy final : public SchedulingPolicy {
public:
    std::string name() const override { return "SCAN"; }
    std::string description() const override { return "Elevator: sweep to the disk end, then reverse"; }
    Decision decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const override;
};

// C-SCAN: sweep to the end, jump back to the other end, sweep again in the same direction.
class CScanPolicy final : public SchedulingPolicy {
public:
    std::string name() const override { return "C-SCAN"; }
    std::string description() const override { return "Circular SCAN: sweep to the end, jump to the other end"; }
    Decision decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const override;
};

// LOOK: like SCAN but reverses at the LAST REQUEST instead of the disk end.
class LookPolicy final : public SchedulingPolicy {
public:
    std::string name() const override { return "LOOK"; }
    std::string description() const override { return "SCAN that reverses at the last request, not the disk end"; }
    Decision decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const override;
};

// C-LOOK: like C-SCAN but only travels as far as the last request, then jumps to the first.
class CLookPolicy final : public SchedulingPolicy {
public:
    std::string name() const override { return "C-LOOK"; }
    std::string description() const override { return "Circular LOOK: jump from the last request to the first"; }
    Decision decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const override;
};

using PolicyPtr = std::unique_ptr<SchedulingPolicy>;

// All six policies in the classic textbook order: FCFS, SSTF, SCAN, C-SCAN, LOOK, C-LOOK.
std::vector<PolicyPtr> makeAllPolicies();

// Case-insensitive lookup ("sstf", "c-look", "clook"); returns nullptr if unknown.
PolicyPtr makePolicy(const std::string& name);

// Names in the same order as makeAllPolicies(); used as class labels by the ML part.
const std::vector<std::string>& policyNames();

}  // namespace disksim
