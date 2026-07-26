#include <gtest/gtest.h>

#include <sstream>

#include "bom/BomParser.hpp"

using bom::BomParser;
using bom::ParseError;

TEST(BomParser, ParsesWellFormedRows) {
    std::istringstream in(
        "part_id,parent_id,description,quantity\n"
        "ASM-100,,Gearbox Assembly,1\n"
        "MFG-201,ASM-100,Housing,1\n");

    auto parts = BomParser::Parse(in);

    ASSERT_EQ(parts.size(), 2u);
    EXPECT_EQ(parts[0].id, "ASM-100");
    EXPECT_TRUE(parts[0].parentId.empty());
    EXPECT_EQ(parts[0].description, "Gearbox Assembly");
    EXPECT_EQ(parts[0].quantityPerParent, 1);

    EXPECT_EQ(parts[1].id, "MFG-201");
    EXPECT_EQ(parts[1].parentId, "ASM-100");
}

TEST(BomParser, SkipsBlankLines) {
    std::istringstream in(
        "part_id,parent_id,description,quantity\n"
        "\n"
        "ASM-100,,Gearbox Assembly,1\n"
        "\n");

    auto parts = BomParser::Parse(in);
    ASSERT_EQ(parts.size(), 1u);
}

TEST(BomParser, RejectsWrongColumnCount) {
    std::istringstream in(
        "part_id,parent_id,description,quantity\n"
        "ASM-100,,Gearbox Assembly\n"); // missing quantity column

    EXPECT_THROW(BomParser::Parse(in), ParseError);
}

TEST(BomParser, RejectsNonNumericQuantity) {
    std::istringstream in(
        "part_id,parent_id,description,quantity\n"
        "ASM-100,,Gearbox Assembly,many\n");

    EXPECT_THROW(BomParser::Parse(in), ParseError);
}

TEST(BomParser, RejectsNegativeQuantity) {
    std::istringstream in(
        "part_id,parent_id,description,quantity\n"
        "ASM-100,,Gearbox Assembly,-3\n");

    EXPECT_THROW(BomParser::Parse(in), ParseError);
}

TEST(BomParser, RejectsMissingPartId) {
    std::istringstream in(
        "part_id,parent_id,description,quantity\n"
        ",,Gearbox Assembly,1\n");

    EXPECT_THROW(BomParser::Parse(in), ParseError);
}

TEST(BomParser, ParseFileThrowsOnMissingFile) {
    EXPECT_THROW(BomParser::ParseFile("/no/such/file.csv"), std::runtime_error);
}
