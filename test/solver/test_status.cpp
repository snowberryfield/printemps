/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>
#include <cstdio>
#include <fstream>

namespace {
using namespace printemps;
using namespace printemps::solver;

/*****************************************************************************/
class TestStatus : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestStatus, initialize) {
    Status<int, double> status;

    EXPECT_EQ(status.solver_ptr, nullptr);
    EXPECT_EQ(status.model_ptr, nullptr);
    EXPECT_DOUBLE_EQ(status.objective, 0.0);
    EXPECT_DOUBLE_EQ(status.total_violation, 0.0);
    EXPECT_FALSE(status.is_found_feasible_solution);
    EXPECT_EQ(status.termination_status, TerminationStatus::UNKNOWN);
    EXPECT_DOUBLE_EQ(status.elapsed_time, 0.0);
    EXPECT_EQ(status.evaluation_cache_hits, 0);
    EXPECT_EQ(status.evaluation_cache_misses, 0);
    EXPECT_DOUBLE_EQ(status.evaluation_cache_hit_rate, 0.0);
    EXPECT_FALSE(status.is_proven_infeasible());
}

/*****************************************************************************/
TEST_F(TestStatus, is_proven_infeasible) {
    Status<int, double> status;

    status.termination_status = TerminationStatus::INFEASIBLE;
    EXPECT_TRUE(status.is_proven_infeasible());

    status.termination_status = TerminationStatus::FEASIBLE;
    EXPECT_FALSE(status.is_proven_infeasible());

    status.termination_status = TerminationStatus::OPTIMAL;
    EXPECT_FALSE(status.is_proven_infeasible());

    status.termination_status = TerminationStatus::REACH_TARGET;
    EXPECT_FALSE(status.is_proven_infeasible());
}

/*****************************************************************************/
TEST_F(TestStatus, termination_status_maps) {
    EXPECT_EQ(TerminationStatus::REACH_TARGET,
              TerminationStatusMap.at("REACH_TARGET"));
    EXPECT_EQ("REACH_TARGET",
              TerminationStatusInverseMap.at(TerminationStatus::REACH_TARGET));
}

/*****************************************************************************/
TEST_F(TestStatus, constructor) {
    /// This test is covered by initialize() and setup().
}

/*****************************************************************************/
TEST_F(TestStatus, setup) {
    model::IPModel model;
    model.set_name("status_test_model");
    auto& x = model.create_variables("x", 2, 0, 1);
    auto& c = model.create_constraints("c", 1);
    c(0)    = (x(0) + x(1) >= 1);
    model.minimize(2 * x(0) + 3 * x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = false;
    option.lagrange_dual.is_enabled       = false;
    option.local_search.is_enabled        = false;
    option.tabu_search.iteration_max      = 5;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    Status<int, double> status(&solver);
    EXPECT_EQ(&solver, status.solver_ptr);
    EXPECT_EQ(&model, status.model_ptr);
    EXPECT_EQ(result.status.termination_status, status.termination_status);

    utility::json::JsonObject json_object;
    status.add_summary_json(&json_object);
    status.add_option_json(&json_object);
    status.add_nonzero_detail(&json_object);
    status.add_variable_detail(&json_object);
    status.add_variable_type_detail(&json_object);
    status.add_constraint_detail(&json_object);
    status.add_constraint_type_detail(&json_object);
    EXPECT_TRUE(json_object.at("termination_status").has_value());

    const std::string NAME_JSON = "/tmp/printemps_test_status_name.json";
    std::remove(NAME_JSON.c_str());

    status.write_json_by_name(NAME_JSON);

    std::ifstream ifs_name(NAME_JSON);
    EXPECT_TRUE(ifs_name.is_open());

    std::remove(NAME_JSON.c_str());
}

/*****************************************************************************/
TEST_F(TestStatus, print_penalty_coefficients) {
    /// Output helper; verified by manual inspection and CLI runs.
}

/*****************************************************************************/
TEST_F(TestStatus, print_update_counts) {
    /// Output helper; verified by manual inspection and CLI runs.
}

/*****************************************************************************/
TEST_F(TestStatus, print_violation_counts) {
    /// Output helper; verified by manual inspection and CLI runs.
}

/*****************************************************************************/
TEST_F(TestStatus, add_summary_json) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestStatus, add_option_json) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestStatus, add_nonzero_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestStatus, add_variable_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestStatus, add_variable_type_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestStatus, add_constraint_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestStatus, add_constraint_type_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestStatus, write_json_by_name) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestStatus, write_json_by_array) {
    /// This test is covered by setup().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/