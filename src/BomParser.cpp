#include "bom/BomParser.hpp"

#include <fstream>
#include <sstream>

namespace bom {

namespace {

/// Splits a single CSV line on commas. Deliberately simple — no quoted-field
/// support, which is fine for this well-controlled BOM format.
std::vector<std::string> SplitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) {
        fields.push_back(field);
    }
    // getline drops a trailing empty field (e.g. "a,b," -> ["a","b"]); add it back.
    if (!line.empty() && line.back() == ',') {
        fields.emplace_back("");
    }
    return fields;
}

int ParseQuantity(std::size_t lineNo, const std::string& text) {
    try {
        std::size_t consumed = 0;
        int value = std::stoi(text, &consumed);
        if (consumed != text.size()) {
            throw ParseError(lineNo, "quantity '" + text + "' is not a plain integer");
        }
        if (value < 0) {
            throw ParseError(lineNo, "quantity cannot be negative: " + text);
        }
        return value;
    } catch (const std::invalid_argument&) {
        throw ParseError(lineNo, "quantity '" + text + "' is not a number");
    } catch (const std::out_of_range&) {
        throw ParseError(lineNo, "quantity '" + text + "' is out of range");
    }
}

} // namespace

std::vector<Part> BomParser::Parse(std::istream& input) {
    std::vector<Part> parts;
    std::string line;
    std::size_t lineNo = 0;
    bool sawHeader = false;

    while (std::getline(input, line)) {
        ++lineNo;
        if (line.empty()) {
            continue; // tolerate blank lines
        }

        if (!sawHeader) {
            // First non-blank line is assumed to be the header; skip it.
            sawHeader = true;
            continue;
        }

        auto fields = SplitCsvLine(line);
        if (fields.size() != 4) {
            throw ParseError(lineNo,
                "expected 4 columns (part_id,parent_id,description,quantity), got " +
                std::to_string(fields.size()));
        }

        Part part;
        part.id = fields[0];
        part.parentId = fields[1];
        part.description = fields[2];
        part.quantityPerParent = ParseQuantity(lineNo, fields[3]);

        if (part.id.empty()) {
            throw ParseError(lineNo, "part_id is required");
        }

        parts.push_back(std::move(part));
    }

    return parts;
}

std::vector<Part> BomParser::ParseFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open BOM file: " + path);
    }
    return Parse(file);
}

} // namespace bom
