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
class TestMPSWriter : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }

    static double find_sensitivity(
        const std::vector<std::pair<int, double>> &a_SENSITIVITIES,
        const mip::MIP &a_MIP, const std::string &a_VARIABLE_NAME) {
        const int INDEX =
            a_MIP.variable_name_to_index_map.at(a_VARIABLE_NAME, -1);
        if (INDEX < 0) {
            return 0.0;
        }
        for (const auto &pair : a_SENSITIVITIES) {
            if (pair.first == INDEX) {
                return pair.second;
            }
        }
        return 0.0;
    }
};

/*****************************************************************************/
TEST_F(TestMPSWriter, to_string) {
    const std::string LP_CONTENT = R"(
Maximize
 obj: 3 b1 - 2 g1 + 4 g2 - g3 + 7
Subject To
 c1: b1 + g1 <= 10
 c2: g2 - g3 = 2
 c3: 2 b1 + g3 >= -3
Bounds
 -4 <= g1 <= 8
 g2 free
 g3 = 5
Generals
 g1 g2 g3
Binaries
 b1
End
)";

    mip::MIP original;
    mip::lp::LPReader::read_string(LP_CONTENT, &original);
    original.name = "roundtrip_mps_test";

    const std::string MPS_OUTPUT = mip::mps::MPSWriter::to_string(original);
    mip::MIP          restored;
    mip::mps::MPSReader::read_string(MPS_OUTPUT, &restored);

    EXPECT_EQ(original.objective.is_minimization,
              restored.objective.is_minimization);
    EXPECT_DOUBLE_EQ(original.objective.constant, restored.objective.constant);
    EXPECT_EQ(original.variables.size(), restored.variables.size());
    EXPECT_EQ(original.constraints.size(), restored.constraints.size());

    for (const auto &original_variable : original.variables) {
        const auto &restored_variable =
            restored.variable(original_variable.name);
        EXPECT_EQ(original_variable.type, restored_variable.type);
        EXPECT_EQ(original_variable.is_fixed, restored_variable.is_fixed);
        EXPECT_EQ(original_variable.integer_lower_bound,
                  restored_variable.integer_lower_bound);
        EXPECT_EQ(original_variable.integer_upper_bound,
                  restored_variable.integer_upper_bound);
        if (original_variable.is_fixed) {
            EXPECT_EQ(original_variable.integer_fixed_value,
                      restored_variable.integer_fixed_value);
        }
    }

    for (const auto &original_constraint : original.constraints) {
        const auto &restored_constraint =
            restored.constraint(original_constraint.name);
        EXPECT_EQ(original_constraint.sense, restored_constraint.sense);
        EXPECT_DOUBLE_EQ(original_constraint.rhs, restored_constraint.rhs);
        for (const auto &original_variable : original.variables) {
            EXPECT_DOUBLE_EQ(
                find_sensitivity(original_constraint.sensitivities, original,
                                 original_variable.name),
                find_sensitivity(restored_constraint.sensitivities, restored,
                                 original_variable.name));
        }
    }
}

/*****************************************************************************/
TEST_F(TestMPSWriter, write) {
    mip::MIP                             original = mip::read("./dat/mps/test_00.mps");
    test_utility::ScopedWorkingDirectory working_directory;
    const std::string                    OUTPUT_FILE =
        working_directory.path("test_mps_writer_output.mps");

    mip::mps::MPSWriter::write(OUTPUT_FILE, original);

    mip::MIP restored;
    mip::mps::MPSReader::read(OUTPUT_FILE, &restored);
    EXPECT_EQ(original.variables.size(), restored.variables.size());
    EXPECT_EQ(original.constraints.size(), restored.constraints.size());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
