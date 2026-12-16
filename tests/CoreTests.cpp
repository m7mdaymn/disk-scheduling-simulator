// Checks every algorithm against the classic textbook example
// (Silberschatz, Operating System Concepts: queue 98 183 37 122 14 124 65 67,
// head at 53, cylinders 0..199) and checks general correctness properties.
#include <algorithm>
#include <random>
#include <set>

#include "TestFramework.hpp"
#include "disksim/core/Comparison.hpp"
#include "disksim/core/Metrics.hpp"
#include "disksim/core/Policies.hpp"
#include "disksim/core/Simulator.hpp"
#include "disksim/io/WorkloadFile.hpp"

// Folder with the sample workloads; CMake passes an absolute path, `make` runs from the project root.
#ifndef DISKSIM_DATA_DIR
#define DISKSIM_DATA_DIR "data"
#endif

using namespace disksim;

namespace {

Workload textbook(Direction direction) {
    Workload workload;
    workload.name = "textbook";
    workload.cylinders = 200;
    workload.initialHead = 53;
    workload.initialDirection = direction;
    workload.requests = io::makeRequests({98, 183, 37, 122, 14, 124, 65, 67});
    return workload;
}

ScheduleResult run(const std::string& policy, const Workload& workload, bool countJump = true) {
    return Simulator(SimulationOptions{countJump}).run(*makePolicy(policy), workload);
}

std::string order(const ScheduleResult& result) {
    std::string text;
    for (const int cylinder : result.serviceOrderCylinders()) text += std::to_string(cylinder) + " ";
    return text;
}

}  // namespace

TEST("FCFS textbook: 640 cylinders, arrival order") {
    const ScheduleResult result = run("FCFS", textbook(Direction::Up));
    CHECK_EQ(result.totalSeekDistance(), 640LL);
    CHECK_EQ(order(result), std::string("98 183 37 122 14 124 65 67 "));
}

TEST("FCFS waiting times equal cumulative seek (no arrivals)") {
    const Workload workload = textbook(Direction::Up);
    const ScheduleResult result = run("FCFS", workload);
    const Metrics metrics = computeMetrics(result, workload);
    CHECK_EQ(result.services[0].waitingTime, 45LL);
    CHECK_EQ(result.services[7].waitingTime, 640LL);
    CHECK_EQ(metrics.averageWait, 392.25);
    CHECK_EQ(metrics.maxWait, 640LL);
}

TEST("SSTF textbook: 236 cylinders") {
    const ScheduleResult result = run("SSTF", textbook(Direction::Up));
    CHECK_EQ(result.totalSeekDistance(), 236LL);
    CHECK_EQ(order(result), std::string("65 67 37 14 98 122 124 183 "));
}

TEST("SCAN textbook moving down: 236 cylinders (goes to 0)") {
    const ScheduleResult result = run("SCAN", textbook(Direction::Down));
    CHECK_EQ(result.totalSeekDistance(), 236LL);
    CHECK_EQ(order(result), std::string("37 14 65 67 98 122 124 183 "));
}

TEST("SCAN moving up: 331 cylinders (goes to 199)") {
    CHECK_EQ(run("SCAN", textbook(Direction::Up)).totalSeekDistance(), 331LL);
}

TEST("C-SCAN moving up: 382 with return jump, 183 without") {
    const ScheduleResult counted = run("C-SCAN", textbook(Direction::Up), true);
    CHECK_EQ(counted.totalSeekDistance(), 382LL);
    CHECK_EQ(order(counted), std::string("65 67 98 122 124 183 14 37 "));
    CHECK_EQ(run("C-SCAN", textbook(Direction::Up), false).totalSeekDistance(), 183LL);
}

TEST("LOOK: 299 moving up, 208 moving down") {
    CHECK_EQ(run("LOOK", textbook(Direction::Up)).totalSeekDistance(), 299LL);
    CHECK_EQ(run("LOOK", textbook(Direction::Down)).totalSeekDistance(), 208LL);
}

TEST("C-LOOK moving up: 322 with return jump, 153 without") {
    const ScheduleResult counted = run("C-LOOK", textbook(Direction::Up), true);
    CHECK_EQ(counted.totalSeekDistance(), 322LL);
    CHECK_EQ(order(counted), std::string("65 67 98 122 124 183 14 37 "));
    CHECK_EQ(run("C-LOOK", textbook(Direction::Up), false).totalSeekDistance(), 153LL);
}

