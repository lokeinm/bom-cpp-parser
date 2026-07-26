#pragma once

#include <string>

namespace bom {

/// One line of a bill-of-materials CSV: a part, how many are needed for one
/// unit of its parent, and which part (if any) it installs into.
/// A part with an empty parentId is a top-level assembly.
struct Part {
    std::string id;
    std::string parentId;         // empty = top-level assembly
    std::string description;
    int quantityPerParent = 0;    // qty needed per one unit of the parent
};

} // namespace bom
