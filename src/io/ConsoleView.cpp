#include "disksim/io/ConsoleView.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>

#include "disksim/io/TextTable.hpp"

namespace disksim::io {

namespace {

std::string joinCylinders(int start, const std::vector<int>& cylinders) {
    std::ostringstream out;
    out << start;
    for (const int cylinder : cylinders) out << " -> " << cylinder;
    return out.str();
}

// Ids of the requests served when the head finished `move` (e.g. "#3 #5").
std::string servedAtEndOf(const HeadMove& move, const ScheduleResult& result) {
    std::string ids;
    for (const ServiceRecord& service : result.services) {
        if (service.completionTime == move.endTime && service.request.cylinder == move.to) {
            ids += (ids.empty() ? "" : " ") + std::string("#") + std::to_string(service.request.id);
        }
    }
    return ids;
}

class HeadChart {
public:
    HeadChart(const Workload& workload, int width) : workload_(workload), width_(std::max(20, width)) {}

    void print(std::ostream& out, const ScheduleResult& result) const {
        out << "  Head movement - " << result.policyName
            << "   ('-' seek, '~' counted jump, '.' uncounted jump, 'o' head stop)\n";
        out << "      time   cyl   " << axisLabels() << "\n";

        std::string startRow(static_cast<std::size_t>(width_), ' ');
        startRow[static_cast<std::size_t>(column(result.initialHead))] = 'o';
        printRow(out, 0, result.initialHead, startRow, "start");

        for (const HeadMove& move : result.moves) {
            std::string served = servedAtEndOf(move, result);
            if (move.kind == MoveKind::Jump) served = "jump" + (served.empty() ? "" : ", served " + served);
            else if (!served.empty()) served = "served " + served;
            printRow(out, move.endTime, move.to, drawMove(move), served);
        }
    }

private:
    // "0" above the first chart column, the last cylinder number ending above the last one.
    std::string axisLabels() const {
        std::string labels(static_cast<std::size_t>(width_), ' ');
        labels[0] = '0';
        const std::string last = std::to_string(workload_.lastCylinder());
        labels.replace(labels.size() - last.size(), last.size(), last);
        return labels;
    }

    int column(int cylinder) const {
        return static_cast<int>(static_cast<long long>(cylinder) * (width_ - 1) / workload_.lastCylinder());
    }

    std::string drawMove(const HeadMove& move) const {
        std::string row(static_cast<std::size_t>(width_), ' ');
        const char line = move.kind == MoveKind::Seek ? '-' : (move.counted ? '~' : '.');
        const int a = std::min(column(move.from), column(move.to));
        const int b = std::max(column(move.from), column(move.to));
        for (int c = a; c <= b; ++c) row[static_cast<std::size_t>(c)] = line;
        row[static_cast<std::size_t>(column(move.to))] = 'o';
        return row;
    }

    static void printRow(std::ostream& out, Time time, int cylinder, const std::string& row,
                         const std::string& note) {
        out << "  " << std::setw(8) << time << std::setw(6) << cylinder << "  |" << row << "| " << note << '\n';
    }

    const Workload& workload_;
    int width_;
};

}  // namespace

void printWorkload(std::ostream& out, const Workload& workload) {
    out << "  Workload  : " << workload.name << '\n'
        << "  Disk      : cylinders 0.." << workload.lastCylinder() << '\n'
        << "  Head      : " << workload.initialHead << " moving " << toString(workload.initialDirection) << '\n'
        << "  Requests  : " << workload.requests.size() << " ->";
    for (const Request& request : workload.requests) out << ' ' << request.cylinder;
    out << '\n';
    if (workload.hasArrivals()) {
        out << "  Arrivals  :";
        for (const Request& request : workload.requests) out << ' ' << request.arrival;
        out << '\n';
    }
}

void printSchedule(std::ostream& out, const ScheduleResult& result, const Metrics& metrics) {
    out << "  Service order (" << result.policyName << "): "
        << joinCylinders(result.initialHead, result.serviceOrderCylinders()) << "\n\n";

    TextTable table({"Order", "Request", "Cylinder", "Arrival", "Served at", "Waiting"});
    for (const ServiceRecord& service : result.services) {
        table.addRow({std::to_string(service.order), "#" + std::to_string(service.request.id),
                      std::to_string(service.request.cylinder), std::to_string(service.request.arrival),
                      std::to_string(service.completionTime), std::to_string(service.waitingTime)});
    }
    table.print(out);

    out << "\n  Total seek distance : " << metrics.totalSeek << " cylinders\n"
        << "  Average seek        : " << formatNumber(metrics.averageSeek) << " cylinders/request\n"
        << "  Average waiting time: " << formatNumber(metrics.averageWait) << " time units\n"
        << "  Max waiting time    : " << metrics.maxWait << " (starvation indicator)\n"
        << "  Wait std deviation  : " << formatNumber(metrics.waitStdDev) << " (lower = fairer)\n"
        << "  Fairness (Jain)     : " << formatNumber(metrics.fairnessIndex, 3) << " (1.000 = equal waits)\n"
        << "  Starved requests    : " << metrics.starvedCount << " (waited > " << metrics.starvationThreshold
        << ")\n"
        << "  Head reversals      : " << metrics.reversals << '\n';
}

void printHeadChart(std::ostream& out, const ScheduleResult& result, const Workload& workload, int width) {
    HeadChart(workload, width).print(out, result);
}

void printComparison(std::ostream& out, const std::vector<PolicyOutcome>& outcomes, Objective objective) {
    const std::size_t best = bestOutcomeIndex(outcomes, objective);
    const std::vector<double> scores = scoreOutcomes(outcomes, objective);

    TextTable table({"Policy", "Total seek", "Avg seek", "Avg wait", "Max wait", "Wait SD", "Jain", "Starved",
                     "Reversals", "Score", "Best"});
    for (std::size_t i = 0; i < outcomes.size(); ++i) {
        const Metrics& m = outcomes[i].metrics;
        std::string mark;
        if (i == best) mark = "<== BEST";
        else if (isOptimal(outcomes, i, objective)) mark = "(tie)";
        table.addRow({outcomes[i].policyName, std::to_string(m.totalSeek), formatNumber(m.averageSeek),
                      formatNumber(m.averageWait), std::to_string(m.maxWait), formatNumber(m.waitStdDev),
                      formatNumber(m.fairnessIndex, 3), std::to_string(m.starvedCount), std::to_string(m.reversals),
                      formatNumber(scores[i], 3), mark});
    }
    table.print(out);
    out << "\n  Best policy for objective \"" << toString(objective) << "\": " << outcomes[best].policyName
        << "\n";
}

}  // namespace disksim::io
