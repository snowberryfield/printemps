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
    model::Model<int, double> m_model;

    preprocess::SelectionExtractor<int, double> prepare_extractor(
        const bool a_UPDATE_DERIVED = true) {
        if (a_UPDATE_DERIVED) {
            m_model.builder().update_derived_components(true, false, 1);
        }
        return preprocess::SelectionExtractor<int, double>(&m_model);
    }
};

/*****************************************************************************/
TEST_F(TestSelectionExtractor, apply) {
    auto& x = m_model.create_variables("x", 4, 0, 1);
    auto& c = m_model.create_constraint("c0", x.selection());
    c(0).set_name("c0");
    auto       selection_extractor = prepare_extractor();
    const auto SELECTIONS =
        selection_extractor.extract(option::selection_mode::Defined);
    selection_extractor.apply(SELECTIONS, false, 1);

    EXPECT_EQ(1, static_cast<int>(m_model.selections().size()));
    EXPECT_FALSE(m_model.selections()[0].constraint_ptr->is_enabled());
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, format_message) {
    auto& x = m_model.create_variables("x", 4, 0, 1);
    auto& c = m_model.create_constraint("c0", x.selection());
    c(0).set_name("c0");
    model_component::Selection<int, double> selection(&c(0));

    preprocess::SelectionExtractor<int, double> selection_extractor(&m_model);
    EXPECT_EQ("Detect selection: c0",
              selection_extractor.format_message(selection));
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, run) {
    auto& x = m_model.create_variables("x", 4, 0, 1);
    auto& c = m_model.create_constraint("c0", x.selection());
    c(0).set_name("c0");
    auto       selection_extractor = prepare_extractor();
    const auto RESULT = selection_extractor.run(option::selection_mode::Defined,
                                                false, false, 1);

    EXPECT_EQ(1, static_cast<int>(RESULT.selections.size()));
    EXPECT_EQ(1, static_cast<int>(m_model.selections().size()));
    EXPECT_FALSE(m_model.selections()[0].constraint_ptr->is_enabled());
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, LABEL) {
    EXPECT_EQ("Selection Extractor",
              (preprocess::SelectionExtractor<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract_by_defined_order) {
    auto& x_0 = m_model.create_variables("x_0", {10, 10}, 0, 1);
    auto& x_1 = m_model.create_variables("x_1", {20, 20}, 0, 1);
    auto& x_2 = m_model.create_variables("x_2", 2, 0, 1);

    /**
     * Selection constraint with 10 decision variables. The priority of this
     * constraint is the first.
     */
    m_model.create_constraint("c_0",
                              x_0.selection({0, model_component::Range::All}));

    /**
     * Selection constraint with 31 decision variables. The priority of this
     * constraint is the second.
     */
    m_model.create_constraint(
        "c_1", (x_0.sum({0, model_component::Range::All}) +
                x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

    /**
     * Selection constraint with 400 decision variables. The priority of this
     * constraint is the 4th.
     */
    m_model.create_constraint("c_2", x_1.selection());

    /**
     * It is not selection but XOR constraint.
     */
    m_model.create_constraint("c_3", x_2.selection());

    auto       selection_extractor = prepare_extractor();
    const auto RESULT = selection_extractor.run(option::selection_mode::Defined,
                                                false, false, 1);
    m_model.builder().update_derived_components(true, false, 1);

    EXPECT_EQ(2, static_cast<int>(RESULT.selections.size()));
    EXPECT_EQ(2, static_cast<int>(m_model.selections().size()));

    /**
     * Check the numbers of covered variables and variable pointers.
     */
    {
        /// Constraint c_0
        auto variable_ptrs = m_model.selections()[0].variable_ptrs;
        EXPECT_EQ(10, static_cast<int>(variable_ptrs.size()));

        EXPECT_NE(
            variable_ptrs.end(),
            std::find(variable_ptrs.begin(), variable_ptrs.end(), &x_0(0, 0)));
        EXPECT_NE(
            variable_ptrs.end(),
            std::find(variable_ptrs.begin(), variable_ptrs.end(), &x_0(0, 9)));
    }

    {
        /// Constraint c_2
        auto variable_ptrs = m_model.selections()[1].variable_ptrs;
        EXPECT_EQ(400, static_cast<int>(variable_ptrs.size()));

        EXPECT_NE(
            variable_ptrs.end(),
            std::find(variable_ptrs.begin(), variable_ptrs.end(), &x_1(0, 0)));
        EXPECT_NE(variable_ptrs.end(),
                  std::find(variable_ptrs.begin(), variable_ptrs.end(),
                            &x_1(19, 19)));
    }

    /**
     * Check whether the corresponding constraint is enabled or not.
     */

    /// Constraint c_0
    EXPECT_FALSE(m_model.selections()[0].constraint_ptr->is_enabled());

    /// Constraint c_2
    EXPECT_FALSE(m_model.selections()[1].constraint_ptr->is_enabled());

    /**
     * Check the number of covered variables and variable pointers for each
     * category.
     */

    /// Selection
    {
        auto variable_ptrs =
            m_model.reference().variable_type.selection_variable_ptrs;
        EXPECT_EQ(10 + 20 * 20,
                  m_model.reference().number_of_selection_variables());
    }

    /// Binary
    {
        auto variable_ptrs =
            m_model.reference().variable_type.binary_variable_ptrs;
        EXPECT_EQ(10 * 10 + 20 * 20 + 2 - (10 + 20 * 20),
                  m_model.reference().number_of_binary_variables());
    }
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract_by_number_of_variables_order) {
    /// Case 1: smaller order
    {
        model::Model<int, double> model;

        auto& x_0 = model.create_variables("x_0", {10, 10}, 0, 1);
        auto& x_1 = model.create_variables("x_1", {20, 20}, 0, 1);
        auto& x_2 = model.create_variables("x_2", 2, 0, 1);

        /**
         * Selection constraint with 10 decision variables. The priority of this
         * constraint is the first.
         */
        model.create_constraint(
            "c_0", x_0.selection({0, model_component::Range::All}));

        /**
         * Selection constraint with 31 decision variables. The priority of this
         * constraint is the second.
         */
        model.create_constraint(
            "c_1", (x_0.sum({1, model_component::Range::All}) +
                    x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

        /**
         * Selection constraint with 400 decision variables. The priority of
         * this constraint is the third.
         */
        model.create_constraint("c_2", x_1.selection());

        /**
         * It is not selection but XOR constraint.
         */
        model.create_constraint("c_3", x_2.selection());

        model.builder().update_derived_components(true, false, 1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        const auto RESULT = selection_extractor.run(
            option::selection_mode::Smaller, false, false, 1);
        model.builder().update_derived_components(true, false, 1);

        EXPECT_EQ(2, static_cast<int>(RESULT.selections.size()));
        EXPECT_EQ(2, static_cast<int>(model.selections().size()));

        /**
         * Check the numbers of covered variables and variable pointers.
         */
        {
            /// Constraint c_0
            auto variable_ptrs = model.selections()[0].variable_ptrs;
            EXPECT_EQ(10, static_cast<int>(variable_ptrs.size()));

            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_0(0, 0)));
            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_0(0, 9)));
        }

        {
            /// Constraint c_1
            auto variable_ptrs = model.selections()[1].variable_ptrs;
            EXPECT_EQ(31, static_cast<int>(variable_ptrs.size()));

            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_0(1, 0)));
            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_0(1, 9)));
            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_1(1, 0)));
            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_1(1, 19)));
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
            EXPECT_EQ(10 + 31,
                      model.reference().number_of_selection_variables());
        }

        /// Binary
        {
            auto variable_ptrs =
                model.reference().variable_type.binary_variable_ptrs;
            EXPECT_EQ(10 * 10 + 20 * 20 + 2 - (10 + 31),
                      model.reference().number_of_binary_variables());
        }
    }

    /// Case 2: larger order
    {
        model::Model<int, double> model;

        auto& x_0 = model.create_variables("x_0", {10, 10}, 0, 1);
        auto& x_1 = model.create_variables("x_1", {20, 20}, 0, 1);
        auto& x_2 = model.create_variables("x_2", 2, 0, 1);

        /**
         * Selection constraint with 10 decision variables. The priority of this
         * constraint is the third.
         */
        model.create_constraint(
            "c_0", x_0.selection({0, model_component::Range::All}));

        /**
         * Selection constraint with 31 decision variables. The priority of this
         * constraint is the second. It will NOT be employed as selection
         * constraint because higher-priority constraint c_1 covers x_1.
         */
        model.create_constraint(
            "c_1", (x_0.sum({1, model_component::Range::All}) +
                    x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

        /**
         * Selection constraint with 400 decision variables. The priority of
         * this constraint is the first.
         */
        model.create_constraint("c_2", x_1.selection());

        /**
         * It is not selection but XOR constraint.
         */
        model.create_constraint("c_3", x_2.selection());

        model.builder().update_derived_components(true, false, 1);
        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        const auto RESULT = selection_extractor.run(
            option::selection_mode::Larger, false, false, 1);
        model.builder().update_derived_components(true, false, 1);

        EXPECT_EQ(2, static_cast<int>(RESULT.selections.size()));
        EXPECT_EQ(2, static_cast<int>(model.selections().size()));

        /**
         * Check the numbers of covered variables and variable pointers.
         */
        {
            /// Constraint c_2
            auto variable_ptrs = model.selections()[0].variable_ptrs;
            EXPECT_EQ(400, static_cast<int>(variable_ptrs.size()));

            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_1(0, 0)));
            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_1(19, 19)));
        }

        {
            /// Constraint c_0
            auto variable_ptrs = model.selections()[1].variable_ptrs;
            EXPECT_EQ(10, static_cast<int>(variable_ptrs.size()));

            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_0(0, 0)));
            EXPECT_NE(variable_ptrs.end(),
                      std::find(variable_ptrs.begin(), variable_ptrs.end(),
                                &x_0(0, 9)));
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
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract_by_independent) {
    auto& x_0 = m_model.create_variables("x_0", {10, 10}, 0, 1);
    auto& x_1 = m_model.create_variables("x_1", {20, 20}, 0, 1);
    auto& x_2 = m_model.create_variables("x_2", 2, 0, 1);

    /**
     * Selection constraint with 10 decision variables (no overlap).
     */
    m_model.create_constraint("c_0",
                              x_0.selection({0, model_component::Range::All}));

    /**
     * Selection constraint with 31 decision variables (overlap).
     */
    m_model.create_constraint(
        "c_1", (x_0.sum({1, model_component::Range::All}) +
                x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

    /**
     * Selection constraint with 400 decision variables (overlap).
     */
    m_model.create_constraint("c_2", x_1.selection());

    /**
     * It is not selection but XOR constraint.
     */
    m_model.create_constraint("c_3", x_2.selection());

    auto       selection_extractor = prepare_extractor();
    const auto RESULT              = selection_extractor.run(
        option::selection_mode::Independent, false, false, 1);
    m_model.builder().update_derived_components(true, false, 1);

    EXPECT_EQ(1, static_cast<int>(RESULT.selections.size()));
    EXPECT_EQ(1, static_cast<int>(m_model.selections().size()));

    /**
     * Check the numbers of covered variables and variable pointers.
     */
    {
        /// Constraint c_0
        auto variable_ptrs = m_model.selections()[0].variable_ptrs;
        EXPECT_EQ(10, static_cast<int>(variable_ptrs.size()));

        EXPECT_NE(
            variable_ptrs.end(),
            std::find(variable_ptrs.begin(), variable_ptrs.end(), &x_0(0, 0)));
        EXPECT_NE(
            variable_ptrs.end(),
            std::find(variable_ptrs.begin(), variable_ptrs.end(), &x_0(0, 9)));
    }

    /**
     * Check whether the corresponding constraint is enabled or not.
     */

    /// Constraint c_0
    EXPECT_FALSE(m_model.selections()[0].constraint_ptr->is_enabled());

    /**
     * Check the number of covered variables and variable pointers for each
     * category.
     */

    /// Selection
    {
        auto variable_ptrs =
            m_model.reference().variable_type.selection_variable_ptrs;
        EXPECT_EQ(10, m_model.reference().number_of_selection_variables());
    }

    /// Binary
    {
        auto variable_ptrs =
            m_model.reference().variable_type.binary_variable_ptrs;
        EXPECT_EQ(10 * 10 + 20 * 20 + 2 - 10,
                  m_model.reference().number_of_binary_variables());
    }
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract_by_user_defined) {
    auto& x_0 = m_model.create_variables("x_0", {10, 10}, 0, 1);
    auto& x_1 = m_model.create_variables("x_1", {20, 20}, 0, 1);
    auto& x_2 = m_model.create_variables("x_2", 2, 0, 1);

    /**
     * Selection constraint with 10 decision variables.
     */
    m_model.create_constraint("c_0",
                              x_0.selection({0, model_component::Range::All}));

    /**
     * Selection constraint with 31 decision variables.
     */
    auto& c_1 = m_model.create_constraint(
        "c_1", (x_0.sum({1, model_component::Range::All}) +
                x_1.sum({1, model_component::Range::All}) + x_2(0)) == 1);

    /**
     * Selection constraint with 400 decision variables.
     */
    m_model.create_constraint("c_2", x_1.selection());

    /**
     * It is not selection but XOR constraint.
     */
    m_model.create_constraint("c_3", x_2.selection());

    c_1[0].set_is_user_defined_selection(true);

    auto       selection_extractor = prepare_extractor();
    const auto RESULT              = selection_extractor.run(
        option::selection_mode::UserDefined, false, false, 1);
    m_model.builder().update_derived_components(true, false, 1);

    EXPECT_EQ(1, static_cast<int>(RESULT.selections.size()));
    EXPECT_EQ(1, static_cast<int>(m_model.selections().size()));

    /**
     * Check the numbers of covered variables and variable pointers.
     */
    {
        /// Constraint c_1
        auto variable_ptrs = m_model.selections()[0].variable_ptrs;
        EXPECT_EQ(31, static_cast<int>(variable_ptrs.size()));

        EXPECT_NE(
            variable_ptrs.end(),
            std::find(variable_ptrs.begin(), variable_ptrs.end(), &x_0(1, 0)));
        EXPECT_NE(
            variable_ptrs.end(),
            std::find(variable_ptrs.begin(), variable_ptrs.end(), &x_0(1, 9)));

        EXPECT_NE(
            variable_ptrs.end(),
            std::find(variable_ptrs.begin(), variable_ptrs.end(), &x_1(1, 0)));
        EXPECT_NE(
            variable_ptrs.end(),
            std::find(variable_ptrs.begin(), variable_ptrs.end(), &x_1(1, 19)));

        EXPECT_NE(variable_ptrs.end(), std::find(variable_ptrs.begin(),
                                                 variable_ptrs.end(), &x_2(0)));
    }

    /**
     * Check whether the corresponding constraint is enabled or not.
     */

    /// Constraint c_1
    EXPECT_FALSE(m_model.selections()[0].constraint_ptr->is_enabled());

    /**
     * Check the number of covered variables and variable pointers for each
     * category.
     */

    /// Selection
    {
        auto variable_ptrs =
            m_model.reference().variable_type.selection_variable_ptrs;
        EXPECT_EQ(31, m_model.reference().number_of_selection_variables());
    }

    /// Binary
    {
        auto variable_ptrs =
            m_model.reference().variable_type.binary_variable_ptrs;
        EXPECT_EQ(10 * 10 + 20 * 20 + 2 - 31,
                  m_model.reference().number_of_binary_variables());
    }
}

/*****************************************************************************/
TEST_F(TestSelectionExtractor, extract) {
    auto& x = m_model.create_variables("x", 4, 0, 1);
    auto& c = m_model.create_constraint("c0", x.selection());
    c(0).set_name("c0");
    auto       selection_extractor = prepare_extractor();
    const auto SELECTIONS =
        selection_extractor.extract(option::selection_mode::Defined);
    EXPECT_EQ(1, static_cast<int>(SELECTIONS.size()));
    EXPECT_EQ("c0", SELECTIONS[0].constraint_ptr->name());
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
