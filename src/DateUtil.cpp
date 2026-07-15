#include "DateUtil.hpp"

#include <cctype>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace ddg {

int64_t daysFromCivil(int y, unsigned m, unsigned d) {
    y -= m <= 2;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

std::tuple<int, unsigned, unsigned> civilFromDays(int64_t z) {
    z += 719468;
    const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int y = static_cast<int>(yoe) + static_cast<int>(era * 400);
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    const unsigned d = doy - (153 * mp + 2) / 5 + 1;
    const unsigned m = mp + (mp < 10 ? 3 : -9);
    return std::tuple<int, unsigned, unsigned>(y + (m <= 2 ? 1 : 0), m, d);
}

int64_t parseIsoDate(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') {
        throw std::invalid_argument("expected date in YYYY-MM-DD format, got: " + s);
    }
    for (std::size_t i : {0, 1, 2, 3, 5, 6, 8, 9}) {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) {
            throw std::invalid_argument("expected date in YYYY-MM-DD format, got: " + s);
        }
    }

    const int year = std::stoi(s.substr(0, 4));
    const int month = std::stoi(s.substr(5, 2));
    const int day = std::stoi(s.substr(8, 2));

    if (month < 1 || month > 12 || day < 1 || day > 31) {
        throw std::invalid_argument("invalid calendar date: " + s);
    }

    const int64_t days = daysFromCivil(year, static_cast<unsigned>(month), static_cast<unsigned>(day));
    const auto [ry, rm, rd] = civilFromDays(days);
    if (ry != year || static_cast<int>(rm) != month || static_cast<int>(rd) != day) {
        throw std::invalid_argument("invalid calendar date: " + s);
    }

    return days;
}

std::string formatIsoDate(int64_t days) {
    const auto [y, m, d] = civilFromDays(days);
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(4) << y << '-' << std::setw(2) << m << '-' << std::setw(2) << d;
    return oss.str();
}

}  // namespace ddg
