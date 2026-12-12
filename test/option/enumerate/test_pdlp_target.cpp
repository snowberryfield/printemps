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
TEST(TestPDLPTarget, PDLPTargetMap) {
    using namespace printemps::option::pdlp_target;
    EXPECT_EQ(Binary, PDLPTargetMap.at("Binary"));
    EXPECT_EQ(All, PDLPTargetMap.at("All"));
}

/*****************************************************************************/
TEST(TestPDLPTarget, PDLPTargetInverseMap) {
    using namespace printemps::option::pdlp_target;
    EXPECT_EQ("Binary", PDLPTargetInverseMap.at(Binary));
    EXPECT_EQ("All", PDLPTargetInverseMap.at(All));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