TEST("Every policy serves every request exactly once (random workloads, with arrivals)") {
    std::mt19937 rng(7);
    for (int trial = 0; trial < 400; ++trial) {
        Workload workload;
        workload.cylinders = std::uniform_int_distribution<int>(2, 1000)(rng);
        workload.initialHead = std::uniform_int_distribution<int>(0, workload.lastCylinder())(rng);
        workload.initialDirection = trial % 2 ? Direction::Up : Direction::Down;
        const int count = std::uniform_int_distribution<int>(1, 30)(rng);
        for (int i = 1; i <= count; ++i) {
            const int cylinder = std::uniform_int_distribution<int>(0, workload.lastCylinder())(rng);
            const Time arrival = trial % 3 == 0 ? std::uniform_int_distribution<int>(0, 2000)(rng) : 0;
            workload.requests.push_back({i, cylinder, arrival});
        }
        for (const PolicyPtr& policy : makeAllPolicies()) {
            const ScheduleResult result = Simulator().run(*policy, workload);
            std::set<int> served;
            for (const ServiceRecord& service : result.services) {
                served.insert(service.request.id);
                CHECK(service.waitingTime >= 0);
                CHECK(service.completionTime >= service.request.arrival);
            }
            CHECK_EQ(served.size(), workload.requests.size());
            // The head path must be continuous.
            int position = workload.initialHead;
            for (const HeadMove& move : result.moves) {
                CHECK_EQ(move.from, position);
                CHECK(move.to >= 0 && move.to <= workload.lastCylinder());
                position = move.to;
            }
        }
    }
}

TEST("Head idles until a late request arrives") {
    Workload workload;
    workload.initialHead = 50;
    workload.requests = {{1, 50, 30}};
    for (const PolicyPtr& policy : makeAllPolicies()) {
        const ScheduleResult result = Simulator().run(*policy, workload);
        CHECK_EQ(result.services.at(0).completionTime, 30LL);
        CHECK_EQ(result.services.at(0).waitingTime, 0LL);
        CHECK_EQ(result.totalSeekDistance(), 0LL);
    }
}

TEST("SSTF starves a far request under a steady local stream; SCAN does not") {
    const Workload workload = io::loadWorkload(DISKSIM_DATA_DIR "/starvation_sstf.txt");
    const Metrics sstf = computeMetrics(run("SSTF", workload), workload);
    const Metrics scan = computeMetrics(run("SCAN", workload), workload);
    CHECK(sstf.maxWait > 2 * scan.maxWait);
    CHECK(sstf.starvedCount > 0);
    CHECK_EQ(scan.starvedCount, 0);
}

TEST("Equal waits give Jain fairness 1.0") {
    Workload workload;
    workload.initialHead = 10;
    workload.requests = {{1, 10, 0}, {2, 10, 0}};
    const Metrics metrics = computeMetrics(run("FCFS", workload), workload);
    CHECK_EQ(metrics.fairnessIndex, 1.0);
}

TEST("Best policy selection handles ties and objectives") {
    const Workload workload = textbook(Direction::Down);
    const auto outcomes = compareAllPolicies(workload, Simulator());
    const std::size_t best = bestOutcomeIndex(outcomes, Objective::MinSeek);
    CHECK_EQ(outcomes[best].metrics.totalSeek, 208LL);  // LOOK moving down
    CHECK_EQ(outcomes[best].policyName, std::string("LOOK"));
    CHECK(!isOptimal(outcomes, 0, Objective::MinSeek));  // FCFS 640
}

TEST("Workload validation rejects bad input") {
    Workload workload = textbook(Direction::Up);
    workload.initialHead = 200;
    CHECK_THROWS(workload.validate());
    workload.initialHead = 53;
    workload.requests.push_back({9, -1, 0});
    CHECK_THROWS(workload.validate());
    CHECK_THROWS(io::parseNumberList("12 abc"));
    CHECK_THROWS(io::parseDirection("sideways"));
    CHECK_THROWS(io::makeRequests({1, 2}, {0}));
}

TEST("Workload files load and policy names resolve") {
    const Workload workload = io::loadWorkload(DISKSIM_DATA_DIR "/textbook.txt");
    CHECK_EQ(workload.initialHead, 53);
    CHECK_EQ(workload.requests.size(), std::size_t{8});
    CHECK(makePolicy("c_look") != nullptr);
    CHECK(makePolicy("cscan") != nullptr);
    CHECK(makePolicy("random") == nullptr);
    CHECK_EQ(policyNames().size(), std::size_t{6});
}
