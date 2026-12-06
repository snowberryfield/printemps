/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;

/*****************************************************************************/
class TestVariableType : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestVariableType, VariableTypeMap) {
    using namespace printemps::model_component;
    EXPECT_EQ(VariableType::Binary, VariableTypeMap.at("Binary"));
    EXPECT_EQ(VariableType::Integer, VariableTypeMap.at("Integer"));
    EXPECT_EQ(VariableType::Selection, VariableTypeMap.at("Selection"));
    EXPECT_EQ(VariableType::DependentBinary,
              VariableTypeMap.at("Dependent Binary"));
    EXPECT_EQ(VariableType::DependentInteger,
              VariableTypeMap.at("Dependent Integer"));
    EXPECT_EQ(5, static_cast<int>(VariableTypeMap.size()));
}

/*****************************************************************************/
TEST_F(TestVariableType, VariableTypeInverseMap) {
    using namespace printemps::model_component;
    EXPECT_EQ("Binary", VariableTypeInverseMap.at(VariableType::Binary));
    EXPECT_EQ("Integer", VariableTypeInverseMap.at(VariableType::Integer));
    EXPECT_EQ("Selection", VariableTypeInverseMap.at(VariableType::Selection));
    EXPECT_EQ("Dependent Binary",
              VariableTypeInverseMap.at(VariableType::DependentBinary));
    EXPECT_EQ("Dependent Integer",
              VariableTypeInverseMap.at(VariableType::DependentInteger));
    EXPECT_EQ(5, static_cast<int>(VariableTypeInverseMap.size()));
}

/*****************************************************************************/
TEST_F(TestVariableType, VariableTypeShortInverseMap) {
    using namespace printemps::model_component;
    EXPECT_EQ("Binary", VariableTypeShortInverseMap.at(VariableType::Binary));
    EXPECT_EQ("Int", VariableTypeShortInverseMap.at(VariableType::Integer));
    EXPECT_EQ("Select",
              VariableTypeShortInverseMap.at(VariableType::Selection));
    EXPECT_EQ("DepBin",
              VariableTypeShortInverseMap.at(VariableType::DependentBinary));
    EXPECT_EQ("DepInt",
              VariableTypeShortInverseMap.at(VariableType::DependentInteger));
    EXPECT_EQ(5, static_cast<int>(VariableTypeShortInverseMap.size()));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
