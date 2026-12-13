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
class TestLPReader : public ::testing::Test {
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
TEST_F(TestLPReader, initialize) {
    mip::lp::LPReader reader;
    reader.initialize();
    mip::MIP mip_data;
    reader.setup(&mip_data);
    reader.read_string("Minimize\n x1\nEnd\n");
    EXPECT_EQ(1u, mip_data.variables.size());
}

/*****************************************************************************/
TEST_F(TestLPReader, setup) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestLPReader, read_string) {
    /**
     * Basic minimization with comments, bounds, generals, and binaries.
     */
    {
        const std::string LP_CONTENT = R"(
\ Basic LP test with comments
Minimize
 obj: 2 x1 - 3.5 x2
      + x3 + 10
Subject To
 c1: x1 + 2 x2 - x3 <= 15
 c2: 3 x1 - x2 = 4.5
 c3: x2 + 4 x3 >= -2
Bounds
 -5 <= x1 <= 10
 x2 free
 x3 = 1
Generals
 x1
Binaries
 x3
End
)";

        mip::MIP mip_data;
        mip::lp::LPReader::read_string(LP_CONTENT, &mip_data);

        EXPECT_TRUE(mip_data.objective.is_minimization);
        EXPECT_EQ("obj", mip_data.objective.name);
        EXPECT_DOUBLE_EQ(10.0, mip_data.objective.constant);
        EXPECT_DOUBLE_EQ(2.0, find_sensitivity(mip_data.objective.sensitivities,
                                               mip_data, "x1"));
        EXPECT_DOUBLE_EQ(
            -3.5,
            find_sensitivity(mip_data.objective.sensitivities, mip_data, "x2"));
        EXPECT_DOUBLE_EQ(1.0, find_sensitivity(mip_data.objective.sensitivities,
                                               mip_data, "x3"));

        ASSERT_EQ(3u, mip_data.constraints.size());

        {
            const auto &c1 = mip_data.constraint("c1");
            EXPECT_EQ(mip::MIPConstraintSense::Less, c1.sense);
            EXPECT_DOUBLE_EQ(15.0, c1.rhs);
            EXPECT_DOUBLE_EQ(
                1.0, find_sensitivity(c1.sensitivities, mip_data, "x1"));
            EXPECT_DOUBLE_EQ(
                2.0, find_sensitivity(c1.sensitivities, mip_data, "x2"));
            EXPECT_DOUBLE_EQ(
                -1.0, find_sensitivity(c1.sensitivities, mip_data, "x3"));
        }

        {
            const auto &c2 = mip_data.constraint("c2");
            EXPECT_EQ(mip::MIPConstraintSense::Equal, c2.sense);
            EXPECT_DOUBLE_EQ(4.5, c2.rhs);
            EXPECT_DOUBLE_EQ(
                3.0, find_sensitivity(c2.sensitivities, mip_data, "x1"));
            EXPECT_DOUBLE_EQ(
                -1.0, find_sensitivity(c2.sensitivities, mip_data, "x2"));
        }

        {
            const auto &c3 = mip_data.constraint("c3");
            EXPECT_EQ(mip::MIPConstraintSense::Greater, c3.sense);
            EXPECT_DOUBLE_EQ(-2.0, c3.rhs);
            EXPECT_DOUBLE_EQ(
                1.0, find_sensitivity(c3.sensitivities, mip_data, "x2"));
            EXPECT_DOUBLE_EQ(
                4.0, find_sensitivity(c3.sensitivities, mip_data, "x3"));
        }

        {
            const auto &x1 = mip_data.variable("x1");
            EXPECT_EQ(mip::MIPVariableType::Integer, x1.type);
            EXPECT_EQ(-5, x1.integer_lower_bound);
            EXPECT_EQ(10, x1.integer_upper_bound);
            EXPECT_FALSE(x1.is_fixed);
        }

        {
            const auto &x2 = mip_data.variable("x2");
            EXPECT_EQ(mip::MIPVariableType::Continuous, x2.type);
            EXPECT_EQ(constant::INT_HALF_MIN, x2.integer_lower_bound);
            EXPECT_EQ(constant::INT_HALF_MAX, x2.integer_upper_bound);
            EXPECT_DOUBLE_EQ(-HUGE_VAL, x2.continuous_lower_bound);
            EXPECT_DOUBLE_EQ(HUGE_VAL, x2.continuous_upper_bound);
        }

        {
            const auto &x3 = mip_data.variable("x3");
            EXPECT_EQ(mip::MIPVariableType::Integer, x3.type);
            EXPECT_TRUE(x3.is_fixed);
            EXPECT_EQ(1, x3.integer_fixed_value);
            EXPECT_EQ(1, x3.integer_lower_bound);
            EXPECT_EQ(1, x3.integer_upper_bound);
        }
    }

    /**
     * Maximization, duplicate terms, unnamed constraint, scientific notation,
     * and keyword-like constraint label.
     */
    {
        const std::string LP_CONTENT = R"(
Maximize
 1.5e-2 x1 + 2.5e-2 x1 - x2 + x2 - 4
s.t.
 2 x1 + 3 x1 + 5 <= 20
 min: x1 + x2 >= 1
Bounds
 -inf <= x1 <= +infinity
Binaries
 x2
End
)";

        mip::MIP mip_data;
        mip::lp::LPReader::read_string(LP_CONTENT, &mip_data);

        EXPECT_FALSE(mip_data.objective.is_minimization);
        EXPECT_DOUBLE_EQ(-4.0, mip_data.objective.constant);
        EXPECT_DOUBLE_EQ(
            0.04,
            find_sensitivity(mip_data.objective.sensitivities, mip_data, "x1"));
        EXPECT_DOUBLE_EQ(0.0, find_sensitivity(mip_data.objective.sensitivities,
                                               mip_data, "x2"));

        ASSERT_EQ(2u, mip_data.constraints.size());
        EXPECT_EQ("c_0", mip_data.constraints[0].name);
        EXPECT_DOUBLE_EQ(5.0,
                         find_sensitivity(mip_data.constraints[0].sensitivities,
                                          mip_data, "x1"));
        EXPECT_DOUBLE_EQ(15.0, mip_data.constraints[0].rhs);

        EXPECT_EQ("min", mip_data.constraints[1].name);
        EXPECT_EQ(mip::MIPConstraintSense::Greater,
                  mip_data.constraints[1].sense);
        EXPECT_DOUBLE_EQ(1.0, mip_data.constraints[1].rhs);

        const auto &x1 = mip_data.variable("x1");
        EXPECT_EQ(constant::INT_HALF_MIN, x1.integer_lower_bound);
        EXPECT_EQ(constant::INT_HALF_MAX, x1.integer_upper_bound);

        const auto &x2 = mip_data.variable("x2");
        EXPECT_EQ(mip::MIPVariableType::Integer, x2.type);
        EXPECT_EQ(0, x2.integer_lower_bound);
        EXPECT_EQ(1, x2.integer_upper_bound);
    }

    /**
     * Error cases.
     */
    {
        mip::MIP mip_data;
        EXPECT_THROW(mip::lp::LPReader::read_string(
                         "Subject To\n x1 <= 1\nEnd\n", &mip_data),
                     std::runtime_error);
        EXPECT_THROW(mip::lp::LPReader::read_string(
                         "Minimize\n x1\nSubject To\n x1 <= 1\n", &mip_data),
                     std::runtime_error);
        EXPECT_THROW(mip::lp::LPReader::read_string(
                         "Minimize\n x1 + [ x1 ^ 2 ] / 2\nEnd\n", &mip_data),
                     std::runtime_error);
        EXPECT_THROW(
            mip::lp::LPReader::read_string(
                "Minimize\n x1\nSOS\n s1: S1:: x1:1\nEnd\n", &mip_data),
            std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestLPReader, read) {
    test_utility::ScopedWorkingDirectory working_directory;
    const std::string                    LP_FILE =
        working_directory.path("test_lp_reader_input.lp");
    {
        std::ofstream ofs(LP_FILE);
        ofs << "Minimize\n"
            << " obj: x1 + 2 x2\n"
            << "Subject To\n"
            << " c1: x1 + x2 >= 1\n"
            << "Binaries\n"
            << " x1 x2\n"
            << "End\n";
    }

    mip::MIP mip_data;
    mip::lp::LPReader::read(LP_FILE, &mip_data);
    EXPECT_TRUE(mip_data.objective.is_minimization);
    EXPECT_EQ(2u, mip_data.variables.size());
    EXPECT_EQ(1u, mip_data.constraints.size());

    EXPECT_THROW(mip::lp::LPReader::read(
                     working_directory.path("nonexistent.lp"), &mip_data),
                 std::runtime_error);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
