/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::cdcl::core;

/*****************************************************************************/
TEST(TestCDCLCoreSolutionExtractor, extract_current_solution) {
    // Case 1: Uninitialized model (static_model() == nullptr)
    {
        CDCLModel  empty_model;
        const auto SOLUTION =
            CDCLCoreSolutionExtractor::extract_current_solution(empty_model);
        EXPECT_TRUE(SOLUTION.empty());
    }

    // Case 2: Selection repair (count == 1, count > 1, count == 0)
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c", x.selection());
        model.minimize(x(0) + 2 * x(1) + 3 * x(2));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.neighborhood.selection_mode    = option::selection_mode::Defined;
        model.builder().build(option, false);
        model.updater().update();

        auto instance =
            model.matrix_model_handler().export_matrix_model(false, false);
        const auto STATIC_MODEL = CDCLStaticModelBuilder::build(&instance);

        // Subcase 2a: count == 1 (no repair needed)
        {
            CDCLModel cdcl_model(&STATIC_MODEL);
            cdcl_model.assign(
                0, 1, 1,
                CDCLConstraintReference{CDCLConstraintType::NONE,
                                        CDCLCoreConstant::NO_CONSTRAINT});
            cdcl_model.mutable_variable(1).phase = 0;
            cdcl_model.mutable_variable(2).phase = 0;

            const auto SOLUTION =
                CDCLCoreSolutionExtractor::extract_current_solution(cdcl_model);
            ASSERT_EQ(3U, SOLUTION.size());
            EXPECT_EQ(1, SOLUTION[0]);
            EXPECT_EQ(0, SOLUTION[1]);
            EXPECT_EQ(0, SOLUTION[2]);
        }

        // Subcase 2b: count > 1 (assigned level-0 wins over level-1 &
        // unassigned)
        {
            CDCLModel cdcl_model(&STATIC_MODEL);
            cdcl_model.assign(
                0, 1, 1,
                CDCLConstraintReference{CDCLConstraintType::NONE,
                                        CDCLCoreConstant::NO_CONSTRAINT});
            cdcl_model.assign(
                1, 1, 0,
                CDCLConstraintReference{CDCLConstraintType::NONE,
                                        CDCLCoreConstant::NO_CONSTRAINT});
            cdcl_model.mutable_variable(2).phase = 1;

            const auto SOLUTION =
                CDCLCoreSolutionExtractor::extract_current_solution(cdcl_model);
            ASSERT_EQ(3U, SOLUTION.size());
            EXPECT_EQ(0, SOLUTION[0]);
            EXPECT_EQ(1, SOLUTION[1]);
            EXPECT_EQ(0, SOLUTION[2]);
        }

        // Subcase 2c: count == 0 (all phases 0 -> repairs to exactly one 1)
        {
            CDCLModel cdcl_model(&STATIC_MODEL);
            cdcl_model.mutable_variable(0).phase = 0;
            cdcl_model.mutable_variable(1).phase = 0;
            cdcl_model.mutable_variable(2).phase = 0;

            const auto SOLUTION =
                CDCLCoreSolutionExtractor::extract_current_solution(cdcl_model);
            ASSERT_EQ(3U, SOLUTION.size());
            EXPECT_EQ(1, SOLUTION[0] + SOLUTION[1] + SOLUTION[2]);
        }
    }
}

/*****************************************************************************/
TEST(TestCDCLCoreSolutionExtractor, compute_total_violation) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c_ge", x(0) + x(1) + x(2) >= 2);
    model.create_constraint("c_le", x(0) + x(1) <= 1);
    model.create_constraint("c_eq", x(2) == 1);
    model.minimize(x(0) + x(1) + x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);
    const auto STATIC_MODEL = CDCLStaticModelBuilder::build(&instance);

    EXPECT_DOUBLE_EQ(0.0, CDCLCoreSolutionExtractor::compute_total_violation(
                              nullptr, {0, 0, 0}));
    // Feasible: x=(1, 0, 1) -> ge: 2>=2 (0), le: 1<=1 (0), eq: 1==1 (0)
    EXPECT_DOUBLE_EQ(0.0, CDCLCoreSolutionExtractor::compute_total_violation(
                              &STATIC_MODEL, {1, 0, 1}));
    // Lower + equality violation: x=(0, 0, 0) -> ge: 2, le: 0, eq: 1 -> 3.0
    EXPECT_DOUBLE_EQ(3.0, CDCLCoreSolutionExtractor::compute_total_violation(
                              &STATIC_MODEL, {0, 0, 0}));
    // Upper violation: x=(1, 1, 1) -> ge: 0, le: 1, eq: 0 -> 1.0
    EXPECT_DOUBLE_EQ(1.0, CDCLCoreSolutionExtractor::compute_total_violation(
                              &STATIC_MODEL, {1, 1, 1}));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
