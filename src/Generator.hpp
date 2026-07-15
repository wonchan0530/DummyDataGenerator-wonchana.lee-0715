#pragma once

#include <random>

#include <nlohmann/json.hpp>

#include "Config.hpp"

namespace ddg {

class DataGenerator {
public:
    explicit DataGenerator(unsigned seed);

    nlohmann::json generateRecord(const std::vector<FieldSpec>& fields);
    nlohmann::json generateDataset(const Config& config);

private:
    // spec.type is one of ddg::kSupportedFieldTypes (validated by Config::loadFromFile).
    nlohmann::json generateField(const FieldSpec& spec);
    std::string randomString(int length);

    std::mt19937 rng_;
};

}  // namespace ddg
