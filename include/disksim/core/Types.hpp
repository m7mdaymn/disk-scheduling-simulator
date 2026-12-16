// Basic data types shared by the whole simulator.
//
// Timing model (same idea as the CPU-scheduling lectures, where one time unit
// = one unit of CPU burst): moving the disk head by ONE cylinder takes ONE time
// unit. Rotational latency and transfer time are ignored, so
//     time spent seeking == seek distance.
#pragma once

#include <string>
#include <vector>

namespace disksim {

using Time = long long;

// Up = toward higher cylinder numbers, Down = toward cylinder 0.
enum class Direction { Up, Down };

Direction opposite(Direction direction);
int stepOf(Direction direction);  // +1 for Up, -1 for Down
std::string toString(Direction direction);

// One I/O request waiting in the disk queue.
struct Request {
    int id = 0;        // 1-based, the order in which the request was written in the input
    int cylinder = 0;  // track the head must reach
    Time arrival = 0;  // time the request enters the queue (0 = already waiting at start)
};

// A complete scenario: disk geometry + head state + request queue.
struct Workload {
    std::string name = "workload";
    int cylinders = 200;  // valid cylinders: 0 .. cylinders-1
    int initialHead = 0;
    Direction initialDirection = Direction::Up;
    std::vector<Request> requests;

    int lastCylinder() const { return cylinders - 1; }
    bool hasArrivals() const;  // true if any request arrives after time 0

    // Throws std::invalid_argument with a readable message if the workload is unusable.
    void validate() const;
};

// Options that change how the head movement is counted.
struct SimulationOptions {
    // C-SCAN / C-LOOK return the head to the other end without serving.
    // true  -> that return jump is added to seek distance and time (Silberschatz style)
    // false -> the jump is shown on the chart but not counted
    bool countReturnJump = true;
};

}  // namespace disksim
