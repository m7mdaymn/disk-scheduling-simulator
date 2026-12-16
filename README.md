# Disk Scheduling Simulator

**Operating Systems (CSE353), Fall 2026/2027, Project 6**
May University in Cairo, Faculty of Engineering, Computer Engineering Program

A C++17 console program that:

1. **Simulates the six classical disk-scheduling algorithms**: FCFS, SSTF, SCAN, C-SCAN, LOOK and C-LOOK.
2. **Shows the head movement** with text charts in the console and textbook-style SVG charts.
3. **Measures each schedule**: seek distance, waiting time, starvation and fairness.
4. **Compares every policy on the same request queue.**
5. **Adds a k-NN machine-learning recommender**, written from scratch. It suggests which existing policy should work best for a queue. The suggestion is then checked against the measured best policy.

The code uses only the C++ standard library, like the lecture examples. It builds with `g++` on Linux and with Visual Studio on Windows.

---

## 1. Requirements → where they are

| Project brief asks for | Where in the code | How to show it |
|---|---|---|
| FCFS, SSTF, SCAN, C-SCAN, LOOK, C-LOOK | `src/core/policies/*.cpp` (one file per algorithm) | menu **4**, or `--demo` Part 1 |
| Show disk-head movement | `src/io/ConsoleView.cpp` (text chart), `src/io/Export.cpp` (SVG) | menu **4** / **8**, `--demo --export` |
| Seek distance, waiting time | `src/core/Metrics.cpp` | every run prints them |
| Starvation / fairness | `Metrics`: max wait, wait std-dev, Jain index, starved count | `--demo` Part 3 (`data/starvation_sstf.txt`) |
| Compare every policy on the same queues | `src/core/Comparison.cpp` | menu **5**, `--demo` Part 2 |
| k-NN recommends an existing policy | `src/ml/*` (features, k-NN, data set, evaluation) | menu **6** / **7**, `--demo` Part 5 |
| Features: locality, queue length, cylinder spread | `src/ml/Features.cpp` (10 features) | menu **6** prints them |
| Show recommendation separately, check vs. measured best | `PolicyRecommender::recommend()` then `verify()` | menu **6**, `--demo` summary table |

---

## 2. Build and run

### Linux (as in the lectures)
```bash
cd DiskSchedulingSimulator
make            # builds bin/disksim and bin/disksim_tests
make test       # runs the 22 unit tests
make demo       # full scripted demo + CSV/SVG export into results/
make run        # interactive menu
```

### Windows (Visual Studio 2022, "Desktop development with C++")
```bat
build.bat test
bin\disksim.exe
```

### Any platform with CMake
```bash
cmake -S . -B build && cmake --build build --config Release
ctest --test-dir build -C Release
```

---

## 3. Using the program

### Interactive menu (`disksim`)
```
 1) Enter a workload manually         6) ML: recommend a policy (k-NN)
 2) Load a workload file              7) ML: train and evaluate the recommender
 3) Generate a random workload        8) Export results (CSV + SVG charts)
 4) Run ONE algorithm                 9) Settings
 5) Compare ALL algorithms            0) Exit
```

### Command line
```
disksim --demo [--export [DIR]]       walk through every requirement (best for the presentation)
disksim --file data/textbook.txt      compare all six policies on a file
disksim --file data/textbook.txt --policy C-LOOK
disksim --evaluate                    train + evaluate the k-NN recommender

--no-jump            do not count the C-SCAN / C-LOOK return jump
--objective X        seek | wait | balanced (default) - what "best policy" means
--threshold N        starvation threshold (default 2 x cylinders)
--k N                fixed k (default: chosen by 5-fold cross-validation)
--samples N          training workloads (default 3000)   --seed N (default 2026)
```

### Workload file format (`data/*.txt`)
```
# comments start with '#'
name       textbook
cylinders  200                         # cylinders 0..199
head       53
direction  up                          # up | down
requests   98 183 37 122 14 124 65 67
arrivals   0 0 0 0 0 0 0 0             # optional: time each request arrives
```

Sample files: `textbook`, `clustered`, `sequential`, `edge_heavy`, `random_arrivals`, `starvation_sstf`.

---

## 4. Project structure

```
DiskSchedulingSimulator/
├── include/disksim/           public headers (same layout as src/)
├── src/
│   ├── main.cpp               entry point: reads the command line, starts a mode
│   ├── core/                  OS part (no printing, no ML)
│   │   ├── Types.cpp          Request, Workload, Direction, validation
│   │   ├── Simulator.cpp      engine that moves the head and records the schedule
│   │   ├── Metrics.cpp        seek / waiting / fairness / starvation measures
│   │   ├── Comparison.cpp     run all policies, score them, pick the best
│   │   └── policies/          one file per algorithm + shared helpers + factory
│   ├── ml/                    ML add-on (uses core, never changes it)
│   │   ├── Features.cpp       workload -> 10 numbers
│   │   ├── KnnClassifier.cpp  k-NN + feature standardisation, from scratch
│   │   ├── Dataset.cpp        workload generator (5 patterns) + labelling
│   │   ├── Evaluation.cpp     train/test split, cross-validation, baselines
│   │   └── Recommender.cpp    train / recommend / verify facade
│   ├── io/                    console tables, text charts, CSV/SVG export, file parsing
│   └── app/                   interactive menu, demo, command line, safe input
├── tests/                     22 unit tests (small built-in test framework)
├── data/                      sample workloads
├── docs/                      report (.docx/.pdf), slides (.pptx), figures, demo output, generators,
│                              PROJECT_EXPLAINED_AR.md (full line-by-line explanation, in Arabic)
├── Makefile  CMakeLists.txt  build.bat
└── results/                   created by --export (CSV + SVG charts)
```

