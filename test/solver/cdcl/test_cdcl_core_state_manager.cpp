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
class TestCDCLCoreStateManager : public ::testing::Test {
   protected:
    model::IPModel m_model;

    matrix_model::MatrixModel create_sample_instance(void) {
        m_model.initialize();
        auto& x = m_model.create_variables("x", 3, 0, 1);
        auto& c = m_model.create_constraints("c", 2);
        c(0)    = (x(0) + x(1) >= 1);
        c(1)    = (x(1) + x(2) <= 1);
        m_model.minimize(x(0) + x(1) + x(2));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        m_model.builder().build(option, false);
        m_model.updater().update();
        return m_model.matrix_model_handler().export_matrix_model(false, false);
    }
};

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, constructor) {
    CDCLCoreStateManager default_manager;
    EXPECT_EQ(0, default_manager.iteration());
    EXPECT_EQ(0, default_manager.current_decision_level());

    auto           instance     = this->create_sample_instance();
    auto           static_model = CDCLStaticModelBuilder::build(&instance);
    option::Option option;
    CDCLCoreStateManager manager(&static_model, option);
    EXPECT_EQ(3, manager.model().number_of_variables());
    EXPECT_EQ(0, manager.current_decision_level());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, initialize) {
    auto           instance     = this->create_sample_instance();
    auto           static_model = CDCLStaticModelBuilder::build(&instance);
    option::Option option;
    CDCLCoreStateManager manager(&static_model, option);
    manager.initialize();
    EXPECT_EQ(0, manager.model().number_of_variables());
    EXPECT_EQ(0, manager.iteration());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, compute_luby_value) {
    EXPECT_EQ(1, CDCLCoreStateManager::compute_luby_value(1));
    EXPECT_EQ(1, CDCLCoreStateManager::compute_luby_value(2));
    EXPECT_EQ(2, CDCLCoreStateManager::compute_luby_value(3));
    EXPECT_EQ(1, CDCLCoreStateManager::compute_luby_value(4));
    EXPECT_EQ(1, CDCLCoreStateManager::compute_luby_value(5));
    EXPECT_EQ(2, CDCLCoreStateManager::compute_luby_value(6));
    EXPECT_EQ(4, CDCLCoreStateManager::compute_luby_value(7));
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, setup) {
    auto           instance     = this->create_sample_instance();
    auto           static_model = CDCLStaticModelBuilder::build(&instance);
    option::Option option;
    CDCLCoreStateManager manager;
    manager.setup(&static_model, option);

    EXPECT_EQ(3, manager.model().number_of_variables());
    EXPECT_EQ(3, manager.mutable_model().number_of_variables());
    EXPECT_EQ(option.cdcl.iteration_max, manager.option().cdcl.iteration_max);
    EXPECT_EQ(0, manager.state().iteration);
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, state) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, model) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, mutable_model) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, option) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, current_decision_level) {
    auto           instance     = this->create_sample_instance();
    auto           static_model = CDCLStaticModelBuilder::build(&instance);
    option::Option option;
    CDCLCoreStateManager manager(&static_model, option);

    EXPECT_EQ(0, manager.current_decision_level());
    manager.increment_decision_level();
    EXPECT_EQ(1, manager.current_decision_level());
    EXPECT_EQ(1, manager.trail_level_offsets_size());
    EXPECT_EQ(0, manager.trail_level_offset_at(0));

    manager.set_current_decision_level(0);
    manager.resize_trail_level_offsets(0);
    EXPECT_EQ(0, manager.current_decision_level());
    EXPECT_EQ(0, manager.trail_level_offsets_size());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, set_current_decision_level) {
    /// This test is covered by current_decision_level().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, increment_decision_level) {
    /// This test is covered by current_decision_level().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, push_trail) {
    auto           instance     = this->create_sample_instance();
    auto           static_model = CDCLStaticModelBuilder::build(&instance);
    option::Option option;
    CDCLCoreStateManager manager(&static_model, option);

    manager.push_trail(2);
    manager.push_trail(0);
    ASSERT_EQ(2u, manager.trail().size());
    EXPECT_EQ(0, manager.trail_index_of(2));
    EXPECT_EQ(1, manager.trail_index_of(0));

    manager.resize_trail(1);
    EXPECT_EQ(1u, manager.trail().size());

    manager.set_max_trail_size(2);
    EXPECT_EQ(2, manager.max_trail_size());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, resize_trail) {
    /// This test is covered by push_trail().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, resize_trail_level_offsets) {
    /// This test is covered by current_decision_level().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, trail_level_offset_at) {
    /// This test is covered by current_decision_level().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, trail_level_offsets_size) {
    /// This test is covered by current_decision_level().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, trail) {
    /// This test is covered by push_trail().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, trail_index_of) {
    /// This test is covered by push_trail().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, propagation_queue_head) {
    CDCLCoreStateManager manager;
    EXPECT_EQ(0, manager.propagation_queue_head());
    manager.set_propagation_queue_head(3);
    EXPECT_EQ(3, manager.propagation_queue_head());
    manager.mutable_propagation_queue_head() = 5;
    EXPECT_EQ(5, manager.propagation_queue_head());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, mutable_propagation_queue_head) {
    /// This test is covered by propagation_queue_head().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, set_propagation_queue_head) {
    /// This test is covered by propagation_queue_head().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, conflict_constraint) {
    CDCLCoreStateManager manager;
    const auto           REF =
        CDCLConstraintReference(CDCLConstraintType::CARDINALITY, 1);
    manager.set_conflict_constraint(REF);
    EXPECT_EQ(REF, manager.conflict_constraint());

    manager.set_last_conflict_constraint(REF);
    EXPECT_EQ(REF, manager.last_conflict_constraint());

    EXPECT_EQ(0, manager.repeated_conflict_constraints_count());
    manager.increment_repeated_conflict_constraints_count();
    EXPECT_EQ(1, manager.repeated_conflict_constraints_count());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, set_conflict_constraint_index) {
    /// This test is covered by conflict_constraint_index().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, last_conflict_constraint) {
    /// This test is covered by conflict_constraint_index().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, set_last_conflict_constraint) {
    /// This test is covered by conflict_constraint_index().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, repeated_conflict_constraints_count) {
    /// This test is covered by conflict_constraint_index().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager,
       increment_repeated_conflict_constraints_count) {
    /// This test is covered by conflict_constraint_index().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, on_variable_assigned) {
    auto           instance     = this->create_sample_instance();
    auto           static_model = CDCLStaticModelBuilder::build(&instance);
    option::Option option;
    CDCLCoreStateManager manager(&static_model, option);

    manager.mutable_model().assign(0, 1, 1, CDCLConstraintReference());
    manager.push_trail(0);
    manager.on_variable_assigned(1);
    EXPECT_EQ(1, manager.number_of_assigned_ones());
    EXPECT_EQ(0, manager.number_of_assigned_zeros());
    EXPECT_EQ(1, manager.number_of_assigned_variables());

    manager.resize_trail(0);
    manager.on_variable_unassigned(0);
    EXPECT_EQ(0, manager.number_of_assigned_ones());
    EXPECT_EQ(0, manager.number_of_assigned_variables());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, on_variable_unassigned) {
    /// This test is covered by on_variable_assigned().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, on_learned_constraint_added) {
    auto           instance     = this->create_sample_instance();
    auto           static_model = CDCLStaticModelBuilder::build(&instance);
    option::Option option;
    option.cdcl.restart_mode =
        option::cdcl_restart_mode::CDCLRestartMode::Adaptive;
    CDCLCoreStateManager manager(&static_model, option);

    CardinalityConstraint learned;
    learned.literal_block_distance    = 2;
    learned.positive_variable_indices = {0, 1};
    learned.negative_variable_indices = {2};
    manager.on_learned_clause_added(learned);
    EXPECT_EQ(2, manager.last_literal_block_distance());
    EXPECT_EQ(3, manager.last_learned_length());
    EXPECT_EQ(2, manager.total_learned_literal_block_distance());
    EXPECT_EQ(3, manager.total_learned_length());
    EXPECT_EQ(1, manager.total_learned_count());
    EXPECT_DOUBLE_EQ(2.0, manager.average_learned_literal_block_distance());
    EXPECT_DOUBLE_EQ(3.0, manager.average_learned_length());
    EXPECT_EQ(1, manager.conflicts_since_last_restart());
    EXPECT_DOUBLE_EQ(2.0, manager.fast_literal_block_distance_average());
    EXPECT_DOUBLE_EQ(2.0, manager.slow_literal_block_distance_average());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, on_restart) {
    auto           instance     = this->create_sample_instance();
    auto           static_model = CDCLStaticModelBuilder::build(&instance);
    option::Option option;
    CDCLCoreStateManager manager(&static_model, option);

    manager.on_restart();
    EXPECT_EQ(1, manager.number_of_restarts());
    EXPECT_GE(manager.restart_luby_count(), 1);

    manager.on_decision();
    EXPECT_EQ(1, manager.number_of_decisions());

    manager.on_propagation(3);
    EXPECT_EQ(3, manager.number_of_propagations());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, on_decision) {
    /// This test is covered by on_restart().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, on_propagation) {
    /// This test is covered by on_restart().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, number_of_conflicts) {
    CDCLCoreStateManager manager;
    EXPECT_EQ(0, manager.number_of_conflicts());
    manager.increment_number_of_conflicts();
    EXPECT_EQ(1, manager.number_of_conflicts());

    manager.set_conflict_limit(50);
    EXPECT_EQ(50, manager.conflict_limit());

    manager.set_elapsed_time(0.5);
    EXPECT_DOUBLE_EQ(0.5, manager.elapsed_time());

    manager.next_iteration();
    EXPECT_EQ(1, manager.iteration());
    manager.reset_iteration();
    EXPECT_EQ(0, manager.iteration());

    manager.set_termination_status(CDCLCoreTerminationStatus::FEASIBLE);
    EXPECT_EQ(CDCLCoreTerminationStatus::FEASIBLE,
              manager.termination_status());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, increment_number_of_conflicts) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, conflict_limit) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, set_conflict_limit) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, elapsed_time) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, set_elapsed_time) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, iteration) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, reset_iteration) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, next_iteration) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, set_termination_status) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, termination_status) {
    /// This test is covered by number_of_conflicts().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, last_literal_block_distance) {
    /// This test is covered by on_learned_constraint_added().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, last_learned_length) {
    /// This test is covered by on_learned_constraint_added().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, number_of_assigned_zeros) {
    /// This test is covered by on_variable_assigned().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, number_of_assigned_ones) {
    /// This test is covered by on_variable_assigned().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, number_of_assigned_variables) {
    /// This test is covered by on_variable_assigned().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, total_learned_literal_block_distance) {
    /// This test is covered by on_learned_constraint_added().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, total_learned_length) {
    /// This test is covered by on_learned_constraint_added().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, total_learned_count) {
    /// This test is covered by on_learned_constraint_added().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, average_learned_literal_block_distance) {
    /// This test is covered by on_learned_constraint_added().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, average_learned_length) {
    /// This test is covered by on_learned_constraint_added().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, number_of_restarts) {
    /// This test is covered by on_restart().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, number_of_decisions) {
    /// This test is covered by on_restart().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, number_of_propagations) {
    /// This test is covered by on_restart().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, restart_luby_count) {
    /// This test is covered by on_restart().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, literal_block_distance_queue) {
    /// This test is covered by on_learned_constraint_added().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, check_and_update_best_solution) {
    auto           instance     = this->create_sample_instance();
    auto           static_model = CDCLStaticModelBuilder::build(&instance);
    option::Option option;
    CDCLCoreStateManager manager(&static_model, option);

    manager.mutable_model().assign(0, 1, 1, CDCLConstraintReference());
    manager.mutable_model().assign(1, 0, 1, CDCLConstraintReference());
    manager.mutable_model().assign(2, 0, 1, CDCLConstraintReference());
    manager.check_and_update_best_solution();
    EXPECT_DOUBLE_EQ(0.0, manager.best_total_violation());
    EXPECT_EQ(3u, manager.best_solution().size());

    manager.update_feasible_solution();
    EXPECT_EQ(3u, manager.solution().size());
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, update_feasible_solution) {
    /// This test is covered by check_and_update_best_solution().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, solution) {
    /// This test is covered by check_and_update_best_solution().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, best_solution) {
    /// This test is covered by check_and_update_best_solution().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, best_total_violation) {
    /// This test is covered by check_and_update_best_solution().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, max_trail_size) {
    /// This test is covered by push_trail().
}

/*****************************************************************************/
TEST_F(TestCDCLCoreStateManager, set_max_trail_size) {
    /// This test is covered by push_trail().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
