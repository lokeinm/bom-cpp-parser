#pragma once

#include <istream>
#include <string>
#include <vector>

#include "bom/Part.hpp"

namespace bom {

/// Thrown when a CSV row is malformed (wrong column count, non-numeric
/// quantity, etc). Carries the 1-based line number for a useful error message.
class ParseError : public std::runtime_error {
public:
    ParseError(std::size_t line, const std::string& reason)
        : std::runtime_error("BOM CSV line " + std::to_string(line) + ": " + reason),
          lineNumber(line) {}

    std::size_t lineNumber;
};

/// Parses a bill-of-materials CSV. Expected header (case-sensitive):
///   part_id,parent_id,description,quantity
/// parent_id may be empty for top-level assemblies.
class BomParser {
public:
    /// Parses from an already-open stream. Throws ParseError on malformed rows.
    static std::vector<Part> Parse(std::istream& input);

    /// Convenience overload: opens the file at `path` and parses it.
    /// Throws std::runtime_error if the file can't be opened.
    static std::vector<Part> ParseFile(const std::string& path);
};

} // namespace bom