**Design.** Every algorithm implements one small interface:

```cpp
class SchedulingPolicy {
    virtual Decision decide(const HeadState& head, const std::vector<Request>& ready, int cylinders) const = 0;
};
```

A policy only answers "where should the head go next?". The `Simulator` does the rest for every policy in the same way: moving the head, keeping time, admitting arriving requests and recording what was served. As a result each algorithm is only 5–15 lines, and all of them are measured the same way.

---

## 5. Model and definitions

| Term | Definition used |
|---|---|
| Time | moving the head 1 cylinder = 1 time unit (rotation and transfer time ignored) |
| Seek distance | total cylinders the head travels |
| Waiting time | time the request is served − time it arrived |
| Starved request | waited longer than the threshold (default 2 × cylinders, the longest a SCAN request can wait) |
| Fairness | standard deviation of waits, and Jain's index (Σw)² / (n·Σw²) where 1.0 means equal waits |
| Return jump | C-SCAN/C-LOOK wrap-around; counted by default (Silberschatz), `--no-jump` to exclude |
| SCAN vs LOOK | SCAN travels to the disk edge (0 or max) before reversing; LOOK reverses at the last request |
| Ties | SSTF: equally close requests → keep the current direction, then earlier arrival |
| Arrivals | sweep policies re-plan when a request arrives mid-move; FCFS/SSTF finish their current seek first |

**Textbook check** (head 53, queue 98 183 37 122 14 124 65 67, 0..199). All of these are covered by the unit tests:

| FCFS | SSTF | SCAN ↓ | SCAN ↑ | C-SCAN ↑ | LOOK ↑ | LOOK ↓ | C-LOOK ↑ |
|---|---|---|---|---|---|---|---|
| 640 | 236 | 236 | 331 | 382 (183 no jump) | 299 | 208 | 322 (153 no jump) |

---

## 6. ML add-on: k-NN policy recommender

1. **Data:** generate 3000 workloads from 5 patterns (uniform, clustered, sequential, edge-heavy, near-head), 5–40 requests each, on disks of 200–5000 cylinders. 30% of them have arrival times.
2. **Labels:** run all six classical policies on each workload. The label is the policy that measured best for the chosen objective (`balanced` = 50% seek + 25% average wait + 25% worst wait).
3. **Features (10):** queue length, cylinder spread, clustering, order locality, monotonicity, head position, share of requests ahead, head position within the request range, gap to the disk edge, arrival spread. All are standardised (mean 0, sd 1).
4. **Model:** k-NN with Euclidean distance and 1/distance-weighted votes. k is chosen by 5-fold cross-validation on the training set. The model is tested on a 25% hold-out set it never saw.
5. **Safety:** the recommendation is shown first as a hint. Then `verify()` runs the classical simulation and reports whether the hint matches the measured best. The ML part never changes any classical result, and a unit test checks this.

Results (seed 2026, 750 test workloads):

| Objective | k | Exact match | Optimal pick* | Mean regret | Best fixed policy |
|---|---|---|---|---|---|
| balanced | 7 | 70.9% | **76.1%** | 3.3% | always LOOK 68.7% |
| seek | 9 | 66.8% | **75.9%** | 3.7% | always LOOK 70.1% |
| wait | 7 | 72.9% | **75.6%** | 5.2% | always SSTF 66.4% |
| balanced, `--no-jump` | 21 | 93.5% | 96.1% | 0.6% | always C-LOOK **96.7%** |

\* "Optimal pick" counts ties as correct. For example, on a queue where SCAN and LOOK give the same result, recommending either one is optimal.

**Where it does not help.** If the return jump is not counted, C-LOOK is almost always best. The recommender then adds nothing over "always C-LOOK". The demo also shows unseen queues where the recommendation is clearly worse than the best policy.

---

## 7. Limitations

- Only seek time is modelled, not rotational latency or transfer time.
- C-SCAN and C-LOOK always sweep in the initial direction.
- The training data is synthetic. Real disk traces could give different labels.
- The random generator is written by hand on top of `std::mt19937`, so g++ and MSVC should give the same data set. The ML numbers above were measured with MSVC; on Linux they may differ by a fraction of a percent if `log`/`cos` round differently.
