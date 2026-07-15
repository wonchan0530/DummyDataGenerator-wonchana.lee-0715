#include "Config.hpp"
#include "DateUtil.hpp"
#include "Generator.hpp"
#include "TestUtil.hpp"

namespace {

ddg::Config makeConfig(int count, unsigned seed) {
    ddg::Config config;
    config.output = "unused.json";
    config.count = count;
    config.seed = seed;
    config.hasSeed = true;

    ddg::FieldSpec intField;
    intField.name = "n";
    intField.type = ddg::FieldType::Int;
    intField.min = 5;
    intField.max = 10;
    config.fields.push_back(intField);

    ddg::FieldSpec floatField;
    floatField.name = "f";
    floatField.type = ddg::FieldType::Float;
    floatField.min = 0.0;
    floatField.max = 1.0;
    config.fields.push_back(floatField);

    ddg::FieldSpec stringField;
    stringField.name = "s";
    stringField.type = ddg::FieldType::String;
    stringField.length = 6;
    config.fields.push_back(stringField);

    ddg::FieldSpec enumField;
    enumField.name = "e";
    enumField.type = ddg::FieldType::Enum;
    enumField.values = {"x", "y", "z"};
    config.fields.push_back(enumField);

    ddg::FieldSpec dateField;
    dateField.name = "d";
    dateField.type = ddg::FieldType::Date;
    dateField.minDate = "2020-01-01";
    dateField.maxDate = "2020-01-31";
    dateField.minDateDays = ddg::parseIsoDate(dateField.minDate);
    dateField.maxDateDays = ddg::parseIsoDate(dateField.maxDate);
    config.fields.push_back(dateField);

    ddg::FieldSpec nestedString;
    nestedString.name = "street";
    nestedString.type = ddg::FieldType::String;
    nestedString.length = 4;

    ddg::FieldSpec objectField;
    objectField.name = "addr";
    objectField.type = ddg::FieldType::Object;
    objectField.fields = {nestedString};
    config.fields.push_back(objectField);

    return config;
}

}  // namespace

int main() {
    ddg::Config config = makeConfig(50, 42);

    // Same seed -> identical dataset.
    ddg::DataGenerator gen1(42);
    ddg::DataGenerator gen2(42);
    nlohmann::json dataset1 = gen1.generateDataset(config);
    nlohmann::json dataset2 = gen2.generateDataset(config);
    CHECK(dataset1 == dataset2, "same seed must produce identical datasets");
    CHECK(dataset1.size() == 50, "dataset must contain 'count' records");

    const int64_t minDays = ddg::parseIsoDate("2020-01-01");
    const int64_t maxDays = ddg::parseIsoDate("2020-01-31");

    for (const auto& record : dataset1) {
        int n = record.at("n").get<int>();
        CHECK(n >= 5 && n <= 10, "int field must be within [min, max]");

        double f = record.at("f").get<double>();
        CHECK(f >= 0.0 && f <= 1.0, "float field must be within [min, max]");

        std::string s = record.at("s").get<std::string>();
        CHECK(s.size() == 6, "string field must have configured length");

        std::string e = record.at("e").get<std::string>();
        CHECK(e == "x" || e == "y" || e == "z", "enum field must be one of 'values'");

        std::string d = record.at("d").get<std::string>();
        int64_t days = ddg::parseIsoDate(d);
        CHECK(days >= minDays && days <= maxDays, "date field must be within [minDate, maxDate]");

        CHECK(record.at("addr").is_object(), "object field must generate a nested JSON object");
        std::string street = record.at("addr").at("street").get<std::string>();
        CHECK(street.size() == 4, "nested field must respect its own generation rules");
    }

    std::cout << "test_generator: all checks passed\n";
    return 0;
}
