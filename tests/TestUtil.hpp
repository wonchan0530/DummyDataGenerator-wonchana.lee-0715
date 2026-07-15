#pragma once

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace ddg::test {

// Writes `content` to a fresh temp file under a name unique per call and
// returns its path. Shared by tests that need a real config/JSON file on
// disk (Config::loadFromFile and the end-to-end binary invocation both
// require an actual file path, not an in-memory string).
inline std::string writeTempFile(const std::string& content, const std::string& prefix) {
    static int counter = 0;
    std::filesystem::path path =
        std::filesystem::temp_directory_path() / (prefix + std::to_string(counter++) + ".json");
    std::ofstream out(path);
    out << content;
    out.close();
    return path.string();
}

}  // namespace ddg::test

#define CHECK(cond, message)                                                     \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "CHECK FAILED: " << (message) << " (" << #cond << ", "  \
                       << __FILE__ << ":" << __LINE__ << ")\n";                   \
            std::exit(1);                                                        \
        }                                                                        \
    } while (0)

#define CHECK_THROWS(expr, message)                                              \
    do {                                                                         \
        bool threw = false;                                                     \
        try {                                                                    \
            (expr);                                                              \
        } catch (const std::exception&) {                                       \
            threw = true;                                                        \
        }                                                                        \
        CHECK(threw, message);                                                   \
    } while (0)
