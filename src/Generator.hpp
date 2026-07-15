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
    // Exhaustively switches over ddg::FieldType; adding a case here should
    // come with a matching entry in ddg::kFieldTypesByName (Config.hpp).
    nlohmann::json generateField(const FieldSpec& spec);
    std::string randomString(int length);

    std::mt19937 rng_;
};

}  // namespace ddg
