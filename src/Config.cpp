#include "Config.hpp"

#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace ddg {

Config Config::loadFromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("config file not found: " + path);
    }

    nlohmann::json j;
    in >> j;

    if (!j.contains("output") || !j.contains("count") || !j.contains("fields")) {
        throw std::runtime_error("config must contain 'output', 'count', and 'fields'");
    }

    Config config;
    config.output = j.at("output").get<std::string>();
    config.count = j.at("count").get<int>();

    if (j.contains("seed")) {
        config.seed = j.at("seed").get<unsigned>();
        config.hasSeed = true;
    }

    for (const auto& f : j.at("fields")) {
        FieldSpec spec;
        spec.name = f.at("name").get<std::string>();
        spec.type = f.at("type").get<std::string>();
        if (f.contains("min")) spec.min = f.at("min").get<double>();
        if (f.contains("max")) spec.max = f.at("max").get<double>();
        if (f.contains("length")) spec.length = f.at("length").get<int>();
        config.fields.push_back(std::move(spec));
    }

    if (config.fields.empty()) {
        throw std::runtime_error("config 'fields' must not be empty");
    }

    return config;
}

}  // namespace ddg
