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
/// Covers: constructor, initialize(), minimize()
TEST(TestCDCLCoreClauseMinimizer, minimize) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c", x(0) + x(1) + x(2) >= 1);
    model.minimize(x(0) + x(1) + x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);
    const auto STATIC_MODEL = CDCLStaticModelBuilder::build(&instance);
    CDCLCoreStateManager state_manager(&STATIC_MODEL, option);

    // Add clause (~x0 v x1): when x0 = 1, x1 = 1 is implied
    const int  IMPLICATION_CLAUSE[2] = {make_literal(1, 0), make_literal(0, 1)};
    const auto REASON                = state_manager.mutable_model().add_clause(
        IMPLICATION_CLAUSE, 2, 2, true);

    // Decision level 1: decide x0 = 1, then imply x1 = 1 via REASON
    state_manager.increment_decision_level();
    state_manager.mutable_model().assign(
        0, 1, 1,
        CDCLConstraintReference{CDCLConstraintType::NONE,
                                CDCLCoreConstant::NO_CONSTRAINT});
    state_manager.push_trail(0);

    state_manager.mutable_model().assign(1, 1, 1, REASON);
    state_manager.push_trail(1);

    // Decision level 2: decide x2 = 1
    state_manager.increment_decision_level();
    state_manager.mutable_model().assign(
        2, 1, 2,
        CDCLConstraintReference{CDCLConstraintType::NONE,
                                CDCLCoreConstant::NO_CONSTRAINT});
    state_manager.push_trail(2);

    // Learned clause (~x2 v ~x0 v ~x1): ~x1 is redundant because x0 -> x1
    std::vector<int> learned_literals = {make_literal(2, 1), make_literal(0, 1),
                                         make_literal(1, 1)};
    constexpr int    CONFLICT_ID      = 1;
    constexpr int    POISON_ID        = 2;
    constexpr int    REMOVABLE_ID     = 3;
    std::vector<int> seen_marker      = {CONFLICT_ID, CONFLICT_ID, CONFLICT_ID};

    CDCLCoreClauseMinimizer minimizer;
    minimizer.minimize(CONFLICT_ID, POISON_ID, REMOVABLE_ID, &learned_literals,
                       state_manager, &seen_marker);

    ASSERT_EQ(2U, learned_literals.size());
    EXPECT_EQ(make_literal(2, 1), learned_literals[0]);
    EXPECT_EQ(make_literal(0, 1), learned_literals[1]);

    // Single-literal clause remains unchanged
    std::vector<int> unit_clause = {make_literal(2, 1)};
    minimizer.initialize();
    minimizer.minimize(CONFLICT_ID, POISON_ID, REMOVABLE_ID, &unit_clause,
                       state_manager, &seen_marker);
    ASSERT_EQ(1U, unit_clause.size());
    EXPECT_EQ(make_literal(2, 1), unit_clause[0]);

    // Case 2: Non-redundant literal (antecedent decision variable not in clause
    // -> poisoned and preserved)
    {
        model::IPModel model_poison;
        auto&          y = model_poison.create_variables("y", 4, 0, 1);
        model_poison.create_constraint("c", y(0) + y(1) + y(2) + y(3) >= 1);
        model_poison.minimize(y(0) + y(1) + y(2) + y(3));
        model_poison.builder().build(option, false);
        model_poison.updater().update();

        auto instance_poison =
            model_poison.matrix_model_handler().export_matrix_model(false,
                                                                    false);
        const auto STATIC_MODEL_POISON =
            CDCLStaticModelBuilder::build(&instance_poison);
        CDCLCoreStateManager state_manager_poison(&STATIC_MODEL_POISON, option);

        // (~y0 v y1): y0 = 1 -> y1 = 1
        const int  IMP_CLAUSE[2] = {make_literal(1, 0), make_literal(0, 1)};
        const auto REASON_POISON =
            state_manager_poison.mutable_model().add_clause(IMP_CLAUSE, 2, 2,
                                                            true);

        // Level 1: decide y0 = 1, imply y1 = 1
        state_manager_poison.increment_decision_level();
        state_manager_poison.mutable_model().assign(
            0, 1, 1,
            CDCLConstraintReference{CDCLConstraintType::NONE,
                                    CDCLCoreConstant::NO_CONSTRAINT});
        state_manager_poison.push_trail(0);
        state_manager_poison.mutable_model().assign(1, 1, 1, REASON_POISON);
        state_manager_poison.push_trail(1);

        // Level 2: decide y2 = 1
        state_manager_poison.increment_decision_level();
        state_manager_poison.mutable_model().assign(
            2, 1, 2,
            CDCLConstraintReference{CDCLConstraintType::NONE,
                                    CDCLCoreConstant::NO_CONSTRAINT});
        state_manager_poison.push_trail(2);

        // Learned clause (~y2 v ~y1): ~y0 is NOT in clause, so ~y1 cannot be
        // removed
        std::vector<int> learned = {make_literal(2, 1), make_literal(1, 1)};
        std::vector<int> marker  = {0, CONFLICT_ID, CONFLICT_ID, 0};
        minimizer.minimize(CONFLICT_ID, POISON_ID, REMOVABLE_ID, &learned,
                           state_manager_poison, &marker);
        ASSERT_EQ(2U, learned.size());
        EXPECT_EQ(make_literal(2, 1), learned[0]);
        EXPECT_EQ(make_literal(1, 1), learned[1]);
        EXPECT_EQ(POISON_ID, marker[0]);
    }

    // Case 3: Cardinality antecedent minimization
    {
        model::IPModel model_card;
        auto&          z = model_card.create_variables("z", 4, 0, 1);
        // Cardinality: z0 + z1 + z2 >= 2 (if z0 = 0, then z1 = 1 and z2 = 1)
        model_card.create_constraint("c", z(0) + z(1) + z(2) >= 2);
        model_card.minimize(z(0) + z(1) + z(2) + z(3));
        model_card.builder().build(option, false);
        model_card.updater().update();

        auto instance_card =
            model_card.matrix_model_handler().export_matrix_model(false, false);
        const auto STATIC_MODEL_CARD =
            CDCLStaticModelBuilder::build(&instance_card);
        ASSERT_EQ(1U, STATIC_MODEL_CARD.cardinality_constraints().size());
        CDCLCoreStateManager state_manager_card(&STATIC_MODEL_CARD, option);

        // Level 1: decide z0 = 0, imply z1 = 1 via cardinality constraint 0
        state_manager_card.increment_decision_level();
        state_manager_card.mutable_model().assign(
            0, 0, 1,
            CDCLConstraintReference{CDCLConstraintType::NONE,
                                    CDCLCoreConstant::NO_CONSTRAINT});
        state_manager_card.push_trail(0);
        state_manager_card.mutable_model().assign(
            1, 1, 1,
            CDCLConstraintReference{CDCLConstraintType::CARDINALITY, 0});
        state_manager_card.push_trail(1);

        // Level 2: decide z3 = 1
        state_manager_card.increment_decision_level();
        state_manager_card.mutable_model().assign(
            3, 1, 2,
            CDCLConstraintReference{CDCLConstraintType::NONE,
                                    CDCLCoreConstant::NO_CONSTRAINT});
        state_manager_card.push_trail(3);

        // Learned clause (~z3 v z0 v ~z1): ~z1 is redundant given z0
        std::vector<int> learned = {make_literal(3, 1), make_literal(0, 0),
                                    make_literal(1, 1)};
        std::vector<int> marker  = {CONFLICT_ID, CONFLICT_ID, 0, CONFLICT_ID};
        minimizer.minimize(CONFLICT_ID, POISON_ID, REMOVABLE_ID, &learned,
                           state_manager_card, &marker);
        ASSERT_EQ(2U, learned.size());
        EXPECT_EQ(make_literal(3, 1), learned[0]);
        EXPECT_EQ(make_literal(0, 0), learned[1]);
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
