#include <filesystem>
#include <fstream>
#include <string>

#include "Config.hpp"
#include "TestUtil.hpp"

namespace {

std::string writeTempConfig(const std::string& content) {
    static int counter = 0;
    std::filesystem::path path =
        std::filesystem::temp_directory_path() / ("ddg_test_config_" + std::to_string(counter++) + ".json");
    std::ofstream out(path);
    out << content;
    out.close();
    return path.string();
}

}  // namespace

int main() {
    // Valid config, including enum/date fields, parses successfully.
    {
        std::string path = writeTempConfig(R"({
            "output": "out.json",
            "count": 5,
            "seed": 1,
            "fields": [
                { "name": "id", "type": "int", "min": 1, "max": 10 },
                { "name": "name", "type": "string", "length": 4 },
                { "name": "score", "type": "float", "min": 0, "max": 1 },
                { "name": "active", "type": "bool" },
                { "name": "role", "type": "enum", "values": ["a", "b"] },
                { "name": "d", "type": "date", "minDate": "2020-01-01", "maxDate": "2020-01-31" },
                { "name": "addr", "type": "object", "fields": [
                    { "name": "street", "type": "string", "length": 3 }
                ] }
            ]
        })");
        ddg::Config config = ddg::Config::loadFromFile(path);
        CHECK(config.count == 5, "count should be parsed as 5");
        CHECK(config.fields.size() == 7, "all 7 fields should be parsed");
        CHECK(config.hasSeed && config.seed == 1, "seed should be parsed");
        CHECK(config.fields.back().fields.size() == 1, "nested object fields should be parsed recursively");
    }

    // count must be >= 0.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": -1,
        "fields": [ { "name": "id", "type": "int" } ]
    })")), "negative count should throw");

    // unsupported type must be rejected.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": 1,
        "fields": [ { "name": "id", "type": "not_a_type" } ]
    })")), "unsupported type should throw");

    // numeric min > max must be rejected.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": 1,
        "fields": [ { "name": "id", "type": "int", "min": 10, "max": 1 } ]
    })")), "min > max should throw");

    // string length < 0 must be rejected.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": 1,
        "fields": [ { "name": "s", "type": "string", "length": -1 } ]
    })")), "negative length should throw");

    // enum with empty values must be rejected.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": 1,
        "fields": [ { "name": "e", "type": "enum", "values": [] } ]
    })")), "empty enum values should throw");

    // date with malformed value must be rejected.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": 1,
        "fields": [ { "name": "d", "type": "date", "minDate": "2020-13-01", "maxDate": "2020-01-31" } ]
    })")), "invalid calendar date should throw");

    // date with minDate > maxDate must be rejected.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": 1,
        "fields": [ { "name": "d", "type": "date", "minDate": "2020-02-01", "maxDate": "2020-01-01" } ]
    })")), "minDate > maxDate should throw");

    // object with missing 'fields' must be rejected.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": 1,
        "fields": [ { "name": "addr", "type": "object" } ]
    })")), "object without 'fields' should throw");

    // object with empty 'fields' must be rejected.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": 1,
        "fields": [ { "name": "addr", "type": "object", "fields": [] } ]
    })")), "object with empty 'fields' should throw");

    // invalid field nested inside an object must be rejected with a nested label.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "output": "out.json", "count": 1,
        "fields": [ { "name": "addr", "type": "object", "fields": [
            { "name": "bad", "type": "not_a_type" }
        ] } ]
    })")), "invalid nested field should throw");

    // missing required top-level keys must be rejected.
    CHECK_THROWS(ddg::Config::loadFromFile(writeTempConfig(R"({
        "count": 1, "fields": [ { "name": "id", "type": "int" } ]
    })")), "missing 'output' should throw");

    std::cout << "test_config: all checks passed\n";
    return 0;
}
