#include <gtest/gtest.h>

#include <algorithm>

#include "bom/BomTree.hpp"

using bom::BomTree;
using bom::CycleError;
using bom::Part;
using bom::RollupEntry;

namespace {

long long QuantityOf(const std::vector<RollupEntry>& entries, const std::string& id) {
    auto it = std::find_if(entries.begin(), entries.end(),
                            [&](const RollupEntry& e) { return e.id == id; });
    return it == entries.end() ? -1 : it->totalQuantity;
}

} // namespace

TEST(BomTree, NoMissingComponentsWhenEveryParentExists) {
    std::vector<Part> parts = {
        {"ASM-100", "", "Gearbox", 1},
        {"MFG-201", "ASM-100", "Housing", 1},
    };
    BomTree tree(parts);
    EXPECT_TRUE(tree.missingComponents().empty());
}

TEST(BomTree, FlagsComponentWithUnknownParent) {
    std::vector<Part> parts = {
        {"ASM-100", "", "Gearbox", 1},
        {"PUR-999", "DOES-NOT-EXIST", "Mystery Bolt", 4},
    };
    BomTree tree(parts);

    ASSERT_EQ(tree.missingComponents().size(), 1u);
    EXPECT_EQ(tree.missingComponents()[0], "PUR-999");
}

TEST(BomTree, RollupMultipliesQuantityDownTheTree) {
    // 2 gearboxes, each with 1 housing, each housing needs 4 bolts
    // -> bolts total = 2 * 1 * 4 = 8
    std::vector<Part> parts = {
        {"ASM-100", "", "Gearbox", 2},
        {"MFG-201", "ASM-100", "Housing", 1},
        {"PUR-301", "MFG-201", "Bolt", 4},
    };
    BomTree tree(parts);
    auto entries = tree.rollup();

    EXPECT_EQ(QuantityOf(entries, "ASM-100"), 2);
    EXPECT_EQ(QuantityOf(entries, "MFG-201"), 2);
    EXPECT_EQ(QuantityOf(entries, "PUR-301"), 8);
}

TEST(BomTree, TopLevelAssemblyDefaultsToOneIfQuantityIsZero) {
    std::vector<Part> parts = {
        {"ASM-100", "", "Gearbox", 0}, // quantity 0 at top level still means "build 1"
    };
    BomTree tree(parts);
    auto entries = tree.rollup();

    EXPECT_EQ(QuantityOf(entries, "ASM-100"), 1);
}

TEST(BomTree, OrphanedPartsAreExcludedFromRollup) {
    std::vector<Part> parts = {
        {"ASM-100", "", "Gearbox", 1},
        {"PUR-999", "GHOST-PARENT", "Orphan Bolt", 4},
    };
    BomTree tree(parts);
    auto entries = tree.rollup();

    EXPECT_EQ(QuantityOf(entries, "PUR-999"), -1); // not present in rollup at all
}

TEST(BomTree, MultipleSiblingsRollUpIndependently) {
    std::vector<Part> parts = {
        {"ASM-100", "", "Panel", 1},
        {"PUR-301", "ASM-100", "LED", 3},
        {"PUR-302", "ASM-100", "Button", 5},
    };
    BomTree tree(parts);
    auto entries = tree.rollup();

    EXPECT_EQ(QuantityOf(entries, "PUR-301"), 3);
    EXPECT_EQ(QuantityOf(entries, "PUR-302"), 5);
}

TEST(BomTree, DetectsDirectCycle) {
    // A's parent is B, and B's parent is A -- not a valid tree.
    std::vector<Part> parts = {
        {"A", "B", "Part A", 1},
        {"B", "A", "Part B", 1},
    };
    BomTree tree(parts);

    // Neither is a top-level root (both have a parentId), and both parents
    // resolve to a real part, so rollup() has to walk the cycle to find out.
    EXPECT_THROW(tree.rollup(), CycleError);
}
