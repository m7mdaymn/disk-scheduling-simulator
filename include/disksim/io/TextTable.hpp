// A tiny helper that prints aligned console tables.
#pragma once

#include <ostream>
#include <string>
#include <vector>

namespace disksim::io {

class TextTable {
public:
    explicit TextTable(std::vector<std::string> headers) : headers_(std::move(headers)) {}

    void addRow(std::vector<std::string> cells) { rows_.push_back(std::move(cells)); }
    void print(std::ostream& out) const;

private:
    std::vector<std::string> headers_;
    std::vector<std::vector<std::string>> rows_;
};

// Number formatting used by every table: fixed decimals, no trailing noise.
std::string formatNumber(double value, int decimals = 2);

}  // namespace disksim::io
