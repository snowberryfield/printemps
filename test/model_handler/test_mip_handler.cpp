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
class TestMIPHandler : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestMIPHandler, initialize) {
    model_handler::MIPHandler<int, double> handler;
    handler.initialize();
    model::Model<int, double> model;
    handler.setup(&model);
    mip::MIP mip_data;
    mip::lp::LPReader::read_string("Minimize\n x1\nBinaries\n x1\nEnd\n",
                                   &mip_data);
    handler.import(mip_data, false);
    model.builder().update_derived_components(true, false, 1);
    EXPECT_EQ(1, model.reference().number_of_variables());
}

/*****************************************************************************/
TEST_F(TestMIPHandler, setup) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestMIPHandler, import) {
    /**
     * Import from MPS file.
     */
    {
        mip::MIP mip_data;
        mip_data.read_mps("./dat/mps/test_00.mps");

        model::Model<int, double> model;
        model.mip_handler().import(mip_data, true);
        model.builder().update_derived_components(true, false, 1);

        EXPECT_EQ(60, model.reference().number_of_variables());
        EXPECT_EQ(3, model.reference().number_of_constraints());
        EXPECT_TRUE(model.is_minimization());

        auto &variable_name_map   = model.reference().variable_name_map;
        auto &constraint_name_map = model.reference().constraint_name_map;

        {
            auto &c_1        = constraint_name_map.at("_C1");
            auto &expression = c_1->expression();

            auto &x_0 = variable_name_map.at("x_0");
            auto &x_9 = variable_name_map.at("x_9");
            EXPECT_DOUBLE_EQ(1.0, expression.sensitivities().at(x_0));
            EXPECT_DOUBLE_EQ(1.0, expression.sensitivities().at(x_9));
            EXPECT_EQ(model_component::ConstraintSense::Equal, c_1->sense());
            EXPECT_DOUBLE_EQ(-1.0, expression.constant_value());
        }

        {
            auto &c_2        = constraint_name_map.at("_C2");
            auto &expression = c_2->expression();

            auto &y_0  = variable_name_map.at("y_0");
            auto &y_19 = variable_name_map.at("y_19");
            EXPECT_DOUBLE_EQ(1.0, expression.sensitivities().at(y_0));
            EXPECT_DOUBLE_EQ(20.0, expression.sensitivities().at(y_19));
            EXPECT_EQ(model_component::ConstraintSense::Less, c_2->sense());
            EXPECT_DOUBLE_EQ(-2.0e7, expression.constant_value());
        }

        {
            auto &c_3        = constraint_name_map.at("_C3");
            auto &expression = c_3->expression();

            auto &z_0  = variable_name_map.at("z_0");
            auto &z_29 = variable_name_map.at("z_29");
            EXPECT_DOUBLE_EQ(1.0, expression.sensitivities().at(z_0));
            EXPECT_DOUBLE_EQ(30.0, expression.sensitivities().at(z_29));
            EXPECT_EQ(model_component::ConstraintSense::Greater, c_3->sense());
            EXPECT_DOUBLE_EQ(-300.0, expression.constant_value());
        }

        EXPECT_DOUBLE_EQ(1.0,
                         variable_name_map.at("x_0")->objective_sensitivity());
        EXPECT_DOUBLE_EQ(10.0,
                         variable_name_map.at("x_9")->objective_sensitivity());

        EXPECT_DOUBLE_EQ(0.0, variable_name_map.at("x_0")->lower_bound());
        EXPECT_DOUBLE_EQ(1.0, variable_name_map.at("x_0")->upper_bound());

        EXPECT_DOUBLE_EQ(constant::INT_HALF_MIN,
                         variable_name_map.at("y_0")->lower_bound());
        EXPECT_DOUBLE_EQ(constant::INT_HALF_MAX,
                         variable_name_map.at("y_0")->upper_bound());

        EXPECT_DOUBLE_EQ(-100.0, variable_name_map.at("z_0")->lower_bound());
        EXPECT_DOUBLE_EQ(100.0, variable_name_map.at("z_0")->upper_bound());
    }

    /**
     * Import from LP content (maximization with objective constant and fixed
     * variable).
     */
    {
        const std::string LP_CONTENT = R"(
Maximize
 obj: 3 x1 + 5 x2 + 12
Subject To
 c1: 2 x1 + x2 <= 10
 c2: x1 + x2 >= 2
Bounds
 0 <= x1 <= 4
 x2 = 3
Generals
 x1 x2
End
)";

        mip::MIP mip_data;
        mip::lp::LPReader::read_string(LP_CONTENT, &mip_data);

        model::Model<int, double> model;
        model.mip_handler().import(mip_data, false);
        model.builder().update_derived_components(true, false, 1);

        EXPECT_FALSE(model.is_minimization());
        EXPECT_DOUBLE_EQ(12.0, model.objective().expression().constant_value());
        EXPECT_EQ(2, model.reference().number_of_variables());
        EXPECT_EQ(2, model.reference().number_of_constraints());

        auto &variable_name_map = model.reference().variable_name_map;
        EXPECT_EQ(0, variable_name_map.at("x1")->lower_bound());
        EXPECT_EQ(4, variable_name_map.at("x1")->upper_bound());
        EXPECT_FALSE(variable_name_map.at("x1")->is_fixed());

        EXPECT_TRUE(variable_name_map.at("x2")->is_fixed());
        EXPECT_EQ(3, variable_name_map.at("x2")->value());
    }
}

