#include "disksim/io/Export.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "disksim/io/TextTable.hpp"

namespace disksim::io {

namespace {

std::ofstream openForWriting(const std::string& path) {
    std::ofstream file(path);
    if (!file) throw std::runtime_error("cannot write '" + path + "'");
    return file;
}

// "C-SCAN" -> "c-scan" for file names.
std::string fileNameFor(const std::string& policyName) {
    std::string name = policyName;
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return name;
}

// Maps cylinders and time onto SVG pixel coordinates.
class SvgCanvas {
public:
    SvgCanvas(int lastCylinder, Time lastTime) : lastCylinder_(lastCylinder), lastTime_(std::max<Time>(1, lastTime)) {}

    double x(int cylinder) const { return kLeft + kPlotWidth * cylinder / lastCylinder_; }
    double y(Time time) const { return kTop + kPlotHeight * static_cast<double>(time) / static_cast<double>(lastTime_); }

    static constexpr double kLeft = 60, kTop = 70, kPlotWidth = 760, kPlotHeight = 420;
    static constexpr double kWidth = kLeft + kPlotWidth + 40, kHeight = kTop + kPlotHeight + 40;

private:
    int lastCylinder_;
    Time lastTime_;
};

void writeSvgAxes(std::ostream& svg, const SvgCanvas& canvas, const Workload& workload) {
    const double axisY = SvgCanvas::kTop - 15;
    svg << "<line x1='" << canvas.x(0) << "' y1='" << axisY << "' x2='" << canvas.x(workload.lastCylinder())
        << "' y2='" << axisY << "' stroke='#444'/>\n";
    for (int i = 0; i <= 10; ++i) {
        const int cylinder = workload.lastCylinder() * i / 10;
        svg << "<line x1='" << canvas.x(cylinder) << "' y1='" << axisY - 4 << "' x2='" << canvas.x(cylinder)
            << "' y2='" << axisY + 4 << "' stroke='#444'/>"
            << "<text x='" << canvas.x(cylinder) << "' y='" << axisY - 8
            << "' font-size='11' text-anchor='middle' fill='#444'>" << cylinder << "</text>\n";
    }
    svg << "<text x='12' y='" << SvgCanvas::kTop + SvgCanvas::kPlotHeight / 2
        << "' font-size='12' fill='#444' transform='rotate(-90 12 " << SvgCanvas::kTop + SvgCanvas::kPlotHeight / 2
        << ")' text-anchor='middle'>time (1 unit = 1 cylinder moved)</text>\n";
}

}  // namespace

void exportComparisonCsv(const std::string& path, const std::vector<PolicyOutcome>& outcomes, Objective objective) {
    std::ofstream file = openForWriting(path);
    const std::vector<double> scores = scoreOutcomes(outcomes, objective);
    const std::size_t best = bestOutcomeIndex(outcomes, objective);
    file << "policy,total_seek,avg_seek,avg_wait,max_wait,wait_stddev,jain_fairness,starved,reversals,"
            "finish_time,score,is_best,service_order\n";
    for (std::size_t i = 0; i < outcomes.size(); ++i) {
        const Metrics& m = outcomes[i].metrics;
        std::ostringstream order;
        for (const int cylinder : outcomes[i].result.serviceOrderCylinders()) order << cylinder << ' ';
        file << outcomes[i].policyName << ',' << m.totalSeek << ',' << formatNumber(m.averageSeek) << ','
             << formatNumber(m.averageWait) << ',' << m.maxWait << ',' << formatNumber(m.waitStdDev) << ','
             << formatNumber(m.fairnessIndex, 4) << ',' << m.starvedCount << ',' << m.reversals << ','
             << m.finishTime << ',' << formatNumber(scores[i], 4) << ',' << (i == best ? 1 : 0) << ','
             << order.str() << '\n';
    }
}

void exportHeadPathsCsv(const std::string& path, const std::vector<PolicyOutcome>& outcomes) {
    std::ofstream file = openForWriting(path);
    file << "policy,step,from,to,start_time,end_time,kind,counted\n";
    for (const PolicyOutcome& outcome : outcomes) {
        int step = 0;
        for (const HeadMove& move : outcome.result.moves) {
            file << outcome.policyName << ',' << ++step << ',' << move.from << ',' << move.to << ','
                 << move.startTime << ',' << move.endTime << ',' << (move.kind == MoveKind::Jump ? "jump" : "seek")
                 << ',' << (move.counted ? 1 : 0) << '\n';
        }
    }
}

void exportServicesCsv(const std::string& path, const std::vector<PolicyOutcome>& outcomes) {
    std::ofstream file = openForWriting(path);
    file << "policy,order,request,cylinder,arrival,served_at,waiting\n";
    for (const PolicyOutcome& outcome : outcomes) {
        for (const ServiceRecord& service : outcome.result.services) {
            file << outcome.policyName << ',' << service.order << ',' << service.request.id << ','
                 << service.request.cylinder << ',' << service.request.arrival << ',' << service.completionTime << ','
                 << service.waitingTime << '\n';
        }
    }
}

void exportHeadChartSvg(const std::string& path, const ScheduleResult& result, const Workload& workload) {
    std::ofstream svg = openForWriting(path);
    // Uncounted jumps take no time; draw them over one row so they stay visible.
    Time lastTime = 0;
    for (const HeadMove& move : result.moves) lastTime = std::max(lastTime, move.endTime);
    const SvgCanvas canvas(workload.lastCylinder(), lastTime);

    svg << "<svg xmlns='http://www.w3.org/2000/svg' width='" << SvgCanvas::kWidth << "' height='"
        << SvgCanvas::kHeight << "' font-family='Segoe UI, Arial, sans-serif'>\n"
        << "<rect width='100%' height='100%' fill='white'/>\n"
        << "<text x='" << SvgCanvas::kLeft << "' y='24' font-size='16' font-weight='bold'>" << result.policyName
        << " - head movement (" << workload.name << ", total seek " << result.totalSeekDistance()
        << ")</text>\n";
    writeSvgAxes(svg, canvas, workload);

    for (const HeadMove& move : result.moves) {
        const bool jump = move.kind == MoveKind::Jump;
        const Time endTime = (jump && !move.counted) ? move.startTime : move.endTime;
        svg << "<line x1='" << canvas.x(move.from) << "' y1='" << canvas.y(move.startTime) << "' x2='"
            << canvas.x(move.to) << "' y2='" << canvas.y(endTime) << "' stroke='" << (jump ? "#999" : "#1f5fa8")
            << "' stroke-width='2'" << (jump ? " stroke-dasharray='6 4'" : "") << "/>\n";
    }

    svg << "<circle cx='" << canvas.x(result.initialHead) << "' cy='" << canvas.y(0)
        << "' r='5' fill='#2e7d32'/><text x='" << canvas.x(result.initialHead) + 8 << "' y='" << canvas.y(0) + 4
        << "' font-size='11' fill='#2e7d32'>start " << result.initialHead << "</text>\n";
    for (const ServiceRecord& service : result.services) {
        const double cx = canvas.x(service.request.cylinder);
        const double cy = canvas.y(service.completionTime);
        svg << "<circle cx='" << cx << "' cy='" << cy << "' r='4' fill='#c62828'/>"
            << "<text x='" << cx + 7 << "' y='" << cy + 4 << "' font-size='11'>" << service.request.cylinder
            << "</text>\n";
    }
    svg << "</svg>\n";
}

std::vector<std::string> exportAll(const std::string& directory, const Workload& workload,
                                   const std::vector<PolicyOutcome>& outcomes, Objective objective) {
    namespace fs = std::filesystem;
    fs::create_directories(directory);
    std::vector<std::string> written;

    const std::string comparison = (fs::path(directory) / "comparison.csv").string();
    exportComparisonCsv(comparison, outcomes, objective);
    written.push_back(comparison);

    const std::string paths = (fs::path(directory) / "head_paths.csv").string();
    exportHeadPathsCsv(paths, outcomes);
    written.push_back(paths);

    const std::string services = (fs::path(directory) / "services.csv").string();
    exportServicesCsv(services, outcomes);
    written.push_back(services);

    for (const PolicyOutcome& outcome : outcomes) {
        const std::string chart = (fs::path(directory) / (fileNameFor(outcome.policyName) + ".svg")).string();
        exportHeadChartSvg(chart, outcome.result, workload);
        written.push_back(chart);
    }
    return written;
}

}  // namespace disksim::io
