#pragma once

#include <cstdint>
#include <string>
#include <tuple>

namespace ddg {

// Howard Hinnant's public-domain algorithm for converting between a
// (year, month, day) civil date and a day count relative to 1970-01-01.
int64_t daysFromCivil(int y, unsigned m, unsigned d);
std::tuple<int, unsigned, unsigned> civilFromDays(int64_t z);

// Parses "YYYY-MM-DD", validating format and calendar correctness
// (round-trips through daysFromCivil/civilFromDays to reject e.g. Feb 30).
// Throws std::invalid_argument on malformed input.
int64_t parseIsoDate(const std::string& s);

// Formats a day count (relative to 1970-01-01) back to "YYYY-MM-DD".
std::string formatIsoDate(int64_t days);

}  // namespace ddg
