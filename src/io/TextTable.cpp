#include "disksim/io/TextTable.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace disksim::io {

void TextTable::print(std::ostream& out) const {
    std::vector<std::size_t> widths(headers_.size(), 0);
    for (std::size_t c = 0; c < headers_.size(); ++c) widths[c] = headers_[c].size();
    for (const auto& row : rows_) {
        for (std::size_t c = 0; c < row.size() && c < widths.size(); ++c) {
            widths[c] = std::max(widths[c], row[c].size());
        }
    }

    auto printRow = [&](const std::vector<std::string>& cells) {
        out << "  ";
        for (std::size_t c = 0; c < widths.size(); ++c) {
            const std::string cell = c < cells.size() ? cells[c] : "";
            // First column left-aligned (names), the rest right-aligned (numbers).
            out << (c == 0 ? std::left : std::right) << std::setw(static_cast<int>(widths[c])) << cell;
            out << (c + 1 < widths.size() ? " | " : "");
        }
        out << '\n';
    };

    printRow(headers_);
    out << "  ";
    for (std::size_t c = 0; c < widths.size(); ++c) {
        out << std::string(widths[c], '-') << (c + 1 < widths.size() ? "-+-" : "");
    }
    out << '\n';
    for (const auto& row : rows_) printRow(row);
}

std::string formatNumber(double value, int decimals) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(decimals) << value;
    return out.str();
}

}  // namespace disksim::io
