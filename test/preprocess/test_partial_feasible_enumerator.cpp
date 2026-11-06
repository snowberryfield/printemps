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
class TestPartialFeasibleEnumerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestPartialFeasibleEnumerator, LABEL) {
    EXPECT_EQ("Partial Feasible Enumerator",
              (preprocess::PartialFeasibleEnumerator<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestPartialFeasibleEnumerator, initialize) {
    model::Model<int, double>                          model;
    preprocess::PartialFeasibleEnumerator<int, double> enumerator(&model);
    enumerator.initialize();
    EXPECT_EQ(0, static_cast<int>(enumerator.small_constraint_groups().size()));
}

/*****************************************************************************/
TEST_F(TestPartialFeasibleEnumerator, setup) {
    model::Model<int, double>                          model;
    preprocess::PartialFeasibleEnumerator<int, double> enumerator;
    enumerator.setup(&model);
    EXPECT_EQ(0, static_cast<int>(enumerator.small_constraint_groups().size()));
}

/*****************************************************************************/
TEST_F(TestPartialFeasibleEnumerator, small_constraint_groups) {
    model::Model<int, double>                          model;
    preprocess::PartialFeasibleEnumerator<int, double> enumerator(&model);
    EXPECT_EQ(0, static_cast<int>(enumerator.small_constraint_groups().size()));
}

/*****************************************************************************/
TEST_F(TestPartialFeasibleEnumerator, run) {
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

        EXPECT_EQ(1, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(1, static_cast<int>(SMALL_CONSTRAINT_GROUPS.size()));
        EXPECT_EQ(2, static_cast<int>(
                         SMALL_CONSTRAINT_GROUPS[0].constraint_ptrs.size()));
        EXPECT_EQ(4, static_cast<int>(
                         SMALL_CONSTRAINT_GROUPS[0].variable_ptrs.size()));
        EXPECT_EQ(
            2, static_cast<int>(SMALL_CONSTRAINT_GROUPS[0].solutions.size()));
    }

    /// case 02: too many solutions
    {
        /**
         * No small constraint groups because there are 4 feasible solutions,
         * which is more than the number of variables.
         */
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) + x(1) - x(2) - x(3) == 0;
        f(1)    = x(0) + x(1) + x(2) + x(3) == 2;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        const auto RESULT =
            model.partial_feasible_enumerator().run(false, false, 1);

        EXPECT_EQ(0, static_cast<int>(RESULT.small_constraint_groups.size()));
        EXPECT_EQ(0, static_cast<int>(model.partial_feasible_enumerator()
                                          .small_constraint_groups()
                                          .size()));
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

    /// case 05: too many variables
    {
        /**
         * No small constraint groups because the number of variables is
         * greater than upper limit (8).
         */
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 9, 0, 1);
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
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
