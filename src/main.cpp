#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>

#include "Config.hpp"
#include "Generator.hpp"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: dummy_data_generator <config.json>\n";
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
            return 1;
        }
        out << dataset.dump(2);
        out.close();

        ddg::verifyDataset(config.output, config);

        std::cout << "generated " << config.count << " records -> " << config.output << " (verified)\n";
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
