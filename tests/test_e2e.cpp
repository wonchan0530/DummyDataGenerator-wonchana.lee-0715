#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

#include "TestUtil.hpp"

// Usage: test_e2e <path-to-dummy_data_generator-binary>
// Runs the real binary end-to-end against a temp config and inspects
// its exit code and the JSON it wrote.
int main(int argc, char** argv) {
    CHECK(argc == 2, "test_e2e requires the binary path as its only argument");
    std::string binaryPath = argv[1];

    std::filesystem::path tmpDir = std::filesystem::temp_directory_path();
    std::filesystem::path configPath = tmpDir / "ddg_test_e2e_config.json";
    std::filesystem::path outputPath = tmpDir / "ddg_test_e2e_output.json";

    {
        std::ofstream configOut(configPath);
        configOut << R"({
            "output": ")" << outputPath.generic_string() << R"(",
            "count": 7,
            "seed": 123,
            "fields": [
                { "name": "id", "type": "int", "min": 1, "max": 1000 },
                { "name": "name", "type": "string", "length": 5 }
            ]
        })";
    }

    std::ostringstream cmd;
    cmd << "\"" << binaryPath << "\" \"" << configPath.string() << "\"";
    int exitCode = std::system(cmd.str().c_str());
    CHECK(exitCode == 0, "binary should exit 0 for a valid config");

    CHECK(std::filesystem::exists(outputPath), "output file should be created");

    std::ifstream in(outputPath);
    nlohmann::json dataset;
    in >> dataset;
    CHECK(dataset.is_array(), "output must be a JSON array");
    CHECK(dataset.size() == 7, "output must contain 'count' records");
    for (const auto& record : dataset) {
        CHECK(record.contains("id"), "each record must contain 'id'");
        CHECK(record.contains("name"), "each record must contain 'name'");
    }

    // Bad usage (no args) must exit 1, and unknown config path must exit 2.
    CHECK(std::system(("\"" + binaryPath + "\"").c_str()) != 0, "running with no args must fail");
    std::string badConfigCmd = "\"" + binaryPath + "\" \"" + (tmpDir / "does_not_exist.json").string() + "\"";
    CHECK(std::system(badConfigCmd.c_str()) != 0, "running with a missing config must fail");

    std::filesystem::remove(configPath);
    std::filesystem::remove(outputPath);

    std::cout << "test_e2e: all checks passed\n";
    return 0;
}
