/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
// Modified by Antigravity (2026)
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;

/*****************************************************************************/
TEST(TestModelWCNFHandler, import) {
    wcnf::WCNF wcnf;
    wcnf.read_wcnf("./dat/wcnf/test_00a.wcnf");

    model::Model<int, double> model;
    model.wcnf_handler().import(wcnf);
    model.builder().update_derived_components(true, false, 1);

    EXPECT_EQ(10, model.reference()
                      .number_of_variables());  // 7 variables + 3 soft slacks
    EXPECT_EQ(4,
              model.reference()
                  .number_of_constraints());  // 1 hard clause + 3 soft clauses
    EXPECT_TRUE(model.is_minimization());

    auto& variable_name_map   = model.reference().variable_name_map;
    auto& constraint_name_map = model.reference().constraint_name_map;

    auto* x1_ptr = variable_name_map.at("x_1");
    auto* x2_ptr = variable_name_map.at("x_2");
    auto* x7_ptr = variable_name_map.at("x_7");
    auto* s1_ptr = variable_name_map.at("s_1");
    auto* s2_ptr = variable_name_map.at("s_2");
    auto* s3_ptr = variable_name_map.at("s_3");

    EXPECT_EQ(0, x1_ptr->lower_bound());
    EXPECT_EQ(1, x1_ptr->upper_bound());
    EXPECT_EQ(0, s1_ptr->lower_bound());
    EXPECT_EQ(1, s1_ptr->upper_bound());

    // Soft clause weights appear as objective sensitivities on slack variables
    const auto& OBJ_SENSITIVITIES =
        model.objective().expression().sensitivities();
    EXPECT_DOUBLE_EQ(1.0, OBJ_SENSITIVITIES.at(s1_ptr));
    EXPECT_DOUBLE_EQ(6.0, OBJ_SENSITIVITIES.at(s2_ptr));
    EXPECT_DOUBLE_EQ(4.0, OBJ_SENSITIVITIES.at(s3_ptr));

    // Hard clause: x1 + x2 + x3 + x4 >= 1
    auto* hard_clause_ptr = constraint_name_map.at("hard_clause_0");
    EXPECT_EQ(model_component::ConstraintSense::Greater,
              hard_clause_ptr->sense());
    EXPECT_DOUBLE_EQ(1.0,
                     hard_clause_ptr->expression().sensitivities().at(x1_ptr));
    EXPECT_DOUBLE_EQ(1.0,
                     hard_clause_ptr->expression().sensitivities().at(x2_ptr));
    EXPECT_DOUBLE_EQ(-1.0, hard_clause_ptr->expression().constant_value());

    // Soft clause 2: (1 - x1) + (1 - x2) + s2 >= 1 => -x1 - x2 + s2 + 1 >= 0
    auto* soft_clause_2_ptr = constraint_name_map.at("soft_clause_2");
    EXPECT_EQ(model_component::ConstraintSense::Greater,
              soft_clause_2_ptr->sense());
    EXPECT_DOUBLE_EQ(
        -1.0, soft_clause_2_ptr->expression().sensitivities().at(x1_ptr));
    EXPECT_DOUBLE_EQ(
        -1.0, soft_clause_2_ptr->expression().sensitivities().at(x2_ptr));
    EXPECT_DOUBLE_EQ(
        1.0, soft_clause_2_ptr->expression().sensitivities().at(s2_ptr));
    EXPECT_DOUBLE_EQ(1.0, soft_clause_2_ptr->expression().constant_value());

    EXPECT_NO_THROW(constraint_name_map.at("soft_clause_1"));
    EXPECT_NO_THROW(constraint_name_map.at("soft_clause_3"));
    (void)x7_ptr;
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
