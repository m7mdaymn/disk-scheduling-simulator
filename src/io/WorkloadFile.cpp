#include "disksim/io/WorkloadFile.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace disksim::io {

namespace {

std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return text;
}

std::string stripComment(const std::string& line) { return line.substr(0, line.find('#')); }

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

int toInt(long long value, const std::string& what) {
    if (value < -2'000'000'000LL || value > 2'000'000'000LL) {
        throw std::invalid_argument(what + " is out of range");
    }
    return static_cast<int>(value);
}

int parseSingleInt(const std::string& text, const std::string& what) {
    const std::vector<long long> numbers = parseNumberList(text);
    if (numbers.size() != 1) throw std::invalid_argument(what + " needs exactly one number");
    return toInt(numbers.front(), what);
}

std::string joinNumbers(const std::vector<long long>& numbers) {
    std::ostringstream out;
    for (std::size_t i = 0; i < numbers.size(); ++i) out << (i ? " " : "") << numbers[i];
    return out.str();
}

}  // namespace

std::vector<long long> parseNumberList(const std::string& text) {
    std::string cleaned = text;
    std::replace(cleaned.begin(), cleaned.end(), ',', ' ');
    std::istringstream in(cleaned);
    std::vector<long long> numbers;
    std::string token;
    while (in >> token) {
        std::size_t used = 0;
        long long value = 0;
        try {
            value = std::stoll(token, &used);
        } catch (const std::exception&) {
            used = 0;
        }
        if (used != token.size()) throw std::invalid_argument("'" + token + "' is not a whole number");
        numbers.push_back(value);
    }
    return numbers;
}

Direction parseDirection(const std::string& text) {
    const std::string value = toLower(trim(text));
    if (value == "up" || value == "u" || value == "+" || value == "right" || value == "high") return Direction::Up;
    if (value == "down" || value == "d" || value == "-" || value == "left" || value == "low") return Direction::Down;
    throw std::invalid_argument("direction must be 'up' or 'down', got '" + text + "'");
}

std::vector<Request> makeRequests(const std::vector<long long>& cylinders, const std::vector<long long>& arrivals) {
    if (!arrivals.empty() && arrivals.size() != cylinders.size()) {
        throw std::invalid_argument("got " + std::to_string(arrivals.size()) + " arrival times for " +
                                    std::to_string(cylinders.size()) + " requests");
    }
    std::vector<Request> requests;
    for (std::size_t i = 0; i < cylinders.size(); ++i) {
        Request request;
        request.id = static_cast<int>(i) + 1;
        request.cylinder = toInt(cylinders[i], "cylinder");
        request.arrival = arrivals.empty() ? 0 : arrivals[i];
        requests.push_back(request);
    }
    return requests;
}

Workload loadWorkload(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("cannot open workload file '" + path + "'");

    Workload workload;
    std::vector<long long> cylinders;
    std::vector<long long> arrivals;
    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        const std::string content = trim(stripComment(line));
        if (content.empty()) continue;

        std::istringstream in(content);
        std::string key;
        in >> key;
        std::string value;
        std::getline(in, value);
        key = toLower(key);
        try {
            if (key == "name") workload.name = trim(value);
            else if (key == "cylinders") workload.cylinders = parseSingleInt(value, "cylinders");
            else if (key == "head") workload.initialHead = parseSingleInt(value, "head");
            else if (key == "direction") workload.initialDirection = parseDirection(value);
            else if (key == "requests") cylinders = parseNumberList(value);
            else if (key == "arrivals") arrivals = parseNumberList(value);
            else throw std::invalid_argument("unknown key '" + key + "'");
        } catch (const std::invalid_argument& error) {
            throw std::runtime_error(path + ":" + std::to_string(lineNumber) + ": " + error.what());
        }
    }

    try {
        workload.requests = makeRequests(cylinders, arrivals);
        workload.validate();
    } catch (const std::invalid_argument& error) {
        throw std::runtime_error(path + ": " + error.what());
    }
    return workload;
}

void saveWorkload(const Workload& workload, const std::string& path) {
    std::ofstream file(path);
    if (!file) throw std::runtime_error("cannot write workload file '" + path + "'");

    std::vector<long long> cylinders;
    std::vector<long long> arrivals;
    for (const Request& request : workload.requests) {
        cylinders.push_back(request.cylinder);
        arrivals.push_back(request.arrival);
    }
    file << "# Disk scheduling workload\n"
         << "name       " << workload.name << "\n"
         << "cylinders  " << workload.cylinders << "\n"
         << "head       " << workload.initialHead << "\n"
         << "direction  " << toString(workload.initialDirection) << "\n"
         << "requests   " << joinNumbers(cylinders) << "\n";
    if (workload.hasArrivals()) file << "arrivals   " << joinNumbers(arrivals) << "\n";
}

}  // namespace disksim::io
