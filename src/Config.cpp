#include "Config.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

#include "DateUtil.hpp"

namespace ddg {

namespace {

// Shared by loadFromFile (config) and verifyDataset (generated output): open
// a file and parse it as JSON, wrapping both failure modes in one message.
nlohmann::json readJsonFile(const std::string& path, const std::string& notFoundMessage) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error(notFoundMessage + path);
    }

    nlohmann::json j;
    try {
        in >> j;
    } catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error(std::string("invalid JSON in ") + path + ": " + e.what());
    }
    return j;
}

std::string fieldLabel(const std::string& parentLabel, std::size_t index, const std::string& name) {
    std::ostringstream oss;
    if (!parentLabel.empty()) oss << parentLabel << ".";
    oss << "field[" << index << "]";
    if (!name.empty()) oss << " (" << name << ")";
    return oss.str();
}

std::vector<FieldSpec> parseFieldArray(const nlohmann::json& fieldsJson, const std::string& parentLabel);

FieldSpec parseField(const nlohmann::json& f, std::size_t index, const std::string& parentLabel) {
    if (!f.is_object()) {
        throw std::runtime_error(fieldLabel(parentLabel, index, "") + " must be an object");
    }

    FieldSpec spec;
    if (f.contains("name")) spec.name = f.at("name").get<std::string>();
    const std::string rawType = f.contains("type") ? f.at("type").get<std::string>() : std::string();

    if (spec.name.empty()) {
        throw std::runtime_error(fieldLabel(parentLabel, index, spec.name) + ": 'name' is required and must not be empty");
    }
    if (rawType.empty()) {
        throw std::runtime_error(fieldLabel(parentLabel, index, spec.name) + ": 'type' is required and must not be empty");
    }
    const auto maybeType = parseFieldType(rawType);
    if (!maybeType) {
        throw std::runtime_error(fieldLabel(parentLabel, index, spec.name) + ": unsupported type '" + rawType + "'");
    }
    spec.type = *maybeType;

    spec.min = f.value("min", spec.min);
    spec.max = f.value("max", spec.max);
    spec.length = f.value("length", spec.length);
    spec.values = f.value("values", spec.values);
    spec.minDate = f.value("minDate", spec.minDate);
    spec.maxDate = f.value("maxDate", spec.maxDate);

    const std::string label = fieldLabel(parentLabel, index, spec.name);

    if ((spec.type == FieldType::Int || spec.type == FieldType::Float) && spec.min > spec.max) {
        throw std::runtime_error(label + ": min must be <= max, got min=" +
                                  std::to_string(spec.min) + " max=" + std::to_string(spec.max));
    }
    if (spec.type == FieldType::String && spec.length < 0) {
        throw std::runtime_error(label + ": length must be >= 0, got " + std::to_string(spec.length));
    }
    if (spec.type == FieldType::Enum && spec.values.empty()) {
        throw std::runtime_error(label + ": 'values' must be a non-empty array for enum type");
    }
    if (spec.type == FieldType::Date) {
        if (spec.minDate.empty() || spec.maxDate.empty()) {
            throw std::runtime_error(label + ": 'minDate' and 'maxDate' are required for date type");
        }
        try {
            spec.minDateDays = parseIsoDate(spec.minDate);
            spec.maxDateDays = parseIsoDate(spec.maxDate);
        } catch (const std::invalid_argument& e) {
            throw std::runtime_error(label + ": " + e.what());
        }
        if (spec.minDateDays > spec.maxDateDays) {
            throw std::runtime_error(label + ": minDate must be <= maxDate, got minDate=" +
                                      spec.minDate + " maxDate=" + spec.maxDate);
        }
    }
    if (spec.type == FieldType::Object) {
        if (!f.contains("fields") || !f.at("fields").is_array() || f.at("fields").empty()) {
            throw std::runtime_error(label + ": 'fields' must be a non-empty array for object type");
        }
        spec.fields = parseFieldArray(f.at("fields"), label);
    }

    return spec;
}

std::vector<FieldSpec> parseFieldArray(const nlohmann::json& fieldsJson, const std::string& parentLabel) {
    if (!fieldsJson.is_array()) {
        throw std::runtime_error((parentLabel.empty() ? "'fields'" : parentLabel + ".fields") + " must be an array");
    }

    std::vector<FieldSpec> result;
    std::size_t index = 0;
    for (const auto& f : fieldsJson) {
        result.push_back(parseField(f, index, parentLabel));
        ++index;
    }
    return result;
}

}  // namespace

Config Config::loadFromFile(const std::string& path) {
    nlohmann::json j = readJsonFile(path, "config file not found: ");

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

    config.fields = parseFieldArray(j.at("fields"), "");

    if (config.fields.empty()) {
        throw std::runtime_error("config 'fields' must not be empty");
    }

    return config;
}

void verifyDataset(const std::string& path, const Config& config) {
    nlohmann::json dataset = readJsonFile(path, "failed to reopen generated dataset for verification: ");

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
