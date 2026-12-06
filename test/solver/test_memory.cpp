/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver;

/*****************************************************************************/
class TestMemory : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestMemory, constructor) {
    /// This test is covered by initialize() and setup().
}

/*****************************************************************************/
TEST_F(TestMemory, initialize) {
    Memory<int, double> memory;

    EXPECT_DOUBLE_EQ(memory.primal_intensity(), 0.0);
    EXPECT_DOUBLE_EQ(memory.dual_intensity(), 0.0);
    EXPECT_EQ(memory.total_update_count(), 0);
    EXPECT_DOUBLE_EQ(memory.total_update_count_reciprocal(), 0.0);
    EXPECT_EQ(memory.total_violation_count(), 0);
    EXPECT_DOUBLE_EQ(memory.total_violation_count_reciprocal(), 0.0);
}

/*****************************************************************************/
TEST_F(TestMemory, setup) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);
    EXPECT_DOUBLE_EQ(memory.primal_intensity(), 0.0);
    EXPECT_DOUBLE_EQ(memory.dual_intensity(), 0.0);
    EXPECT_EQ(x(0).local_last_update_iteration(),
              MemoryConstant::INITIAL_LOCAL_LAST_UPDATE_ITERATION);
}

/*****************************************************************************/
TEST_F(TestMemory, update_count) {
    /// This test is covered by update() and variable_update_counts().
}

/*****************************************************************************/
TEST_F(TestMemory, increment_update_count) {
    /// This test is covered by variable_update_counts().
}

/*****************************************************************************/
TEST_F(TestMemory, increment_violation_count_less) {
    /// This test is covered by variable_update_counts().
}

/*****************************************************************************/
TEST_F(TestMemory, increment_violation_count_greater) {
    /// This test is covered by variable_update_counts().
}

/*****************************************************************************/
TEST_F(TestMemory, violation_count_less) {
    /// This test is covered by variable_update_counts().
}

/*****************************************************************************/
TEST_F(TestMemory, violation_count_greater) {
    /// This test is covered by variable_update_counts().
}

/*****************************************************************************/
TEST_F(TestMemory, violation_count) {
    /// This test is covered by variable_update_counts().
}

/*****************************************************************************/
TEST_F(TestMemory, primal_intensity) {
    /// This test is covered by initialize() and update().
}

/*****************************************************************************/
TEST_F(TestMemory, dual_intensity) {
    /// This test is covered by initialize() and setup().
}

/*****************************************************************************/
TEST_F(TestMemory, update) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);

    neighborhood::Move<int, double> move;
    move.as_general();
    move.as_general();
    move.general.alterations.emplace_back(x(0).reference(), 1);

    memory.update(move, 1);

    EXPECT_GT(memory.primal_intensity(), 0.0);
    EXPECT_EQ(memory.total_update_count(), 1);
    EXPECT_DOUBLE_EQ(memory.total_update_count_reciprocal(), 1.0);
    EXPECT_EQ(x(0).local_last_update_iteration(), 1);
    EXPECT_EQ(memory.update_count(x(0).reference()), 1);
    EXPECT_EQ(memory.update_count(x(0).global_index()), 1);
}

/*****************************************************************************/
TEST_F(TestMemory, reset_local_last_update_iterations) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);

    neighborhood::Move<int, double> move;
    move.as_general();
    move.as_general();
    move.general.alterations.emplace_back(x(0).reference(), 1);
    memory.update(move, 5);
    EXPECT_EQ(x(0).local_last_update_iteration(), 5);

    memory.reset_local_last_update_iterations();
    EXPECT_EQ(x(0).local_last_update_iteration(),
              MemoryConstant::INITIAL_LOCAL_LAST_UPDATE_ITERATION);
}

/*****************************************************************************/
TEST_F(TestMemory, total_update_count) {
    /// This test is covered by initialize() and update().
}

/*****************************************************************************/
TEST_F(TestMemory, total_update_count_reciprocal) {
    /// This test is covered by initialize() and update().
}

/*****************************************************************************/
TEST_F(TestMemory, total_violation_count) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestMemory, total_violation_count_reciprocal) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestMemory, variable_update_counts) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.minimize(x(0) + x(1));

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);
    EXPECT_EQ(2u, memory.variable_update_counts().size());

    memory.increment_update_count(x(0).global_index());
    EXPECT_EQ(1, memory.update_count(x(0).global_index()));

    auto* constraint_ptr =
        model.reference().constraint.constraint_ptrs.front();
    memory.increment_violation_count_less(constraint_ptr->global_index());
    memory.increment_violation_count_greater(constraint_ptr->global_index());
    EXPECT_EQ(1, memory.violation_count_less(constraint_ptr->global_index()));
    EXPECT_EQ(1, memory.violation_count_greater(constraint_ptr->global_index()));
    EXPECT_EQ(2, memory.violation_count(constraint_ptr->global_index()));
    EXPECT_EQ(2, memory.violation_count(constraint_ptr));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/