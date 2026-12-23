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
/// Covers: constructor, initialize(), setup(), analyze(), learned_literals()
TEST(TestCDCLCoreConflictAnalyzer, analyze) {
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

    CDCLCoreBrancher brancher;
    brancher.setup(state_manager.model().initial_activities());

    // Build implication graph at decision level 1:
    //   x0 = 1 (decision) -> x1 = 1 via (~x0 v x1)
    //   x1 = 1            -> x2 = 1 via (~x1 v x2)
    //   conflict on (~x1 v ~x2)
    const int  REASON_FIRST_LITERALS[2]  = {make_literal(1, 0),
                                            make_literal(0, 1)};
    const int  REASON_SECOND_LITERALS[2] = {make_literal(2, 0),
                                            make_literal(1, 1)};
    const int  CONFLICT_LITERALS[2] = {make_literal(1, 1), make_literal(2, 1)};
    const auto REASON_FIRST         = state_manager.mutable_model().add_clause(
        REASON_FIRST_LITERALS, 2, 2, true);
    const auto REASON_SECOND = state_manager.mutable_model().add_clause(
        REASON_SECOND_LITERALS, 2, 2, true);
    const auto CONFLICT_CLAUSE =
        state_manager.mutable_model().add_clause(CONFLICT_LITERALS, 2, 2, true);

    state_manager.increment_decision_level();
    state_manager.mutable_model().assign(
        0, 1, 1,
        CDCLConstraintReference{CDCLConstraintType::NONE,
                                CDCLCoreConstant::NO_CONSTRAINT});
    state_manager.push_trail(0);

    state_manager.mutable_model().assign(1, 1, 1, REASON_FIRST);
    state_manager.push_trail(1);

    state_manager.mutable_model().assign(2, 1, 1, REASON_SECOND);
    state_manager.push_trail(2);

    state_manager.set_conflict_constraint(CONFLICT_CLAUSE);

    CDCLCoreConflictAnalyzer analyzer;
    analyzer.setup(STATIC_MODEL.number_of_variables());

    const auto ANALYSIS_RESULT =
        analyzer.analyze(state_manager, option, &brancher);

    // 1-UIP is x1 (forces x1 = 0 at decision level 0)
    EXPECT_EQ(0, ANALYSIS_RESULT.backjump_level);
    EXPECT_EQ(1, ANALYSIS_RESULT.unique_implication_point_variable_index);
    EXPECT_EQ(0, ANALYSIS_RESULT.unique_implication_point_forced_value);
    EXPECT_EQ(1, ANALYSIS_RESULT.literal_block_distance);
    ASSERT_EQ(1U, analyzer.learned_literals().size());
    EXPECT_EQ(make_literal(1, 1), analyzer.learned_literals()[0]);

    // Case 2: Multi-level 1-UIP (backjump_level > 0, LBD == 2)
    {
        model::IPModel model_multi;
        auto&          y = model_multi.create_variables("y", 4, 0, 1);
        model_multi.create_constraint("c", y(0) + y(1) + y(2) + y(3) >= 1);
        model_multi.minimize(y(0) + y(1) + y(2) + y(3));
        model_multi.builder().build(option, false);
        model_multi.updater().update();

        auto instance_multi =
            model_multi.matrix_model_handler().export_matrix_model(false,
                                                                   false);
        const auto STATIC_MODEL_MULTI =
            CDCLStaticModelBuilder::build(&instance_multi);
        CDCLCoreStateManager state_manager_multi(&STATIC_MODEL_MULTI, option);
        CDCLCoreBrancher     brancher_multi;
        brancher_multi.setup(state_manager_multi.model().initial_activities());

        // Level 1: decide y0 = 1
        state_manager_multi.increment_decision_level();
        state_manager_multi.mutable_model().assign(
            0, 1, 1,
            CDCLConstraintReference{CDCLConstraintType::NONE,
                                    CDCLCoreConstant::NO_CONSTRAINT});
        state_manager_multi.push_trail(0);

        // Level 2: decide y1 = 1 -> imply y2 = 1 via (~y0 v ~y1 v y2)
        //          conflict on (~y1 v ~y2)
        const int  REASON_LITS[3]   = {make_literal(2, 0), make_literal(0, 1),
                                       make_literal(1, 1)};
        const int  CONFLICT_LITS[2] = {make_literal(1, 1), make_literal(2, 1)};
        const auto REASON_REF = state_manager_multi.mutable_model().add_clause(
            REASON_LITS, 3, 2, true);
        const auto CONFLICT_REF =
            state_manager_multi.mutable_model().add_clause(CONFLICT_LITS, 2, 2,
                                                           true);

        state_manager_multi.increment_decision_level();
        state_manager_multi.mutable_model().assign(
            1, 1, 2,
            CDCLConstraintReference{CDCLConstraintType::NONE,
                                    CDCLCoreConstant::NO_CONSTRAINT});
        state_manager_multi.push_trail(1);
        state_manager_multi.mutable_model().assign(2, 1, 2, REASON_REF);
        state_manager_multi.push_trail(2);
        state_manager_multi.set_conflict_constraint(CONFLICT_REF);

        CDCLCoreConflictAnalyzer analyzer_multi;
        analyzer_multi.setup(STATIC_MODEL_MULTI.number_of_variables());
        const auto RESULT_MULTI = analyzer_multi.analyze(
            state_manager_multi, option, &brancher_multi);

        // Learned clause: (~y1 v ~y0), 1-UIP = y1 (forced 0), backjump_level =
        // 1, LBD = 2
        EXPECT_EQ(1, RESULT_MULTI.backjump_level);
        EXPECT_EQ(1, RESULT_MULTI.unique_implication_point_variable_index);
        EXPECT_EQ(0, RESULT_MULTI.unique_implication_point_forced_value);
        EXPECT_EQ(2, RESULT_MULTI.literal_block_distance);
        ASSERT_EQ(2U, analyzer_multi.learned_literals().size());
        EXPECT_EQ(make_literal(1, 1), analyzer_multi.learned_literals()[0]);
        EXPECT_EQ(make_literal(0, 1), analyzer_multi.learned_literals()[1]);
    }

    // Case 3: Empty trail fallback returns NO_VARIABLE
    {
        CDCLCoreStateManager empty_state_manager(&STATIC_MODEL, option);
        empty_state_manager.set_conflict_constraint(
            CDCLConstraintReference{CDCLConstraintType::CLAUSE, 0});
        CDCLCoreConflictAnalyzer empty_analyzer;
        empty_analyzer.setup(STATIC_MODEL.number_of_variables());
        const auto EMPTY_RESULT =
            empty_analyzer.analyze(empty_state_manager, option, &brancher);
        EXPECT_EQ(CDCLCoreConstant::NO_VARIABLE,
                  EMPTY_RESULT.unique_implication_point_variable_index);
        EXPECT_TRUE(empty_analyzer.learned_literals().empty());
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
