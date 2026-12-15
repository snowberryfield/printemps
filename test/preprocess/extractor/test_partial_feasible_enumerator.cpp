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
TEST(TestPartialFeasibleEnumerator, initialize) {
    model::Model<int, double>                          model;
    preprocess::PartialFeasibleEnumerator<int, double> enumerator(&model);
    enumerator.initialize();
    EXPECT_EQ(0, static_cast<int>(enumerator.small_constraint_groups().size()));
    EXPECT_EQ(0, static_cast<int>(
                     enumerator.neighborhood_constraint_groups().size()));
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerator, setup) {
    model::Model<int, double>                          model;
    preprocess::PartialFeasibleEnumerator<int, double> enumerator;
    enumerator.setup(&model);
    EXPECT_EQ(0, static_cast<int>(enumerator.small_constraint_groups().size()));
    EXPECT_EQ(0, static_cast<int>(
                     enumerator.neighborhood_constraint_groups().size()));
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerator, run) {
    /// case 01: basic
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) + x(1) - x(2) - x(3) == 1;
        f(1)    = x(0) + x(1) + x(2) + x(3) == 3;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        const auto& SMALL_CONSTRAINT_GROUPS =
            model.partial_feasible_enumerator().small_constraint_groups();
        const auto& NEIGHBORHOOD_GROUPS = model.partial_feasible_enumerator()
                                              .neighborhood_constraint_groups();

        EXPECT_EQ(1, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(1, static_cast<int>(SMALL_CONSTRAINT_GROUPS.size()));
        EXPECT_EQ(1, static_cast<int>(NEIGHBORHOOD_GROUPS.size()));
        EXPECT_EQ(2, static_cast<int>(
                         SMALL_CONSTRAINT_GROUPS[0].constraint_ptrs.size()));
        EXPECT_EQ(4, static_cast<int>(
                         SMALL_CONSTRAINT_GROUPS[0].variable_ptrs.size()));
        EXPECT_EQ(2, SMALL_CONSTRAINT_GROUPS[0].number_of_solutions);
        EXPECT_EQ(
            2, static_cast<int>(SMALL_CONSTRAINT_GROUPS[0].solutions.size()));
        EXPECT_EQ(2, static_cast<int>(
                         SMALL_CONSTRAINT_GROUPS[0].fixed_variables.size()));
        EXPECT_EQ(
            1, static_cast<int>(
                   SMALL_CONSTRAINT_GROUPS[0].not_equal_variable_pairs.size()));
    }

    /// case 02: many solutions (kept in small_constraint_groups for analysis,
    /// filtered out of neighborhood_constraint_groups)
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) + x(1) - x(2) - x(3) == 0;
        f(1)    = x(0) + x(1) + x(2) + x(3) == 2;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        EXPECT_EQ(1, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(4, RESULT.small_constraint_groups[0].number_of_solutions);
        EXPECT_EQ(
            0, static_cast<int>(RESULT.neighborhood_constraint_groups.size()));
        EXPECT_EQ(2, static_cast<int>(RESULT.small_constraint_groups[0]
                                          .not_equal_variable_pairs.size()));
    }

    /// case 03: integer variables
    {
        /**
         * No small constraint groups because the constraints include integer
         * variables.
         */
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 2);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) + x(1) - x(2) - x(3) == 1;
        f(1)    = x(0) + x(1) + x(2) + x(3) == 3;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        EXPECT_EQ(0, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(0, static_cast<int>(model.partial_feasible_enumerator()
                                          .small_constraint_groups()
                                          .size()));
    }

    /// case 04: too few variables
    {
        /**
         * No small constraint groups because the number of variables is less
         * than lower limit (3).
         */
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 2, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) + x(1) <= 1;
        f(1)    = x(0) + x(1) >= 1;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        EXPECT_EQ(0, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(0, static_cast<int>(model.partial_feasible_enumerator()
                                          .small_constraint_groups()
                                          .size()));
    }

    /// case 05: too many variables (> MAX_NUMBER_OF_VARIABLES = 10)
    {
        /**
         * No small constraint groups because the number of variables is
         * greater than upper limit (10).
         */
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 11, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x.sum() + 9 * (x(0) + x(1)) == 20;
        f(1)    = x.sum() >= 2;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        EXPECT_EQ(0, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(0, static_cast<int>(model.partial_feasible_enumerator()
                                          .small_constraint_groups()
                                          .size()));
    }

    /// case 06: too few constraints
    {
        /**
         * No small constraint groups because the number of constraints is less
         * than lower limit (2).
         */
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 3, 0, 1);
        auto& f = model.create_constraints("f", 1);
        f       = x(0) + 5 * (x(1) + x(2)) == 6;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        EXPECT_EQ(0, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(0, static_cast<int>(model.partial_feasible_enumerator()
                                          .small_constraint_groups()
                                          .size()));
    }

    /// case 07: selection variables excluded
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& y = model.create_variables("y", 2, 0, 1);
        auto& s = model.create_constraint("s", x(0) + y(0) + y(1) == 1);
        (void)s;
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) + x(1) - x(2) - x(3) == 1;
        f(1)    = x(0) + x(1) + x(2) + x(3) == 3;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);
        model.builder().update_derived_components(false, false, 1);
        ASSERT_EQ(model_component::VariableType::Selection, x(0).type());

        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        EXPECT_EQ(0, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(0, static_cast<int>(model.partial_feasible_enumerator()
                                          .small_constraint_groups()
                                          .size()));
    }

    /// case 08: infeasible small constraint group
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 3, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = 2 * x(0) + 2 * x(1) + 2 * x(2) == 3;
        f(1)    = x(0) + x(1) + x(2) <= 2;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);

        EXPECT_THROW(model.partial_feasible_enumerator().run(false, false, 1),
                     error_handler::InfeasibleError);
    }

    /// case 09: subset grouping (4-var parent absorbs 3-var and 2-var subsets)
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 3);
        f(0)    = x(0) + x(1) + x(2) + x(3) == 2;
        f(1)    = x(0) + x(1) + x(2) <= 1;
        f(2)    = x(0) + x(1) >= 1;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        ASSERT_EQ(1, static_cast<int>(RESULT.small_constraint_groups.size()));
        const auto& GROUP = RESULT.small_constraint_groups[0];
        EXPECT_EQ(4, static_cast<int>(GROUP.variable_ptrs.size()));
        EXPECT_EQ(3, static_cast<int>(GROUP.constraint_ptrs.size()));
        // Only feasible solutions: (1,0,0,1) and (0,1,0,1) -> x(2)=0, x(3)=1.
        EXPECT_EQ(2, GROUP.number_of_solutions);
        EXPECT_EQ(2, static_cast<int>(GROUP.fixed_variables.size()));
        EXPECT_EQ(1, static_cast<int>(GROUP.not_equal_variable_pairs.size()));
    }

    /// case 10: 10 variables supported
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 10, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x.sum() == 10;
        f(1)    = x(0) + x(1) >= 1;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        ASSERT_EQ(1, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(1, RESULT.small_constraint_groups[0].number_of_solutions);
        EXPECT_EQ(
            10, static_cast<int>(
                    RESULT.small_constraint_groups[0].fixed_variables.size()));
    }

    /// case 11: implied binary clauses extraction
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) + x(1) + x(2) - 2 * x(3) == 1;
        f(1)    = x(0) + x(1) + x(2) + x(3) >= 1;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        ASSERT_EQ(1, static_cast<int>(RESULT.small_constraint_groups.size()));
        const auto& GROUP = RESULT.small_constraint_groups[0];
        // Solutions: (1,0,0,0), (0,1,0,0), (0,0,1,0), (1,1,1,1) -> 4 solutions
        EXPECT_EQ(4, GROUP.number_of_solutions);
        // Implied binary clauses: x(3) <= x(0), x(3) <= x(1), x(3) <= x(2)
        EXPECT_EQ(3, static_cast<int>(GROUP.implied_binary_clauses.size()));
    }

    /// case 12: equal variable pair and remaining implied binary clause types
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 3);
        f(0)    = x(0) + x(1) + x(2) + x(3) <= 2;
        f(1)    = x(0) - x(1) == 0;
        f(2)    = x(2) + x(3) >= 1;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        ASSERT_EQ(1, static_cast<int>(RESULT.small_constraint_groups.size()));
        const auto& GROUP = RESULT.small_constraint_groups[0];
        // Solutions: (0,0,1,0), (0,0,0,1), (0,0,1,1) -> x(0)=0, x(1)=0 fixed;
        // (x(2), x(3)) in {(1,0), (0,1), (1,1)} => x(2) v x(3)
        EXPECT_EQ(3, GROUP.number_of_solutions);
        EXPECT_EQ(2, static_cast<int>(GROUP.fixed_variables.size()));
        ASSERT_EQ(1, static_cast<int>(GROUP.implied_binary_clauses.size()));
        EXPECT_EQ(&x(2), GROUP.implied_binary_clauses[0].first_variable_ptr);
        EXPECT_FALSE(GROUP.implied_binary_clauses[0].first_is_negated);
        EXPECT_EQ(&x(3), GROUP.implied_binary_clauses[0].second_variable_ptr);
        EXPECT_FALSE(GROUP.implied_binary_clauses[0].second_is_negated);
    }

    /// case 13: equal variable pair extraction and ~x_i v ~x_j clause
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) - x(1) + x(2) + x(3) <= 1;
        f(1)    = x(0) - x(1) == 0;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        ASSERT_EQ(1, static_cast<int>(RESULT.small_constraint_groups.size()));
        const auto& GROUP = RESULT.small_constraint_groups[0];
        // x(0) == x(1) and x(2) + x(3) <= 1 -> 6 solutions
        EXPECT_EQ(6, GROUP.number_of_solutions);
        EXPECT_EQ(
            0, static_cast<int>(RESULT.neighborhood_constraint_groups.size()));
        ASSERT_EQ(1, static_cast<int>(GROUP.equal_variable_pairs.size()));
        EXPECT_EQ(&x(0), GROUP.equal_variable_pairs[0].first);
        EXPECT_EQ(&x(1), GROUP.equal_variable_pairs[0].second);
        ASSERT_EQ(1, static_cast<int>(GROUP.implied_binary_clauses.size()));
        EXPECT_EQ(&x(2), GROUP.implied_binary_clauses[0].first_variable_ptr);
        EXPECT_TRUE(GROUP.implied_binary_clauses[0].first_is_negated);
        EXPECT_EQ(&x(3), GROUP.implied_binary_clauses[0].second_variable_ptr);
        EXPECT_TRUE(GROUP.implied_binary_clauses[0].second_is_negated);
    }
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerator, invalidate) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 4, 0, 1);
    auto& f = model.create_constraints("f", 2);
    f(0)    = x(0) + x(1) - x(2) - x(3) == 1;
    f(1)    = x(0) + x(1) + x(2) + x(3) == 3;
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    EXPECT_FALSE(model.partial_feasible_enumerator().is_up_to_date());
    model.partial_feasible_enumerator().run(false, false, 1);
    EXPECT_TRUE(model.partial_feasible_enumerator().is_up_to_date());

    model.partial_feasible_enumerator().invalidate();
    EXPECT_FALSE(model.partial_feasible_enumerator().is_up_to_date());

    model.partial_feasible_enumerator().run(false, false, 1);
    EXPECT_TRUE(model.partial_feasible_enumerator().is_up_to_date());

    model.builder().update_derived_components(false, false, 1);
    EXPECT_FALSE(model.partial_feasible_enumerator().is_up_to_date());
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerator, is_up_to_date) {
    /// This test is covered by invalidate().
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerator, LABEL) {
    EXPECT_EQ("Partial Feasible Enumerator",
              (preprocess::PartialFeasibleEnumerator<int, double>::LABEL));
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerator, small_constraint_groups) {
    model::Model<int, double>                          model;
    preprocess::PartialFeasibleEnumerator<int, double> enumerator(&model);
    EXPECT_EQ(0, static_cast<int>(enumerator.small_constraint_groups().size()));
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerator, neighborhood_constraint_groups) {
    model::Model<int, double>                          model;
    preprocess::PartialFeasibleEnumerator<int, double> enumerator(&model);
    EXPECT_EQ(0, static_cast<int>(
                     enumerator.neighborhood_constraint_groups().size()));
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerator, print) {
    /// case 01: empty result prints nothing
    {
        model::Model<int, double>                          model;
        preprocess::PartialFeasibleEnumerator<int, double> enumerator(&model);
        preprocess::PartialFeasibleEnumeratorResult<int, double> result;

        testing::internal::CaptureStdout();
        enumerator.print(result);
        const std::string OUTPUT = testing::internal::GetCapturedStdout();
        EXPECT_TRUE(OUTPUT.empty());
    }

    /// case 02: non-empty result prints an 80-column summary table
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& y = model.create_variables("y", 3, 0, 1);
        auto& f = model.create_constraints("f", 4);
        f(0)    = x(0) + x(1) - x(2) - x(3) == 1;
        f(1)    = x(0) + x(1) + x(2) + x(3) == 3;
        f(2)    = y(0) + y(1) + y(2) == 1;
        f(3)    = y(0) + y(1) <= 1;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);

        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        testing::internal::CaptureStdout();
        model.partial_feasible_enumerator().print(RESULT);
        const std::string OUTPUT = testing::internal::GetCapturedStdout();

        std::istringstream input_stream(OUTPUT);
        std::string        line;
        int                line_count = 0;
        while (std::getline(input_stream, line)) {
            EXPECT_EQ(80u, line.size()) << line;
            line_count++;
        }
        EXPECT_EQ(8, line_count);
        EXPECT_NE(std::string::npos, OUTPUT.find("Constraint Group"));
        EXPECT_NE(std::string::npos, OUTPUT.find("Extracted Relations"));
        EXPECT_NE(std::string::npos,
                  OUTPUT.find("  No. |    Vars | Constrs |    Sols |   Fixed "
                              "|   Equal | Not Eq. | Bin.Clauses "));
        EXPECT_EQ(std::string::npos, OUTPUT.find("Total "));
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
