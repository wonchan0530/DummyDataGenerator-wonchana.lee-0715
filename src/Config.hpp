#pragma once

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace ddg {

// Single source of truth for supported field types, shared by Config
// (validation) and Generator (value generation).
inline constexpr std::array<std::string_view, 7> kSupportedFieldTypes = {
    "int", "float", "bool", "string", "enum", "date", "object"};

inline bool isSupportedFieldType(const std::string& type) {
    for (const auto& t : kSupportedFieldTypes) {
        if (type == t) return true;
    }
    return false;
}

struct FieldSpec {
    std::string name;
    std::string type;   // one of kSupportedFieldTypes
    double min = 0.0;
    double max = 100.0;
    int length = 10;    // used by "string" fields

    std::vector<std::string> values;  // used by "enum" fields
    std::string minDate;              // used by "date" fields, ISO YYYY-MM-DD
    std::string maxDate;              // used by "date" fields, ISO YYYY-MM-DD

    std::vector<FieldSpec> fields;    // used by "object" fields (nested schema)
};

struct Config {
    std::string output;
    int count = 0;
    unsigned seed = 0;
    bool hasSeed = false;
    std::vector<FieldSpec> fields;

    static Config loadFromFile(const std::string& path);
};

// Re-reads a previously written dataset file and checks it against config:
// the file must be a JSON array with exactly config.count records, and each
// record must contain every field name declared in config.fields.
// Throws std::runtime_error on any mismatch.
void verifyDataset(const std::string& path, const Config& config);

}  // namespace ddg