/*****************************************************************************/
TEST_F(TestMIPHandler, export_mip) {
    model::Model<int, double> model("export_test");
    auto                     &x = model.create_variables("x", 3, 0, 1);
    auto                     &y = model.create_variable("y", -5, 10);

    model.create_constraint("selection", x(0) + x(1) + x(2) == 1);
    model.create_constraint("capacity", 2 * x(0) + 3 * x(1) + y <= 8);
    model.create_constraint("redundant", x(0) + x(1) <= 5);
    model.maximize(4 * x(0) + 2 * x(1) + x(2) + y + 10);

    /**
     * Before preprocessing: all 3 constraints are exported.
     */
    const mip::MIP PRE_MIP = model.mip_handler().export_mip();
    EXPECT_EQ("export_test", PRE_MIP.name);
    EXPECT_FALSE(PRE_MIP.objective.is_minimization);
    EXPECT_DOUBLE_EQ(10.0, PRE_MIP.objective.constant);
    EXPECT_EQ(4u, PRE_MIP.variables.size());
    EXPECT_EQ(3u, PRE_MIP.constraints.size());

    /**
     * After preprocessing: redundant constraint is disabled and excluded by
     * default, while selection constraint remains included.
     */
    option::Option option;
    option.output.verbose = option::verbose::Off;
    model.build(option, false);

    const mip::MIP POST_MIP     = model.mip_handler().export_mip(false);
    const mip::MIP POST_MIP_ALL = model.mip_handler().export_mip(true);

    EXPECT_EQ(3u, POST_MIP_ALL.constraints.size());
    EXPECT_LE(POST_MIP.constraints.size(), POST_MIP_ALL.constraints.size());

    bool has_selection = false;
    for (const auto &constraint : POST_MIP.constraints) {
        if (constraint.name == "selection") {
            has_selection = true;
            break;
        }
    }
    EXPECT_TRUE(has_selection);
}

/*****************************************************************************/
TEST_F(TestMIPHandler, create_mps_string) {
    model::Model<int, double> model("mps_string_test");
    auto                     &x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c1", x(0) + x(1) <= 1);
    model.maximize(2 * x(0) + 3 * x(1) + 5);

    const std::string MPS_STRING = model.mip_handler().create_mps_string();
    mip::MIP          parsed_mps;
    mip::mps::MPSReader::read_string(MPS_STRING, &parsed_mps);

    EXPECT_FALSE(parsed_mps.objective.is_minimization);
    EXPECT_DOUBLE_EQ(5.0, parsed_mps.objective.constant);
    EXPECT_EQ(2u, parsed_mps.variables.size());
    EXPECT_EQ(1u, parsed_mps.constraints.size());
}

/*****************************************************************************/
TEST_F(TestMIPHandler, create_lp_string) {
    model::Model<int, double> model("lp_string_test");
    auto                     &x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c1", x(0) + x(1) <= 1);
    model.maximize(2 * x(0) + 3 * x(1) + 5);

    const std::string LP_STRING = model.mip_handler().create_lp_string();
    mip::MIP          parsed_lp;
    mip::lp::LPReader::read_string(LP_STRING, &parsed_lp);

    EXPECT_FALSE(parsed_lp.objective.is_minimization);
    EXPECT_DOUBLE_EQ(5.0, parsed_lp.objective.constant);
    EXPECT_EQ(2u, parsed_lp.variables.size());
    EXPECT_EQ(1u, parsed_lp.constraints.size());
}

/*****************************************************************************/
TEST_F(TestMIPHandler, write_mps) {
    /// This test is covered by write().
}

/*****************************************************************************/
TEST_F(TestMIPHandler, write_lp) {
    /// This test is covered by write().
}

/*****************************************************************************/
TEST_F(TestMIPHandler, write) {
    model::Model<int, double> model("write_test");
    auto                     &x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c1", x(0) + x(1) <= 1);
    model.minimize(x(0) + 2 * x(1));

    test_utility::ScopedWorkingDirectory working_directory;
    const std::string                    LP_FILE =
        working_directory.path("test_mip_handler_output.lp");
    const std::string MPS_FILE =
        working_directory.path("test_mip_handler_output.mps");

    model.mip_handler().write(LP_FILE);
    model.mip_handler().write(MPS_FILE);

    mip::MIP from_lp(LP_FILE);
    EXPECT_EQ(2u, from_lp.variables.size());
    EXPECT_EQ(1u, from_lp.constraints.size());

    mip::MIP from_mps(MPS_FILE);
    EXPECT_EQ(2u, from_mps.variables.size());
    EXPECT_EQ(1u, from_mps.constraints.size());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
