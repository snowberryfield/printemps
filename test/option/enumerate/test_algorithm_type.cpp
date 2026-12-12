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
TEST(TestAlgorithmType, AlgorithmTypeMap) {
    using namespace printemps::option::algorithm_type;
    EXPECT_EQ(PDLP, AlgorithmTypeMap.at("PDLP"));
    EXPECT_EQ(CDCL, AlgorithmTypeMap.at("CDCL"));
    EXPECT_EQ(LagrangeDual, AlgorithmTypeMap.at("LagrangeDual"));
    EXPECT_EQ(LocalSearch, AlgorithmTypeMap.at("LocalSearch"));
    EXPECT_EQ(TabuSearch, AlgorithmTypeMap.at("TabuSearch"));
}

/*****************************************************************************/
TEST(TestAlgorithmType, AlgorithmTypeInverseMap) {
    using namespace printemps::option::algorithm_type;
    EXPECT_EQ("PDLP", AlgorithmTypeInverseMap.at(PDLP));
    EXPECT_EQ("CDCL", AlgorithmTypeInverseMap.at(CDCL));
    EXPECT_EQ("LagrangeDual", AlgorithmTypeInverseMap.at(LagrangeDual));
    EXPECT_EQ("LocalSearch", AlgorithmTypeInverseMap.at(LocalSearch));
    EXPECT_EQ("TabuSearch", AlgorithmTypeInverseMap.at(TabuSearch));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
