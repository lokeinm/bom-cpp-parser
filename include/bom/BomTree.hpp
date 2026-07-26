#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "bom/Part.hpp"

namespace bom {

/// A part's rolled-up total quantity across the whole assembly, e.g. a screw
/// used 4x per bracket, in an assembly built with 3 brackets, rolls up to 12.
struct RollupEntry {
    std::string id;
    std::string description;
    long long totalQuantity = 0;
};

/// Thrown when the BOM contains a parent/child cycle (e.g. A is built from B,
/// and B is built from A) — a real error that would make quantities infinite.
class CycleError : public std::runtime_error {
public:
    explicit CycleError(const std::string& partId)
        : std::runtime_error("Cycle detected in BOM at part '" + partId + "'") {}
};

/// Builds a parent/child tree out of a flat list of BOM rows and answers the
/// two questions an engineer actually wants from a BOM:
///   1. Are there any components that reference a parent that doesn't exist?
///   2. Given the tree, how many of each part are needed in total?
class BomTree {
public:
    explicit BomTree(std::vector<Part> parts);

    /// Part ids that list a parentId which isn't any known part's id.
    /// These are data-entry errors — orphaned components.
    const std::vector<std::string>& missingComponents() const { return missingComponents_; }

    /// Total quantity needed of every part, multiplying quantities down from
    /// each top-level assembly (parts with no parentId, or parentId is itself
    /// missing/unresolvable). Orphaned parts are skipped, not counted.
    /// Throws CycleError if the BOM isn't actually a tree.
    std::vector<RollupEntry> rollup() const;

private:
    std::vector<Part> parts_;
    std::vector<std::string> missingComponents_;
};

} // namespace bom
