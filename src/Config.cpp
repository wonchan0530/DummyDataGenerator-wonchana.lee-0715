#include "Config.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

#include "DateUtil.hpp"

namespace ddg {

namespace {

std::string fieldLabel(std::size_t index, const std::string& name) {
    std::ostringstream oss;
    oss << "field[" << index << "]";
    if (!name.empty()) oss << " (" << name << ")";
    return oss.str();
}

FieldSpec parseField(const nlohmann::json& f, std::size_t index) {
    if (!f.is_object()) {
        throw std::runtime_error("field[" + std::to_string(index) + "] must be an object");
    }

    FieldSpec spec;
    if (f.contains("name")) spec.name = f.at("name").get<std::string>();
    if (f.contains("type")) spec.type = f.at("type").get<std::string>();

    if (spec.name.empty()) {
        throw std::runtime_error(fieldLabel(index, spec.name) + ": 'name' is required and must not be empty");
    }
    if (spec.type.empty()) {
        throw std::runtime_error(fieldLabel(index, spec.name) + ": 'type' is required and must not be empty");
    }
    if (!isSupportedFieldType(spec.type)) {
        throw std::runtime_error(fieldLabel(index, spec.name) + ": unsupported type '" + spec.type + "'");
    }

    if (f.contains("min")) spec.min = f.at("min").get<double>();
    if (f.contains("max")) spec.max = f.at("max").get<double>();
    if (f.contains("length")) spec.length = f.at("length").get<int>();
    if (f.contains("values")) spec.values = f.at("values").get<std::vector<std::string>>();
    if (f.contains("minDate")) spec.minDate = f.at("minDate").get<std::string>();
    if (f.contains("maxDate")) spec.maxDate = f.at("maxDate").get<std::string>();

    if ((spec.type == "int" || spec.type == "float") && spec.min > spec.max) {
        throw std::runtime_error(fieldLabel(index, spec.name) + ": min must be <= max, got min=" +
                                  std::to_string(spec.min) + " max=" + std::to_string(spec.max));
    }
    if (spec.type == "string" && spec.length < 0) {
        throw std::runtime_error(fieldLabel(index, spec.name) + ": length must be >= 0, got " +
                                  std::to_string(spec.length));
    }
    if (spec.type == "enum" && spec.values.empty()) {
        throw std::runtime_error(fieldLabel(index, spec.name) + ": 'values' must be a non-empty array for enum type");
    }
    if (spec.type == "date") {
        if (spec.minDate.empty() || spec.maxDate.empty()) {
            throw std::runtime_error(fieldLabel(index, spec.name) + ": 'minDate' and 'maxDate' are required for date type");
        }
        int64_t minDays = 0, maxDays = 0;
        try {
            minDays = parseIsoDate(spec.minDate);
            maxDays = parseIsoDate(spec.maxDate);
        } catch (const std::invalid_argument& e) {
            throw std::runtime_error(fieldLabel(index, spec.name) + ": " + e.what());
        }
        if (minDays > maxDays) {
            throw std::runtime_error(fieldLabel(index, spec.name) + ": minDate must be <= maxDate, got minDate=" +
                                      spec.minDate + " maxDate=" + spec.maxDate);
        }
    }

    return spec;
}

}  // namespace

Config Config::loadFromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("config file not found: " + path);
    }

    nlohmann::json j;
    try {
        in >> j;
    } catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error(std::string("invalid JSON in config file: ") + e.what());
    }

    if (!j.contains("output") || !j.contains("count") || !j.contains("fields")) {
        throw std::runtime_error("config must contain 'output', 'count', and 'fields'");
    }

    Config config;
    config.output = j.at("output").get<std::string>();
    config.count = j.at("count").get<int>();
    if (config.count < 0) {
        throw std::runtime_error("'count' must be >= 0, got: " + std::to_string(config.count));
    }

    if (j.contains("seed")) {
        config.seed = j.at("seed").get<unsigned>();
        config.hasSeed = true;
    }

    const auto& fieldsJson = j.at("fields");
    if (!fieldsJson.is_array()) {
        throw std::runtime_error("'fields' must be an array");
    }

    std::size_t index = 0;
    for (const auto& f : fieldsJson) {
        config.fields.push_back(parseField(f, index));
        ++index;
    }

    if (config.fields.empty()) {
        throw std::runtime_error("config 'fields' must not be empty");
    }

    return config;
}

void verifyDataset(const std::string& path, const Config& config) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("failed to reopen generated dataset for verification: " + path);
    }

    nlohmann::json dataset;
    try {
        in >> dataset;
    } catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error(std::string("generated dataset is not valid JSON: ") + e.what());
    }

    if (!dataset.is_array()) {
        throw std::runtime_error("generated dataset must be a JSON array");
    }
    if (static_cast<int>(dataset.size()) != config.count) {
        throw std::runtime_error("generated dataset record count mismatch: expected " +
                                  std::to_string(config.count) + ", got " + std::to_string(dataset.size()));
    }

    std::size_t recordIndex = 0;
    for (const auto& record : dataset) {
        for (const auto& spec : config.fields) {
            if (!record.contains(spec.name)) {
                throw std::runtime_error("record[" + std::to_string(recordIndex) +
                                          "] is missing expected field '" + spec.name + "'");
            }
        }
        ++recordIndex;
    }
}

}  // namespace ddg
