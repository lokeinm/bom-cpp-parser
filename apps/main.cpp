#include <iomanip>
#include <iostream>

#include "bom/BomParser.hpp"
#include "bom/BomTree.hpp"

namespace {

void PrintUsage(const char* programName) {
    std::cerr << "Usage: " << programName << " <bom.csv>\n"
              << "  CSV columns: part_id,parent_id,description,quantity\n"
              << "  parent_id is empty for top-level assemblies.\n";
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        PrintUsage(argv[0]);
        return 2;
    }

    try {
        auto parts = bom::BomParser::ParseFile(argv[1]);
        bom::BomTree tree(std::move(parts));

        if (!tree.missingComponents().empty()) {
            std::cerr << "WARNING: " << tree.missingComponents().size()
                      << " component(s) reference a parent that doesn't exist:\n";
            for (const auto& id : tree.missingComponents()) {
                std::cerr << "  - " << id << "\n";
            }
            std::cerr << "\n";
        }

        auto entries = tree.rollup();
        std::cout << std::left << std::setw(14) << "PART ID"
                   << std::setw(34) << "DESCRIPTION"
                   << "TOTAL QTY\n";
        std::cout << std::string(60, '-') << "\n";
        for (const auto& entry : entries) {
            std::cout << std::left << std::setw(14) << entry.id
                       << std::setw(34) << entry.description
                       << entry.totalQuantity << "\n";
        }
    } catch (const bom::ParseError& e) {
        std::cerr << "Parse error: " << e.what() << "\n";
        return 1;
    } catch (const bom::CycleError& e) {
        std::cerr << "Structural error: " << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
