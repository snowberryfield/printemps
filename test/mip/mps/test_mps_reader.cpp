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
class TestMPSReader : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestMPSReader, initialize) {
    mip::MIP            mps;
    mip::mps::MPSReader reader(&mps);
    EXPECT_EQ("", mps.name);
    EXPECT_TRUE(mps.variables.empty());
    EXPECT_TRUE(mps.constraints.empty());
    EXPECT_TRUE(mps.variable_names.empty());
    EXPECT_TRUE(mps.constraint_names.empty());
}

/*****************************************************************************/
TEST_F(TestMPSReader, parse_value) {
    mip::MIP            mps;
    mip::mps::MPSReader reader(&mps);
    EXPECT_DOUBLE_EQ(0.0, reader.parse_value("0"));
    EXPECT_DOUBLE_EQ(1.0, reader.parse_value("1"));
    EXPECT_DOUBLE_EQ(-1.0, reader.parse_value("-1"));
    EXPECT_DOUBLE_EQ(100.0, reader.parse_value("100"));
    EXPECT_DOUBLE_EQ(-100.0, reader.parse_value("-100"));
    EXPECT_DOUBLE_EQ(0.1, reader.parse_value("0.1"));
    EXPECT_DOUBLE_EQ(-0.1, reader.parse_value("-0.1"));
    EXPECT_DOUBLE_EQ(1E10, reader.parse_value("1E10"));
    EXPECT_DOUBLE_EQ(-1E10, reader.parse_value("-1E10"));
    EXPECT_DOUBLE_EQ(1E-10, reader.parse_value("1E-10"));
    EXPECT_DOUBLE_EQ(-1E-10, reader.parse_value("-1E-10"));
    EXPECT_DOUBLE_EQ(3.14159, reader.parse_value("3.14159"));
    EXPECT_DOUBLE_EQ(-3.14159, reader.parse_value("-3.14159"));
    ASSERT_THROW(reader.parse_value("hoge"), std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestMPSReader, parse_name) {
    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"NAME", "problem"};
        reader.parse_name(items);
        EXPECT_EQ("problem", mps.name);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"problem"};
        reader.parse_name(items);
        EXPECT_EQ("problem", mps.name);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"NAME", "problem", "extra"};
        ASSERT_THROW(reader.parse_name(items), std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, parse_objsense) {
    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"OBJSENSE", "minimization"};
        reader.parse_objsense(items);
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"OBJSENSE", "minimize"};
        reader.parse_objsense(items);
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"OBJSENSE", "min"};
        reader.parse_objsense(items);
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"minimization"};
        reader.parse_objsense(items);
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"minimize"};
        reader.parse_objsense(items);
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"min"};
        reader.parse_objsense(items);
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"OBJSENSE", "maximization"};
        reader.parse_objsense(items);
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"OBJSENSE", "maximize"};
        reader.parse_objsense(items);
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"OBJSENSE", "max"};
        reader.parse_objsense(items);
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"maximization"};
        reader.parse_objsense(items);
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"maximize"};
        reader.parse_objsense(items);
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"max"};
        reader.parse_objsense(items);
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"OBJSENSE", "minimization",
                                               "extra"};
        ASSERT_THROW(reader.parse_objsense(items), std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, parse_objname) {
    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"OBJNAME", "obj"};
        reader.parse_objname(items);
        EXPECT_EQ("obj", mps.objective.name);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"obj"};
        reader.parse_objname(items);
        EXPECT_EQ("obj", mps.objective.name);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"OBJNAME", "obj", "extra"};
        ASSERT_THROW(reader.parse_objname(items), std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, parse_rows) {
    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"E", "c1"};
        reader.parse_rows(items);
        EXPECT_EQ("c1", mps.constraint("c1").name);
        EXPECT_EQ(mip::MIPConstraintSense::Equal, mps.constraint("c1").sense);
        EXPECT_TRUE(mps.objective.name.empty());
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"E", "c1", "extra"};
        reader.parse_rows(items);
        EXPECT_EQ("c1", mps.constraint("c1").name);
        EXPECT_EQ(mip::MIPConstraintSense::Equal, mps.constraint("c1").sense);
        EXPECT_TRUE(mps.objective.name.empty());
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"L", "c2"};
        reader.parse_rows(items);
        EXPECT_EQ("c2", mps.constraint("c2").name);
        EXPECT_EQ(mip::MIPConstraintSense::Less, mps.constraint("c2").sense);
        EXPECT_TRUE(mps.objective.name.empty());
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"G", "c3"};
        reader.parse_rows(items);
        EXPECT_EQ("c3", mps.constraint("c3").name);
        EXPECT_EQ(mip::MIPConstraintSense::Greater, mps.constraint("c3").sense);
        EXPECT_TRUE(mps.objective.name.empty());
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"N", "obj"};
        reader.parse_rows(items);
        EXPECT_EQ("obj", mps.objective.name);
        EXPECT_EQ(-1, mps.constraint_name_to_index_map.at("obj", -1));
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"N", "obj", "extra"};
        reader.parse_rows(items);
        EXPECT_EQ("obj", mps.objective.name);
        EXPECT_EQ(-1, mps.constraint_name_to_index_map.at("obj", -1));
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"X", "c4"};
        ASSERT_THROW(reader.parse_rows(items), std::runtime_error);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"E"};
        ASSERT_THROW(reader.parse_rows(items), std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, parse_columns) {
    {
        mip::MIP            mps;
        mip::mps::MPSReader reader(&mps);

        mip::MIPVariableType variable_type = mip::MIPVariableType::Continuous;

        std::vector<std::string_view> items;
        items = {"E", "c1"};
        reader.parse_rows(items);

        items = {"E", "c2"};
        reader.parse_rows(items);

        items = {"x1", "c1", "1.0", "c2", "2.0"};
        reader.parse_columns(items, &variable_type);

        auto get_sensitivity = [&](const mip::MIPConstraint &a_constraint,
                                   const std::string        &a_variable_name) {
            const int TARGET_VARIABLE_INDEX =
                mps.variable_name_to_index_map.at(a_variable_name);
            for (const auto &[variable_index, sensitivity] :
                 a_constraint.sensitivities) {
                if (variable_index == TARGET_VARIABLE_INDEX) {
                    return sensitivity;
                }
            }
            return 0.0;
        };

        EXPECT_EQ("x1", mps.variable("x1").name);
        EXPECT_EQ(mip::MIPVariableType::Continuous, mps.variable("x1").type);
        EXPECT_DOUBLE_EQ(1.0, get_sensitivity(mps.constraint("c1"), "x1"));
        EXPECT_DOUBLE_EQ(2.0, get_sensitivity(mps.constraint("c2"), "x1"));
    }

    {
        mip::MIP            mps;
        mip::mps::MPSReader reader(&mps);

        mip::MIPVariableType variable_type = mip::MIPVariableType::Continuous;

        std::vector<std::string_view> items;
        items = {"E", "c1"};
        reader.parse_rows(items);

        items = {"E", "c2"};
        reader.parse_rows(items);

        items = {"MARK", "'MARKER'", "'INTORG'"};
        reader.parse_columns(items, &variable_type);

        items = {"x1", "c1", "1.0", "c2", "2.0"};
        reader.parse_columns(items, &variable_type);

        items = {"MARK", "'MARKER'", "'INTEND'"};
        reader.parse_columns(items, &variable_type);

        items = {"x2", "c1", "1.0", "c2", "2.0"};
        reader.parse_columns(items, &variable_type);

        auto get_sensitivity = [&](const mip::MIPConstraint &a_constraint,
                                   const std::string        &a_variable_name) {
            const int TARGET_VARIABLE_INDEX =
                mps.variable_name_to_index_map.at(a_variable_name);
            for (const auto &[variable_index, sensitivity] :
                 a_constraint.sensitivities) {
                if (variable_index == TARGET_VARIABLE_INDEX) {
                    return sensitivity;
                }
            }
            return 0.0;
        };

        EXPECT_EQ("x1", mps.variable("x1").name);
        EXPECT_EQ(mip::MIPVariableType::Integer, mps.variable("x1").type);
        EXPECT_DOUBLE_EQ(1.0, get_sensitivity(mps.constraint("c1"), "x1"));
        EXPECT_DOUBLE_EQ(2.0, get_sensitivity(mps.constraint("c2"), "x1"));

        EXPECT_EQ("x2", mps.variable("x2").name);
        EXPECT_EQ(mip::MIPVariableType::Continuous, mps.variable("x2").type);
        EXPECT_DOUBLE_EQ(1.0, get_sensitivity(mps.constraint("c1"), "x2"));
        EXPECT_DOUBLE_EQ(2.0, get_sensitivity(mps.constraint("c2"), "x2"));
    }

    {
        mip::MIP             mps;
        mip::mps::MPSReader  reader(&mps);
        mip::MIPVariableType variable_type = mip::MIPVariableType::Continuous;

        std::vector<std::string_view> items;
        items = {"E", "c1"};
        reader.parse_rows(items);

        items = {"E", "c2"};
        reader.parse_rows(items);

        items = {"x1", "c1", "1.0", "c2"};
        ASSERT_THROW(reader.parse_columns(items, &variable_type),
                     std::runtime_error);
    }

    {
        mip::MIP             mps;
        mip::mps::MPSReader  reader(&mps);
        mip::MIPVariableType variable_type = mip::MIPVariableType::Continuous;

        std::vector<std::string_view> items;
        items = {"E", "c1"};
        reader.parse_rows(items);

        items = {"E", "c2"};
        reader.parse_rows(items);

        items = {"x1", "c1", "one", "c2", "2.0"};
        ASSERT_THROW(reader.parse_columns(items, &variable_type),
                     std::runtime_error);
    }

    {
        mip::MIP             mps;
        mip::mps::MPSReader  reader(&mps);
        mip::MIPVariableType variable_type = mip::MIPVariableType::Continuous;

        std::vector<std::string_view> items;
        items = {"E", "c1"};
        reader.parse_rows(items);

        items = {"E", "c2"};
        reader.parse_rows(items);

        items = {"x1", "c3", "1.0", "c4", "2.0"};
        ASSERT_THROW(reader.parse_columns(items, &variable_type),
                     std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, parse_rhs) {
    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> rows1 = {"E", "_C1"};
        std::vector<std::string_view> rows2 = {"E", "_C2"};
        reader.parse_rows(rows1);
        reader.parse_rows(rows2);
        std::vector<std::string_view> items = {"rhs1", "_C1", "10", "_C2",
                                               "20"};
        reader.parse_rhs(items);
        EXPECT_EQ(10, mps.constraint("_C1").rhs);
        EXPECT_EQ(20, mps.constraint("_C2").rhs);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"rhs1", "_C1", "10", "_C2"};
        ASSERT_THROW(reader.parse_rhs(items), std::runtime_error);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> rows1 = {"E", "_C1"};
        std::vector<std::string_view> rows2 = {"E", "_C2"};
        reader.parse_rows(rows1);
        reader.parse_rows(rows2);
        std::vector<std::string_view> items = {"rhs1", "_C1", "ten", "_C2",
                                               "20"};
        ASSERT_THROW(reader.parse_rhs(items), std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, parse_range) {
    /// This test is covered by read_mps_01 and read_mps_02 below.
}

/*****************************************************************************/
TEST_F(TestMPSReader, parse_bounds) {
    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"FR", "bnd", "x_0"};
        reader.parse_bounds(items);
        auto x_0 = mps.variable("x_0");
        EXPECT_EQ("x_0", x_0.name);
        EXPECT_TRUE(x_0.is_bound_defined);
        EXPECT_FALSE(x_0.is_fixed);
        EXPECT_EQ(mip::MIPVariableType::Continuous, x_0.type);
        EXPECT_EQ(constant::INT_HALF_MIN, x_0.integer_lower_bound);
        EXPECT_EQ(constant::INT_HALF_MAX, x_0.integer_upper_bound);
        EXPECT_DOUBLE_EQ(-HUGE_VAL, x_0.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(HUGE_VAL, x_0.continuous_upper_bound);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"BV", "bnd", "x"};
        reader.parse_bounds(items);
        auto x = mps.variable("x");
        EXPECT_EQ("x", x.name);
        EXPECT_TRUE(x.is_bound_defined);
        EXPECT_FALSE(x.is_fixed);
        EXPECT_EQ(mip::MIPVariableType::Integer, x.type);
        EXPECT_EQ(0, x.integer_lower_bound);
        EXPECT_EQ(1, x.integer_upper_bound);
        EXPECT_DOUBLE_EQ(0, x.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(1, x.continuous_upper_bound);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"MI", "bnd", "x"};
        reader.parse_bounds(items);
        auto x = mps.variable("x");
        EXPECT_EQ("x", x.name);
        EXPECT_TRUE(x.is_bound_defined);
        EXPECT_FALSE(x.is_fixed);
        EXPECT_EQ(mip::MIPVariableType::Continuous, x.type);
        EXPECT_EQ(constant::INT_HALF_MIN, x.integer_lower_bound);
        EXPECT_EQ(0, x.integer_upper_bound);
        EXPECT_DOUBLE_EQ(-HUGE_VAL, x.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(0, x.continuous_upper_bound);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"PL", "bnd", "x"};
        reader.parse_bounds(items);
        auto x = mps.variable("x");
        EXPECT_EQ("x", x.name);
        EXPECT_TRUE(x.is_bound_defined);
        EXPECT_FALSE(x.is_fixed);
        EXPECT_EQ(mip::MIPVariableType::Continuous, x.type);
        EXPECT_EQ(0, x.integer_lower_bound);
        EXPECT_EQ(constant::INT_HALF_MAX, x.integer_upper_bound);
        EXPECT_DOUBLE_EQ(0, x.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(HUGE_VAL, x.continuous_upper_bound);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"LO", "bnd", "x", "0"};
        reader.parse_bounds(items);
        auto x = mps.variable("x");
        EXPECT_EQ("x", x.name);
        EXPECT_TRUE(x.is_bound_defined);
        EXPECT_FALSE(x.is_fixed);
        EXPECT_EQ(mip::MIPVariableType::Continuous, x.type);
        EXPECT_EQ(0, x.integer_lower_bound);
        EXPECT_EQ(constant::INT_HALF_MAX, x.integer_upper_bound);
        EXPECT_DOUBLE_EQ(0, x.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(HUGE_VAL, x.continuous_upper_bound);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"LI", "bnd", "x", "0"};
        reader.parse_bounds(items);
        auto x = mps.variable("x");
        EXPECT_EQ("x", x.name);
        EXPECT_TRUE(x.is_bound_defined);
        EXPECT_FALSE(x.is_fixed);
        EXPECT_EQ(mip::MIPVariableType::Integer, x.type);
        EXPECT_EQ(0, x.integer_lower_bound);
        EXPECT_EQ(constant::INT_HALF_MAX, x.integer_upper_bound);
        EXPECT_DOUBLE_EQ(0, x.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(HUGE_VAL, x.continuous_upper_bound);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"UP", "bnd", "x", "100"};
        reader.parse_bounds(items);
        auto x = mps.variable("x");
        EXPECT_EQ("x", x.name);
        EXPECT_TRUE(x.is_bound_defined);
        EXPECT_FALSE(x.is_fixed);
        EXPECT_EQ(mip::MIPVariableType::Continuous, x.type);
        EXPECT_EQ(0, x.integer_lower_bound);
        EXPECT_EQ(100, x.integer_upper_bound);
        EXPECT_DOUBLE_EQ(0.0, x.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(100, x.continuous_upper_bound);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"UI", "bnd", "x", "100"};
        reader.parse_bounds(items);
        auto x = mps.variable("x");
        EXPECT_EQ("x", x.name);
        EXPECT_TRUE(x.is_bound_defined);
        EXPECT_FALSE(x.is_fixed);
        EXPECT_EQ(mip::MIPVariableType::Integer, x.type);
        EXPECT_EQ(0, x.integer_lower_bound);
        EXPECT_EQ(100, x.integer_upper_bound);
        EXPECT_DOUBLE_EQ(0.0, x.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(100, x.continuous_upper_bound);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"FX", "bnd", "x", "10"};
        reader.parse_bounds(items);
        auto x = mps.variable("x");
        EXPECT_EQ("x", x.name);
        EXPECT_TRUE(x.is_bound_defined);
        EXPECT_TRUE(x.is_fixed);
        EXPECT_EQ(mip::MIPVariableType::Continuous, x.type);
        EXPECT_EQ(10, x.integer_lower_bound);
        EXPECT_EQ(10, x.integer_upper_bound);
        EXPECT_DOUBLE_EQ(10, x.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(10, x.continuous_upper_bound);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"XX", "bnd", "x", "10"};
        ASSERT_THROW(reader.parse_bounds(items), std::runtime_error);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"LO", "bnd", "x"};
        ASSERT_THROW(reader.parse_bounds(items), std::runtime_error);
    }

    {
        mip::MIP                      mps;
        mip::mps::MPSReader           reader(&mps);
        std::vector<std::string_view> items = {"LO", "bnd", "x", "zero"};
        ASSERT_THROW(reader.parse_bounds(items), std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, read_mps_00) {
    // Default case
    mip::MIP            mps;
    mip::mps::MPSReader reader(&mps);
    mps.read_mps("./dat/mps/test_00.mps");
    EXPECT_EQ("problem", mps.name);

    auto get_sensitivity =
        [&](const std::vector<std::pair<int, double>> &a_sensitivities,
            const std::string                         &a_variable_name) {
            const int TARGET_VARIABLE_INDEX =
                mps.variable_name_to_index_map.at(a_variable_name);
            for (const auto &[variable_index, sensitivity] : a_sensitivities) {
                if (variable_index == TARGET_VARIABLE_INDEX) {
                    return sensitivity;
                }
            }
            return 0.0;
        };

    {
        auto x_0 = mps.variable("x_0");
        EXPECT_EQ("x_0", x_0.name);
        EXPECT_EQ(mip::MIPVariableType::Integer, x_0.type);
        EXPECT_EQ(0, x_0.integer_lower_bound);
        EXPECT_EQ(1, x_0.integer_upper_bound);
        EXPECT_TRUE(x_0.is_bound_defined);
        EXPECT_FALSE(x_0.is_fixed);
    }

    {
        auto y_0 = mps.variable("y_0");
        EXPECT_EQ("y_0", y_0.name);
        EXPECT_EQ(mip::MIPVariableType::Continuous, y_0.type);
        EXPECT_EQ(constant::INT_HALF_MIN, y_0.integer_lower_bound);
        EXPECT_EQ(constant::INT_HALF_MAX, y_0.integer_upper_bound);
        EXPECT_DOUBLE_EQ(-HUGE_VAL, y_0.continuous_lower_bound);
        EXPECT_DOUBLE_EQ(HUGE_VAL, y_0.continuous_upper_bound);
        EXPECT_TRUE(y_0.is_bound_defined);
        EXPECT_FALSE(y_0.is_fixed);
    }

    {
        auto z_0 = mps.variable("z_0");
        EXPECT_EQ("z_0", z_0.name);
        EXPECT_EQ(mip::MIPVariableType::Integer, z_0.type);
        EXPECT_EQ(-100, z_0.integer_lower_bound);
        EXPECT_EQ(100, z_0.integer_upper_bound);
        EXPECT_TRUE(z_0.is_bound_defined);
        EXPECT_FALSE(z_0.is_fixed);
    }

    {
        auto c_1 = mps.constraint("_C1");
        EXPECT_EQ("_C1", c_1.name);
        EXPECT_EQ(mip::MIPConstraintSense::Equal, c_1.sense);
        EXPECT_EQ(1, get_sensitivity(c_1.sensitivities, "x_0"));
        EXPECT_EQ(1, get_sensitivity(c_1.sensitivities, "x_9"));
        EXPECT_EQ(1, c_1.rhs);
    }

    {
        auto c_2 = mps.constraint("_C2");
        EXPECT_EQ("_C2", c_2.name);
        EXPECT_EQ(mip::MIPConstraintSense::Less, c_2.sense);
        EXPECT_EQ(1, get_sensitivity(c_2.sensitivities, "y_0"));
        EXPECT_EQ(20, get_sensitivity(c_2.sensitivities, "y_19"));
        EXPECT_DOUBLE_EQ(2E7, c_2.rhs);
    }

    {
        auto c_3 = mps.constraint("_C3");
        EXPECT_EQ("_C3", c_3.name);
        EXPECT_EQ(mip::MIPConstraintSense::Greater, c_3.sense);
        EXPECT_EQ(1, get_sensitivity(c_3.sensitivities, "z_0"));
        EXPECT_EQ(30, get_sensitivity(c_3.sensitivities, "z_29"));
        EXPECT_DOUBLE_EQ(300, c_3.rhs);
    }

    {
        EXPECT_EQ(1, get_sensitivity(mps.objective.sensitivities, "x_0"));
        EXPECT_EQ(10, get_sensitivity(mps.objective.sensitivities, "x_9"));
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, read_mps_01) {
    // Parse a MPS file including the RANGE section with positive range
    // values.
    mip::MIP mps("./dat/mps/test_01.mps");

    auto c_1 = mps.constraint("_C1");
    EXPECT_EQ(mip::MIPConstraintSense::Greater, c_1.sense);
    EXPECT_EQ(1, c_1.rhs);

    auto c_1_range = mps.constraint("_C1_range");
    EXPECT_EQ(mip::MIPConstraintSense::Less, c_1_range.sense);
    EXPECT_EQ(1 + 10, c_1_range.rhs);

    auto c_2 = mps.constraint("_C2");
    EXPECT_EQ(mip::MIPConstraintSense::Less, c_2.sense);
    EXPECT_EQ(2, c_2.rhs);

    auto c_2_range = mps.constraint("_C2_range");
    EXPECT_EQ(mip::MIPConstraintSense::Greater, c_2_range.sense);
    EXPECT_EQ(2 - 10, c_2_range.rhs);

    auto c_3 = mps.constraint("_C3");
    EXPECT_EQ(mip::MIPConstraintSense::Greater, c_3.sense);
    EXPECT_EQ(3, c_3.rhs);

    auto c_3_range = mps.constraint("_C3_range");
    EXPECT_EQ(mip::MIPConstraintSense::Less, c_3_range.sense);
    EXPECT_EQ(3 + 10, c_3_range.rhs);
}

/*****************************************************************************/
TEST_F(TestMPSReader, read_mps_02) {
    // Parse a MPS file including the RANGE section with negative range
    // values.
    mip::MIP mps("./dat/mps/test_02.mps");

    auto c_1 = mps.constraint("_C1");
    EXPECT_EQ(mip::MIPConstraintSense::Less, c_1.sense);
    EXPECT_EQ(1, c_1.rhs);

    auto c_1_range = mps.constraint("_C1_range");
    EXPECT_EQ(mip::MIPConstraintSense::Greater, c_1_range.sense);
    EXPECT_EQ(1 + (-10), c_1_range.rhs);

    auto c_2 = mps.constraint("_C2");
    EXPECT_EQ(mip::MIPConstraintSense::Less, c_2.sense);
    EXPECT_EQ(2, c_2.rhs);

    auto c_2_range = mps.constraint("_C2_range");
    EXPECT_EQ(mip::MIPConstraintSense::Greater, c_2_range.sense);
    EXPECT_EQ(2 - 10, c_2_range.rhs);

    auto c_3 = mps.constraint("_C3");
    EXPECT_EQ(mip::MIPConstraintSense::Greater, c_3.sense);
    EXPECT_EQ(3, c_3.rhs);

    auto c_3_range = mps.constraint("_C3_range");
    EXPECT_EQ(mip::MIPConstraintSense::Less, c_3_range.sense);
    EXPECT_EQ(3 + 10, c_3_range.rhs);
}

/*****************************************************************************/
TEST_F(TestMPSReader, read_mps_03) {
    // Parse a MPS file including variables not appear in COLUMNS section
    // but in the BOUNDS section.
    mip::MIP mps("./dat/mps/test_03.mps");
    EXPECT_EQ("problem", mps.name);

    auto x = mps.variable("x");
    EXPECT_EQ("x", x.name);
    EXPECT_EQ(mip::MIPVariableType::Continuous, x.type);
}

/*****************************************************************************/
TEST_F(TestMPSReader, read_mps_04) {
    // Parse a MPS file without problem name.
    {
        mip::MIP mps("./dat/mps/test_04a.mps");
        EXPECT_EQ("", mps.name);
    }

    {
        // Parse a MPS file with problem name in another line.
        mip::MIP mps("./dat/mps/test_04b.mps");
        EXPECT_EQ("problem", mps.name);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, read_mps_05) {
    // Parse a MPS file including the OBJNAME section.
    {
        mip::MIP mps("./dat/mps/test_05a.mps");
        EXPECT_EQ("foo", mps.objective.name);
    }

    // NG case
    {
        mip::MIP            mps;
        mip::mps::MPSReader reader(&mps);
        ASSERT_THROW(mps.read_mps("./dat/mps/test_05b.mps"),
                     std::runtime_error);
    }

    // Parse a MPS file including the OBJNAME section in one-line format.
    {
        mip::MIP mps("./dat/mps/test_05c.mps");
        EXPECT_EQ("foo", mps.objective.name);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, read_mps_06a) {
    // Parse a MPS file including the OBJSENSE section for minimization.
    {
        mip::MIP mps("./dat/mps/test_06a.mps");
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_06b.mps");
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_06c.mps");
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_06d.mps");
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_06e.mps");
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_06f.mps");
        EXPECT_TRUE(mps.objective.is_minimization);
    }

    // Parse a MPS file including the OBJSENSE section in one-line format.
    {
        mip::MIP mps("./dat/mps/test_06g.mps");
        EXPECT_TRUE(mps.objective.is_minimization);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, read_mps_07a) {
    // Parse a MPS file including the OBJSENSE section for maximization.
    {
        mip::MIP mps("./dat/mps/test_07a.mps");
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_07b.mps");
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_07c.mps");
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_07d.mps");
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_07e.mps");
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    {
        mip::MIP mps("./dat/mps/test_07f.mps");
        EXPECT_FALSE(mps.objective.is_minimization);
    }

    // Parse a MPS file including the OBJSENSE section in one-line format.
    {
        mip::MIP mps("./dat/mps/test_07g.mps");
        EXPECT_FALSE(mps.objective.is_minimization);
    }
}

/*****************************************************************************/
TEST_F(TestMPSReader, setup) {
    mip::MIP            mip_data;
    mip::mps::MPSReader reader;
    reader.initialize();
    reader.setup(&mip_data);
    reader.read("./dat/mps/test_03.mps");
    EXPECT_EQ(1u, mip_data.variables.size());
}

/*****************************************************************************/
TEST_F(TestMPSReader, read_string) {
    const std::string CONTENT =
        mip::read_file_to_string("./dat/mps/test_03.mps", "MPS");
    mip::MIP mip_data;
    mip::mps::MPSReader::read_string(CONTENT, &mip_data);
    EXPECT_EQ(1u, mip_data.variables.size());
}

/*****************************************************************************/
TEST_F(TestMPSReader, read) {
    /// This test is covered by setup() and read_mps_00() through
    /// read_mps_07a().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/