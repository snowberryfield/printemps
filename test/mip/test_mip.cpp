/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>
#include "common/scoped_working_directory.h"

namespace {
using namespace printemps;

/*****************************************************************************/
class TestMIP : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestMIP, initialize) {
    mip::MIP mip_data;
    EXPECT_EQ("", mip_data.name);
    EXPECT_TRUE(mip_data.variables.empty());
    EXPECT_TRUE(mip_data.constraints.empty());
    EXPECT_TRUE(mip_data.variable_names.empty());
    EXPECT_TRUE(mip_data.constraint_names.empty());
    EXPECT_EQ(0, mip_data.indexed_variables_size);
    EXPECT_EQ(0, mip_data.indexed_constraints_size);
}

/*****************************************************************************/
TEST_F(TestMIP, setup_variable_name_to_index_map) {
    mip::MIP mip_data;
    mip_data.variables.emplace_back();
    mip_data.variables.back().name = "x_0";
    mip_data.setup_variable_name_to_index_map();
    EXPECT_EQ(1, mip_data.indexed_variables_size);
    EXPECT_EQ("x_0", mip_data.variable("x_0").name);
}

/*****************************************************************************/
TEST_F(TestMIP, ensure_variable_name_to_index_map) {
    mip::MIP mip_data;
    mip_data.variables.emplace_back();
    mip_data.variables.back().name = "x_0";
    mip_data.ensure_variable_name_to_index_map();
    EXPECT_EQ(1, mip_data.indexed_variables_size);
    EXPECT_EQ("x_0", mip_data.variable("x_0").name);
}

/*****************************************************************************/
TEST_F(TestMIP, setup_constraint_name_to_index_map) {
    mip::MIP mip_data;
    mip_data.constraints.emplace_back();
    mip_data.constraints.back().name = "c_0";
    mip_data.setup_constraint_name_to_index_map();
    EXPECT_EQ(1, mip_data.indexed_constraints_size);
    EXPECT_EQ("c_0", mip_data.constraint("c_0").name);
}

/*****************************************************************************/
TEST_F(TestMIP, ensure_constraint_name_to_index_map) {
    mip::MIP mip_data;
    mip_data.constraints.emplace_back();
    mip_data.constraints.back().name = "c_0";
    mip_data.ensure_constraint_name_to_index_map();
    EXPECT_EQ(1, mip_data.indexed_constraints_size);
    EXPECT_EQ("c_0", mip_data.constraint("c_0").name);
}

/*****************************************************************************/
TEST_F(TestMIP, variable) {
    mip::MIP mip_data("./dat/mps/test_00.mps");
    EXPECT_EQ("x_0", mip_data.variable("x_0").name);
    EXPECT_THROW(mip_data.variable("nonexistent"), std::out_of_range);

    const mip::MIP &CONST_MIP = mip_data;
    EXPECT_EQ("x_0", CONST_MIP.variable("x_0").name);
    EXPECT_THROW(CONST_MIP.variable("nonexistent"), std::out_of_range);
}

/*****************************************************************************/
TEST_F(TestMIP, constraint) {
    mip::MIP mip_data("./dat/mps/test_00.mps");
    EXPECT_EQ("_C1", mip_data.constraint("_C1").name);
    EXPECT_THROW(mip_data.constraint("nonexistent"), std::out_of_range);

    const mip::MIP &CONST_MIP = mip_data;
    EXPECT_EQ("_C1", CONST_MIP.constraint("_C1").name);
    EXPECT_THROW(CONST_MIP.constraint("nonexistent"), std::out_of_range);
}

/*****************************************************************************/
TEST_F(TestMIP, read) {
    mip::MIP mip_data;
    mip_data.read("./dat/mps/test_00.mps");
    EXPECT_EQ(60u, mip_data.variables.size());
    EXPECT_EQ(3u, mip_data.constraints.size());

    EXPECT_THROW(mip_data.read("unsupported.xyz"), std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestMIP, read_mps) {
    /// This test is covered by read() and test_mps_reader.cpp.
}

/*****************************************************************************/
TEST_F(TestMIP, read_lp) {
    /// This test is covered by write() and test_lp_reader.cpp.
}

/*****************************************************************************/
TEST_F(TestMIP, to_mps_string) {
    /// This test is covered by test_mps_writer.cpp.
}

/*****************************************************************************/
TEST_F(TestMIP, to_lp_string) {
    /// This test is covered by test_lp_writer.cpp.
}

/*****************************************************************************/
TEST_F(TestMIP, write) {
    mip::MIP                             original("./dat/mps/test_00.mps");
    test_utility::ScopedWorkingDirectory working_directory;

    const std::string LP_FILE = working_directory.path("test_mip_dispatch.lp");
    const std::string MPS_FILE =
        working_directory.path("test_mip_dispatch.mps");

    original.write(LP_FILE);
    original.write(MPS_FILE);

    mip::MIP from_lp;
    from_lp.read(LP_FILE);
    EXPECT_EQ(original.variables.size(), from_lp.variables.size());
    EXPECT_EQ(original.constraints.size(), from_lp.constraints.size());

    mip::MIP from_mps;
    from_mps.read(MPS_FILE);
    EXPECT_EQ(original.variables.size(), from_mps.variables.size());
    EXPECT_EQ(original.constraints.size(), from_mps.constraints.size());

    EXPECT_THROW(original.write(working_directory.path("unsupported.xyz")),
                 std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestMIP, write_mps) {
    /// This test is covered by write() and test_mps_writer.cpp.
}

/*****************************************************************************/
TEST_F(TestMIP, write_lp) {
    /// This test is covered by write() and test_lp_writer.cpp.
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
