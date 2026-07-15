#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

#include "Config.hpp"
#include "Generator.hpp"

namespace {

void printUsage(std::ostream& os) {
    os << "usage: dummy_data_generator <config.json>\n"
       << "       dummy_data_generator --help\n"
       << "\n"
       << "See config/sample_config.json for an example config.\n"
       << "\n"
       << "exit codes: 0 = success, 1 = bad CLI usage, 2 = config/generation error\n";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 2 && (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help")) {
        printUsage(std::cout);
        return 0;
    }
    if (argc != 2) {
        printUsage(std::cerr);
        return 1;
    }

    try {
        ddg::Config config = ddg::Config::loadFromFile(argv[1]);

        unsigned seed = config.hasSeed ? config.seed : std::random_device{}();
        ddg::DataGenerator generator(seed);
        nlohmann::json dataset = generator.generateDataset(config);

        std::filesystem::path outputPath(config.output);
        if (outputPath.has_parent_path()) {
            std::filesystem::create_directories(outputPath.parent_path());
        }

        std::ofstream out(outputPath);
        if (!out.is_open()) {
            std::cerr << "failed to open output file: " << config.output << "\n";
            return 2;
        }
        out << dataset.dump(2);
        out.close();

        ddg::verifyDataset(config.output, config);

        std::cout << "generated " << config.count << " records -> " << config.output << " (verified)\n";
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 2;
    }

    return 0;
}
