#include "Generator.hpp"

#include <stdexcept>

#include "DateUtil.hpp"

namespace ddg {

DataGenerator::DataGenerator(unsigned seed) : rng_(seed) {}

std::string DataGenerator::randomString(int length) {
    static const char alnum[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789";
    std::uniform_int_distribution<std::size_t> dist(0, sizeof(alnum) - 2);

    std::string result;
    result.reserve(length);
    for (int i = 0; i < length; ++i) {
        result += alnum[dist(rng_)];
    }
    return result;
}

nlohmann::json DataGenerator::generateField(const FieldSpec& spec) {
    switch (spec.type) {
        case FieldType::Int: {
            std::uniform_int_distribution<long long> dist(
                static_cast<long long>(spec.min), static_cast<long long>(spec.max));
            return dist(rng_);
        }
        case FieldType::Float: {
            std::uniform_real_distribution<double> dist(spec.min, spec.max);
            return dist(rng_);
        }
        case FieldType::Bool: {
            std::bernoulli_distribution dist(0.5);
            return dist(rng_);
        }
        case FieldType::String:
            return randomString(spec.length);
        case FieldType::Enum: {
            std::uniform_int_distribution<std::size_t> dist(0, spec.values.size() - 1);
            return spec.values[dist(rng_)];
        }
        case FieldType::Date: {
            // minDateDays/maxDateDays are parsed once by Config::loadFromFile
            // rather than re-parsing minDate/maxDate on every record here.
            std::uniform_int_distribution<int64_t> dist(spec.minDateDays, spec.maxDateDays);
            return formatIsoDate(dist(rng_));
        }
        case FieldType::Object:
            return generateRecord(spec.fields);
    }
    throw std::runtime_error("unreachable: unknown FieldType");
}

nlohmann::json DataGenerator::generateRecord(const std::vector<FieldSpec>& fields) {
    nlohmann::json record = nlohmann::json::object();
    for (const auto& spec : fields) {
        record[spec.name] = generateField(spec);
    }
    return record;
}

nlohmann::json DataGenerator::generateDataset(const Config& config) {
    nlohmann::json dataset = nlohmann::json::array();
    for (int i = 0; i < config.count; ++i) {
        dataset.push_back(generateRecord(config.fields));
    }
    return dataset;
}

}  // namespace ddg
