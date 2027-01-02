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
class TestSelectionExtractor : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract_by_defined_order) {
    model::Model<int, double> model;

    auto& x_0 = model.create_variables("x_0", {10, 10}, 0, 1);
    auto& x_1 = model.create_variables("x_1", {20, 20}, 0, 1);
    auto& x_2 = model.create_variables("x_2", 2, 0, 1);

    /**
     * Selection constraint with 10 decision variables. The priority of this
     * constraint is the first.
     */
    model.create_constraint("c_0",
                            x_0.selection({0, model_component::Range::All}));

    /**
     * Selection constraint with 31 decision variables. The priority of this
     * constraint is the second.
     */
    model.create_constraint(
        "c_1", (x_0.sum({0, model_component::Range::All}) +
                x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

    /**
     * Selection constraint with 400 decision variables. The priority of this
     * constraint is the 4th.
     */
    model.create_constraint("c_2", x_1.selection());

    /**
     * It is not selection but XOR constraint.
     */
    model.create_constraint("c_3", x_2.selection());

    model.builder().update_derived_components();
    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.extract_by_defined_order(false);
    model.builder().update_derived_components();

    EXPECT_EQ(2, static_cast<int>(model.selections().size()));

    /**
     * Check the numbers of covered variables and variable pointers.
     */
    {
        /// Constraint c_0
        auto variable_ptrs = model.selections()[0].variable_ptrs;
        EXPECT_EQ(10, static_cast<int>(variable_ptrs.size()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(0, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(0, 9)) != variable_ptrs.end()));
    }

    {
        /// Constraint c_2
        auto variable_ptrs = model.selections()[1].variable_ptrs;
        EXPECT_EQ(400, static_cast<int>(variable_ptrs.size()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_1(0, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_1(19, 19)) != variable_ptrs.end()));
    }

    /**
     * Check whether the corresponding constraint is enabled or not.
     */

    /// Constraint c_0
    EXPECT_FALSE(model.selections()[0].constraint_ptr->is_enabled());

    /// Constraint c_2
    EXPECT_FALSE(model.selections()[1].constraint_ptr->is_enabled());

    /**
     * Check the number of covered variables and variable pointers for each
     * category.
     */

    /// Selection
    {
        auto variable_ptrs =
            model.reference().variable_type.selection_variable_ptrs;
        EXPECT_EQ(10 + 20 * 20,
                  model.reference().number_of_selection_variables());
    }

    /// Binary
    {
        auto variable_ptrs =
            model.reference().variable_type.binary_variable_ptrs;
        EXPECT_EQ(10 * 10 + 20 * 20 + 2 - (10 + 20 * 20),
                  model.reference().number_of_binary_variables());
    }
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract_by_number_of_variables_smaller_order) {
    model::Model<int, double> model;

    auto& x_0 = model.create_variables("x_0", {10, 10}, 0, 1);
    auto& x_1 = model.create_variables("x_1", {20, 20}, 0, 1);
    auto& x_2 = model.create_variables("x_2", 2, 0, 1);

    /**
     * Selection constraint with 10 decision variables. The priority of this
     * constraint is the first.
     */
    model.create_constraint("c_0",
                            x_0.selection({0, model_component::Range::All}));

    /**
     * Selection constraint with 31 decision variables. The priority of this
     * constraint is the second.
     */
    model.create_constraint(
        "c_1", (x_0.sum({1, model_component::Range::All}) +
                x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

    /**
     * Selection constraint with 400 decision variables. The priority of this
     * constraint is the third.
     */
    model.create_constraint("c_2", x_1.selection());

    /**
     * It is not selection but XOR constraint.
     */
    model.create_constraint("c_3", x_2.selection());

    model.builder().update_derived_components();

    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.extract_by_number_of_variables_order(true, false);
    model.builder().update_derived_components();

    EXPECT_EQ(2, static_cast<int>(model.selections().size()));

    /**
     * Check the numbers of covered variables and variable pointers.
     */
    {
        /// Constraint c_0
        auto variable_ptrs = model.selections()[0].variable_ptrs;
        EXPECT_EQ(10, static_cast<int>(variable_ptrs.size()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(0, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(0, 9)) != variable_ptrs.end()));
    }

    {
        /// Constraint c_1
        auto variable_ptrs = model.selections()[1].variable_ptrs;
        EXPECT_EQ(31, static_cast<int>(variable_ptrs.size()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(1, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(1, 9)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_1(1, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_1(1, 19)) != variable_ptrs.end()));
    }

    /**
     * Check whether the corresponding constraint is enabled or not.
     */

    /// Constraint c_0
    EXPECT_FALSE(model.selections()[0].constraint_ptr->is_enabled());

    /// Constraint c_1
    EXPECT_FALSE(model.selections()[1].constraint_ptr->is_enabled());

    /**
     * Check the number of covered variables and variable pointers for each
     * category.
     */

    /// Selection
    {
        auto variable_ptrs =
            model.reference().variable_type.selection_variable_ptrs;
        EXPECT_EQ(10 + 31, model.reference().number_of_selection_variables());
    }

    /// Binary
    {
        auto variable_ptrs =
            model.reference().variable_type.binary_variable_ptrs;
        EXPECT_EQ(10 * 10 + 20 * 20 + 2 - (10 + 31),
                  model.reference().number_of_binary_variables());
    }
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract_by_number_of_variables_larger_order) {
    model::Model<int, double> model;

    auto& x_0 = model.create_variables("x_0", {10, 10}, 0, 1);
    auto& x_1 = model.create_variables("x_1", {20, 20}, 0, 1);
    auto& x_2 = model.create_variables("x_2", 2, 0, 1);

    /**
     * Selection constraint with 10 decision variables. The priority of this
     * constraint is the third.
     */
    model.create_constraint("c_0",
                            x_0.selection({0, model_component::Range::All}));

    /**
     * Selection constraint with 31 decision variables. The priority of this
     * constraint is the second. It will NOT be employed as selection constraint
     * because higher-priority constraint c_1 covers x_1.
     */
    model.create_constraint(
        "c_1", (x_0.sum({1, model_component::Range::All}) +
                x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

    /**
     * Selection constraint with 400 decision variables. The priority of this
     * constraint is the first.
     */
    model.create_constraint("c_2", x_1.selection());

    /**
     * It is not selection but XOR constraint.
     */
    model.create_constraint("c_3", x_2.selection());

    model.builder().update_derived_components();
    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.extract_by_number_of_variables_order(false, false);
    model.builder().update_derived_components();

    model.builder().update_derived_components();

    EXPECT_EQ(2, static_cast<int>(model.selections().size()));

    /**
     * Check the numbers of covered variables and variable pointers.
     */
    {
        /// Constraint c_2
        auto variable_ptrs = model.selections()[0].variable_ptrs;
        EXPECT_EQ(400, static_cast<int>(variable_ptrs.size()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_1(0, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_1(19, 19)) != variable_ptrs.end()));
    }

    {
        /// Constraint c_0
        auto variable_ptrs = model.selections()[1].variable_ptrs;
        EXPECT_EQ(10, static_cast<int>(variable_ptrs.size()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(0, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(0, 9)) != variable_ptrs.end()));
    }

    /**
     * Check whether the corresponding constraint is enabled or not.
     */

    /// Constraint c_2
    EXPECT_FALSE(model.selections()[0].constraint_ptr->is_enabled());

    /// Constraint c_0
    EXPECT_FALSE(model.selections()[1].constraint_ptr->is_enabled());

    /**
     * Check the number of covered variables and variable pointers for each
     * category.
     */

    /// Selection
    {
        auto variable_ptrs =
            model.reference().variable_type.selection_variable_ptrs;
        EXPECT_EQ(20 * 20 + 1 * 10,
                  model.reference().number_of_selection_variables());
    }

    /// Binary
    {
        auto variable_ptrs =
            model.reference().variable_type.binary_variable_ptrs;
        EXPECT_EQ(10 * 10 + 20 * 20 + 2 - (20 * 20 + 1 * 10),
                  model.reference().number_of_binary_variables());
    }
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract_by_independent) {
    model::Model<int, double> model;

    auto& x_0 = model.create_variables("x_0", {10, 10}, 0, 1);
    auto& x_1 = model.create_variables("x_1", {20, 20}, 0, 1);
    auto& x_2 = model.create_variables("x_2", 2, 0, 1);

    /**
     * Selection constraint with 10 decision variables (no overlap).
     */
    model.create_constraint("c_0",
                            x_0.selection({0, model_component::Range::All}));

    /**
     * Selection constraint with 31 decision variables (overlap).
     */
    model.create_constraint(
        "c_1", (x_0.sum({1, model_component::Range::All}) +
                x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

    /**
     * Selection constraint with 400 decision variables (overlap).
     */
    model.create_constraint("c_2", x_1.selection());

    /**
     * It is not selection but XOR constraint.
     */
    model.create_constraint("c_3", x_2.selection());

    model.builder().update_derived_components();
    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.extract_by_independent(false);
    model.builder().update_derived_components();

    EXPECT_EQ(1, static_cast<int>(model.selections().size()));

    /**
     * Check the numbers of covered variables and variable pointers.
     */
    {
        /// Constraint c_0
        auto variable_ptrs = model.selections()[0].variable_ptrs;
        EXPECT_EQ(10, static_cast<int>(variable_ptrs.size()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(0, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(0, 9)) != variable_ptrs.end()));
    }

    /**
     * Check whether the corresponding constraint is enabled or not.
     */

    /// Constraint c_0
    EXPECT_FALSE(model.selections()[0].constraint_ptr->is_enabled());

    /**
     * Check the number of covered variables and variable pointers for each
     * category.
     */

    /// Selection
    {
        auto variable_ptrs =
            model.reference().variable_type.selection_variable_ptrs;
        EXPECT_EQ(10, model.reference().number_of_selection_variables());
    }

    /// Binary
    {
        auto variable_ptrs =
            model.reference().variable_type.binary_variable_ptrs;
        EXPECT_EQ(10 * 10 + 20 * 20 + 2 - 10,
                  model.reference().number_of_binary_variables());
    }
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, exclude_constraints_not_of_selection_form) {
    for (const auto MODE : {option::selection_mode::Defined,  //
                            option::selection_mode::Smaller,  //
                            option::selection_mode::Larger,   //
                            option::selection_mode::Independent}) {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 10, 0, 1);
        auto& y = model.create_variable("y", 0, 1);
        auto& z = model.create_variable("z", -1, -1);

        /**
         * With y fixed at 1 this is a set partitioning constraint, and its
         * constant is -1. It is not of the form Σ x_i = 1 nevertheless: y would
         * pass for its selected variable. Eliminating dependent variables can
         * produce such a constraint.
         */
        y.fix_by(1);
        model.create_constraint("c_0", -x(0) - x(1) - x(2) + 2 * y == 1);

        /**
         * A variable fixed at 0 does not get in the way, whatever its
         * coefficient.
         */
        x(6).fix_by(0);
        auto& c_1 = model.create_constraint(  //
            "c_1", x(3) + x(4) + x(5) + 3 * x(6) == 1);

        /**
         * All the coefficients are 1, but z is not a binary variable.
         */
        z.fix_by(-1);
        model.create_constraint("c_2", x(7) + x(8) + x(9) + y + z == 1);

        model.builder().update_derived_components();
        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(MODE, false);

        EXPECT_EQ(3, static_cast<int>(
                         model.reference()
                             .constraint_type.set_partitioning_ptrs.size()));
        ASSERT_EQ(1, static_cast<int>(model.selections().size()));
        EXPECT_EQ(&c_1[0], model.selections()[0].constraint_ptr);
    }
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract_by_user_defined) {
    model::Model<int, double> model;

    auto& x_0 = model.create_variables("x_0", {10, 10}, 0, 1);
    auto& x_1 = model.create_variables("x_1", {20, 20}, 0, 1);
    auto& x_2 = model.create_variables("x_2", 2, 0, 1);

    /**
     * Selection constraint with 10 decision variables.
     */
    model.create_constraint("c_0",
                            x_0.selection({0, model_component::Range::All}));

    /**
     * Selection constraint with 31 decision variables.
     */
    auto& c_1 = model.create_constraint(
        "c_1", (x_0.sum({1, model_component::Range::All}) +
                x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

    /**
     * Selection constraint with 400 decision variables.
     */
    model.create_constraint("c_2", x_1.selection());

    /**
     * It is not selection but XOR constraint.
     */
    model.create_constraint("c_3", x_2.selection());

    c_1[0].set_is_user_defined_selection(true);

    model.builder().update_derived_components();
    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.extract_by_user_defined(false);
    model.builder().update_derived_components();

    EXPECT_EQ(1, static_cast<int>(model.selections().size()));

    /**
     * Check the numbers of covered variables and variable pointers.
     */
    {
        /// Constraint c_1
        auto variable_ptrs = model.selections()[0].variable_ptrs;
        EXPECT_EQ(31, static_cast<int>(variable_ptrs.size()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(1, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_0(1, 9)) != variable_ptrs.end()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_1(1, 0)) != variable_ptrs.end()));
        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_1(1, 19)) != variable_ptrs.end()));

        EXPECT_TRUE((std::find(variable_ptrs.begin(), variable_ptrs.end(),
                               &x_2(0)) != variable_ptrs.end()));
    }

    /**
     * Check whether the corresponding constraint is enabled or not.
     */

    /// Constraint c_1
    EXPECT_FALSE(model.selections()[0].constraint_ptr->is_enabled());

    /**
     * Check the number of covered variables and variable pointers for each
     * category.
     */

    /// Selection
    {
        auto variable_ptrs =
            model.reference().variable_type.selection_variable_ptrs;
        EXPECT_EQ(31, model.reference().number_of_selection_variables());
    }

    /// Binary
    {
        auto variable_ptrs =
            model.reference().variable_type.binary_variable_ptrs;
        EXPECT_EQ(10 * 10 + 20 * 20 + 2 - 31,
                  model.reference().number_of_binary_variables());
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/