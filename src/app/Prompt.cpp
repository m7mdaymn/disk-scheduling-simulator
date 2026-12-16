#include "disksim/app/Prompt.hpp"

#include <cctype>
#include <string>

namespace disksim::app {

namespace {

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

bool parseInt(const std::string& text, int& value) {
    try {
        std::size_t used = 0;
        value = std::stoi(text, &used);
        return used == text.size();
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

std::string Prompt::line(const std::string& question) {
    out_ << question << std::flush;
    std::string answer;
    if (!std::getline(in_, answer)) throw EndOfInput();
    return trim(answer);
}

int Prompt::integer(const std::string& question, int min, int max) {
    while (true) {
        int value = 0;
        if (parseInt(line(question), value) && value >= min && value <= max) return value;
        out_ << "  Please enter a whole number from " << min << " to " << max << ".\n";
    }
}

int Prompt::integerOr(const std::string& question, int min, int max, int defaultValue) {
    while (true) {
        const std::string answer = line(question + " [" + std::to_string(defaultValue) + "]: ");
        if (answer.empty()) return defaultValue;
        int value = 0;
        if (parseInt(answer, value) && value >= min && value <= max) return value;
        out_ << "  Please enter a whole number from " << min << " to " << max << ".\n";
    }
}

bool Prompt::yesNo(const std::string& question, bool defaultValue) {
    while (true) {
        const std::string answer = line(question + (defaultValue ? " [Y/n]: " : " [y/N]: "));
        if (answer.empty()) return defaultValue;
        const char first = static_cast<char>(std::tolower(static_cast<unsigned char>(answer.front())));
        if (first == 'y') return true;
        if (first == 'n') return false;
        out_ << "  Please answer y or n.\n";
    }
}

void Prompt::pause() { line("\n  Press Enter to continue..."); }

}  // namespace disksim::app
