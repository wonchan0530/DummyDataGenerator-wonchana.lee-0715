#pragma once

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace ddg {

// Single source of truth for supported field types, shared by Config
// (validation) and Generator (value generation).
inline constexpr std::array<std::string_view, 4> kSupportedFieldTypes = {
    "int", "float", "bool", "string"};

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
};

struct Config {
    std::string output;
    int count = 0;
    unsigned seed = 0;
    bool hasSeed = false;
    std::vector<FieldSpec> fields;

    static Config loadFromFile(const std::string& path);
};

}  // namespace ddg
