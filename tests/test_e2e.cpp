#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

#include "TestUtil.hpp"

namespace {

// On Windows, system() hands the command to cmd.exe /c, which strips the
// outermost quote pair from the command line when it contains more than one
// quoted segment (e.g. a quoted exe path followed by a quoted argument) --
// wrapping the whole command in one more pair of quotes keeps the inner
// quoting intact. POSIX sh -c has no such rule, so this must not run there.
int runCommand(const std::string& cmd) {
#ifdef _WIN32
    return std::system(("\"" + cmd + "\"").c_str());
#else
    return std::system(cmd.c_str());
#endif
}

}  // namespace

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
    int exitCode = runCommand(cmd.str());
    CHECK(exitCode == 0, "binary should exit 0 for a valid config");

    CHECK(std::filesystem::exists(outputPath), "output file should be created");

    nlohmann::json dataset;
    {
        std::ifstream in(outputPath);
        in >> dataset;
    }
    CHECK(dataset.is_array(), "output must be a JSON array");
    CHECK(dataset.size() == 7, "output must contain 'count' records");
    for (const auto& record : dataset) {
        CHECK(record.contains("id"), "each record must contain 'id'");
        CHECK(record.contains("name"), "each record must contain 'name'");
    }

    // Bad usage (no args) must exit 1, and unknown config path must exit 2.
    CHECK(runCommand("\"" + binaryPath + "\"") != 0, "running with no args must fail");
    std::string badConfigCmd = "\"" + binaryPath + "\" \"" + (tmpDir / "does_not_exist.json").string() + "\"";
    CHECK(runCommand(badConfigCmd) != 0, "running with a missing config must fail");

    std::filesystem::remove(configPath);
    std::filesystem::remove(outputPath);

    std::cout << "test_e2e: all checks passed\n";
    return 0;
}
