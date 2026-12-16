// Safe console input: every read validates and re-asks instead of crashing.
#pragma once

#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>

namespace disksim::app {

// Thrown when the input stream ends (Ctrl+D / Ctrl+Z or a closed pipe).
class EndOfInput : public std::runtime_error {
public:
    EndOfInput() : std::runtime_error("end of input") {}
};

class Prompt {
public:
    Prompt(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

    std::string line(const std::string& question);
    int integer(const std::string& question, int min, int max);
    int integerOr(const std::string& question, int min, int max, int defaultValue);  // Enter = default
    bool yesNo(const std::string& question, bool defaultValue);
    void pause();

    std::ostream& out() { return out_; }

private:
    std::istream& in_;
    std::ostream& out_;
};

}  // namespace disksim::app
