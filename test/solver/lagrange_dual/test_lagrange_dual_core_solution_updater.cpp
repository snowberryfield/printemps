/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::lagrange_dual::core;

/*****************************************************************************/
class TestLagrangeDualCoreSolutionUpdater : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }

    matrix_model::MatrixModel create_sample_instance(void) {
        model::IPModel model;
        auto&          b = model.create_variables("b", 2, 0, 1);
        auto&          s = model.create_variables("s", 3, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (s(0) + s(1) + s(2) == 1);
        c(1)             = (b(0) + b(1) + s(0) >= 1);
        model.minimize(4 * b(0) + 5 * b(1) + 2 * s(0) + 6 * s(1) + 8 * s(2) +
                       3);

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.neighborhood.selection_mode    = option::selection_mode::Defined;
        model.builder().build(option, false);
        model.updater().update();
        return model.matrix_model_handler().export_matrix_model(false, true,
                                                                false);
    }
};

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, constructor) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, initialize) {
    LagrangeDualCoreSolutionUpdater updater;
    updater.initialize();
    SUCCEED();
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, setup) {
    auto                  instance = this->create_sample_instance();
    LagrangeDualCoreState state;
    LagrangeDualCoreSolutionUpdater updater;
    updater.setup(&instance, &state);

    EXPECT_EQ(static_cast<int>(state.primal.size()),
              instance.number_of_variables);
    EXPECT_EQ(static_cast<int>(state.primal_incumbent.size()),
              instance.number_of_variables);
    EXPECT_EQ(state.reduced_costs.size(),
              static_cast<std::size_t>(instance.number_of_variables));
    EXPECT_EQ(state.dual.size(),
              static_cast<std::size_t>(instance.number_of_constraints));
    EXPECT_EQ(state.dual_product.size(),
              static_cast<std::size_t>(instance.number_of_constraints));
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, update) {
    auto                  instance = this->create_sample_instance();
    LagrangeDualCoreState state;
    LagrangeDualCoreSolutionUpdater updater;
    updater.setup(&instance, &state);
    state.step_size = 1.0;

    double dual_term = 0.0;
    updater.update(&state, &dual_term);

    EXPECT_GE(state.current_total_violation, 0.0);
    /// Exactly one selection variable in [2, 5) must be 1.
    const int SELECTION_SUM =
        state.primal[2] + state.primal[3] + state.primal[4];
    EXPECT_EQ(1, SELECTION_SUM);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, materialize_lagrangian_incumbent) {
    auto                  instance = this->create_sample_instance();
    LagrangeDualCoreState state;
    LagrangeDualCoreSolutionUpdater updater;
    updater.setup(&instance, &state);

    /// No-op when has_lagrangian_incumbent is false
    state.has_lagrangian_incumbent = false;
    state.primal_incumbent.assign(instance.number_of_variables, -1);
    updater.materialize_lagrangian_incumbent(&state);
    EXPECT_EQ(-1, state.primal_incumbent[0]);

    /// Materializes primal and reduced costs from dual_incumbent when true
    state.has_lagrangian_incumbent = true;
    state.dual_incumbent.values.assign(instance.number_of_constraints, 0.0);
    updater.materialize_lagrangian_incumbent(&state);
    EXPECT_EQ(0, state.primal_incumbent[0]);
    EXPECT_EQ(0, state.primal_incumbent[1]);
    EXPECT_EQ(1, state.primal_incumbent[2]);
    EXPECT_EQ(0, state.primal_incumbent[3]);
    EXPECT_EQ(0, state.primal_incumbent[4]);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
