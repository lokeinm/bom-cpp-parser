#include "bom/BomTree.hpp"

#include <algorithm>
#include <functional>
#include <unordered_map>
#include <unordered_set>

namespace bom {

BomTree::BomTree(std::vector<Part> parts) : parts_(std::move(parts)) {
    std::unordered_set<std::string> knownIds;
    for (const auto& part : parts_) {
        knownIds.insert(part.id);
    }

    for (const auto& part : parts_) {
        if (!part.parentId.empty() && knownIds.find(part.parentId) == knownIds.end()) {
            missingComponents_.push_back(part.id);
        }
    }
}

std::vector<RollupEntry> BomTree::rollup() const {
    // Index parts by id, and children by parentId, for O(1) lookups during traversal.
    std::unordered_map<std::string, const Part*> byId;
    std::unordered_map<std::string, std::vector<const Part*>> childrenOf;

    for (const auto& part : parts_) {
        byId[part.id] = &part;
    }
    for (const auto& part : parts_) {
        // Only link a child under a parent that actually exists; orphans (parentId
        // set but unresolvable) are handled separately via missingComponents().
        if (!part.parentId.empty() && byId.count(part.parentId)) {
            childrenOf[part.parentId].push_back(&part);
        }
    }

    std::unordered_map<std::string, long long> totals;

    // DFS multiplies quantity-per-parent down the tree: a part's total is its
    // own quantityPerParent times its parent's total.
    std::function<void(const Part&, long long)> visit =
        [&](const Part& part, long long parentTotal) {
            long long total = part.parentId.empty()
                                   ? std::max(1, part.quantityPerParent) // top-level: build N assemblies (default 1)
                                   : parentTotal * part.quantityPerParent;
            totals[part.id] += total;

            for (const auto* child : childrenOf[part.id]) {
                visit(*child, total);
            }
        };

    // Only top-level assemblies (no parentId) seed the traversal; the DFS above
    // walks down to every descendant from there. Orphaned parts (parentId set
    // but unresolvable) are never visited — they're reported via
    // missingComponents() instead of silently rolled up with a bogus quantity.
    for (const auto& part : parts_) {
        if (part.parentId.empty()) {
            visit(part, 0);
        }
    }

    // Any part whose parentId resolves to a real, known part yet was never
    // reached from a root cannot be reached at all: by construction, a part
    // inside (or hanging off) a parent-pointer cycle (e.g. A's parent is B and
    // B's parent is A) has no path back to any root. Rather than silently
    // dropping it from the rollup, treat that as the structural error it is.
    for (const auto& part : parts_) {
        bool hasResolvableParent = !part.parentId.empty() && byId.count(part.parentId) > 0;
        bool wasReached = totals.count(part.id) > 0;
        if (hasResolvableParent && !wasReached) {
            throw CycleError(part.id);
        }
    }

    std::vector<RollupEntry> result;
    result.reserve(totals.size());
    for (const auto& [id, qty] : totals) {
        result.push_back(RollupEntry{id, byId.at(id)->description, qty});
    }
    return result;
}

} // namespace bom
