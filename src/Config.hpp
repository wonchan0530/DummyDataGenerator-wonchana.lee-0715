#pragma once

#include <string>
#include <vector>

namespace ddg {

struct FieldSpec {
    std::string name;
    std::string type;   // "int" | "float" | "bool" | "string"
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
