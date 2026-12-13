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
TEST(TestStatus, constructor) {
    /// This test is covered by initialize() and setup().
}

/*****************************************************************************/
TEST(TestStatus, is_proven_infeasible) {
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
TEST(TestStatus, initialize) {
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
TEST(TestStatus, setup) {
    model::IPModel model;
    model.set_name("status_test_model");
    auto& x = model.create_variables("x", 2, 0, 1);
    auto& c = model.create_constraints("c", 1);
    c(0)    = (x(0) + x(1) >= 1);
    model.minimize(2 * x(0) + 3 * x(1));

    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.preprocess.is_enabled_presolve  = false;
    option.pdlp.is_enabled                 = false;
    option.cdcl.is_enabled                 = false;
    option.lagrange_dual.is_enabled        = false;
    option.local_search.is_enabled         = false;
    option.tabu_search.inner_iteration_max = 5;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    Status<int, double> status(&solver);
    EXPECT_EQ(&solver, status.solver_ptr);
    EXPECT_EQ(&model, status.model_ptr);
    EXPECT_EQ(result.status.termination_status, status.termination_status);

    utility::json::JsonObject json_object;
    status.add_summary(&json_object);
    status.add_option(&json_object);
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
TEST(TestStatus, print_penalty_coefficients) {
    /// Output helper; verified by manual inspection and CLI runs.
}

/*****************************************************************************/
TEST(TestStatus, print_update_counts) {
    /// Output helper; verified by manual inspection and CLI runs.
}

/*****************************************************************************/
TEST(TestStatus, print_violation_counts) {
    /// Output helper; verified by manual inspection and CLI runs.
}

/*****************************************************************************/
TEST(TestStatus, add_summary) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestStatus, add_option) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestStatus, add_nonzero_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestStatus, add_variable_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestStatus, add_variable_type_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestStatus, add_constraint_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestStatus, add_constraint_type_detail) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestStatus, add_partial_feasible_enumeration) {
    /// Case 1: Default status (model_ptr == nullptr) outputs empty array.
    {
        Status<int, double>       status;
        utility::json::JsonObject json_object;
        status.add_partial_feasible_enumeration(&json_object);
        ASSERT_TRUE(json_object.find("partial_feasible_enumeration_groups"));
        const auto GROUPS = json_object.get<utility::json::JsonArray>(
            "partial_feasible_enumeration_groups");
        EXPECT_TRUE(GROUPS.body.empty());
    }

    /// Case 2: Model with a small constraint group detected by
    /// PartialFeasibleEnumerator.
    {
        model::IPModel model;
        model.set_name("pfe_status_test_model");
        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 3);
        f(0)    = (x(0) - x(1) + x(2) + x(3) == 1);
        f(1)    = (x(0) - x(1) - x(2) - x(3) == -1);
        f(2)    = (x(0) + x(1) + 2 * x(2) <= 3);
        model.minimize(x(0) + 2 * x(1) + 3 * x(2) + 4 * x(3));

        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        model.partial_feasible_enumerator().run(false, false, 1);

        Status<int, double> status;
        status.model_ptr = &model;

        utility::json::JsonObject json_object;
        status.add_partial_feasible_enumeration(&json_object);
        ASSERT_TRUE(json_object.find("partial_feasible_enumeration_groups"));

        const auto GROUPS = json_object.get<utility::json::JsonArray>(
            "partial_feasible_enumeration_groups");
        ASSERT_EQ(1U, GROUPS.body.size());

        const auto GROUP     = GROUPS.get<utility::json::JsonObject>(0);
        const auto VARIABLES = GROUP.get<utility::json::JsonArray>("variables");
        const auto CONSTRAINTS =
            GROUP.get<utility::json::JsonArray>("constraints");
        const auto NUMBER_OF_SOLUTIONS =
            GROUP.get<int>("number_of_solutions");
        const auto SOLUTIONS = GROUP.get<utility::json::JsonArray>("solutions");
        const auto FIXED_VARIABLES =
            GROUP.get<utility::json::JsonObject>("fixed_variables");
        const auto EQUAL_PAIRS =
            GROUP.get<utility::json::JsonArray>("equal_variable_pairs");
        const auto NOT_EQUAL_PAIRS =
            GROUP.get<utility::json::JsonArray>("not_equal_variable_pairs");
        const auto IMPLIED_CLAUSES =
            GROUP.get<utility::json::JsonArray>("implied_binary_clauses");

        EXPECT_EQ(4U, VARIABLES.body.size());
        EXPECT_EQ(3U, CONSTRAINTS.body.size());
        EXPECT_EQ(3, NUMBER_OF_SOLUTIONS);
        ASSERT_EQ(3U, SOLUTIONS.body.size());
        EXPECT_TRUE(FIXED_VARIABLES.body.empty());
        ASSERT_EQ(1U, EQUAL_PAIRS.body.size());
        ASSERT_EQ(1U, NOT_EQUAL_PAIRS.body.size());
        ASSERT_GE(IMPLIED_CLAUSES.body.size(), 1U);

        const auto FIRST_CLAUSE =
            IMPLIED_CLAUSES.get<utility::json::JsonObject>(0);
        EXPECT_TRUE(FIRST_CLAUSE.find("first_variable"));
        EXPECT_TRUE(FIRST_CLAUSE.find("first_is_negated"));
        EXPECT_TRUE(FIRST_CLAUSE.find("second_variable"));
        EXPECT_TRUE(FIRST_CLAUSE.find("second_is_negated"));

        const auto EQUAL_PAIR = EQUAL_PAIRS.get<utility::json::JsonArray>(0);
        ASSERT_EQ(2U, EQUAL_PAIR.body.size());
        EXPECT_EQ("x[0]", EQUAL_PAIR.get<std::string>(0));
        EXPECT_EQ("x[1]", EQUAL_PAIR.get<std::string>(1));

        const auto NOT_EQUAL_PAIR =
            NOT_EQUAL_PAIRS.get<utility::json::JsonArray>(0);
        ASSERT_EQ(2U, NOT_EQUAL_PAIR.body.size());
        EXPECT_EQ("x[2]", NOT_EQUAL_PAIR.get<std::string>(0));
        EXPECT_EQ("x[3]", NOT_EQUAL_PAIR.get<std::string>(1));

        const auto FIRST_SOLUTION = SOLUTIONS.get<utility::json::JsonObject>(0);
        EXPECT_EQ(4U, FIRST_SOLUTION.body.size());
    }

    /// Case 2b: Model with fixed_variables and implied_binary_clauses in a
    /// small constraint group.
    {
        model::IPModel model;
        model.set_name("pfe_fixed_and_clause_test_model");
        auto& x = model.create_variables("x", 3, 0, 1);
        auto& f = model.create_constraints("f", 2);
        // x0 + x1 + x2 == 2 and x0 + x1 == 1 => x2 == 1 (fixed) and x0 != x1.
        f(0) = (x(0) + x(1) + x(2) == 2);
        f(1) = (x(0) + x(1) == 1);
        model.minimize(x(0) + x(1) + x(2));

        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        model.partial_feasible_enumerator().run(false, false, 1);

        Status<int, double> status;
        status.model_ptr = &model;

        utility::json::JsonObject json_object;
        status.add_partial_feasible_enumeration(&json_object);
        const auto GROUPS = json_object.get<utility::json::JsonArray>(
            "partial_feasible_enumeration_groups");
        ASSERT_EQ(1U, GROUPS.body.size());

        const auto GROUP = GROUPS.get<utility::json::JsonObject>(0);
        EXPECT_EQ(2, GROUP.get<int>("number_of_solutions"));
        const auto FIXED_VARIABLES =
            GROUP.get<utility::json::JsonObject>("fixed_variables");
        ASSERT_EQ(1U, FIXED_VARIABLES.body.size());
        EXPECT_EQ(1, FIXED_VARIABLES.get<int>("x[2]"));
    }

    /// Case 3: Live model with 0 small constraint groups outputs empty array.
    {
        model::IPModel model;
        model.set_name("empty_group_status_test_model");
        auto& x = model.create_variables("x", 2, 0, 1);
        auto& c = model.create_constraints("c", 1);
        c(0)    = (x(0) + x(1) >= 1);
        model.minimize(x(0) + x(1));

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = false;
        option.cdcl.is_enabled                 = false;
        option.lagrange_dual.is_enabled        = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.inner_iteration_max = 5;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();

        const std::string EMPTY_JSON =
            "/tmp/printemps_test_status_empty_groups.json";
        std::remove(EMPTY_JSON.c_str());

        result.status.write_json_by_name(EMPTY_JSON);
        const auto PARSED = utility::json::read_json_object(EMPTY_JSON);
        ASSERT_TRUE(PARSED.find("partial_feasible_enumeration_groups"));
        const auto GROUPS = PARSED.get<utility::json::JsonArray>(
            "partial_feasible_enumeration_groups");
        EXPECT_TRUE(GROUPS.body.empty());

        std::remove(EMPTY_JSON.c_str());
    }

    /// Case 4: Full solve and write_json_by_name / write_json_by_array.
    {
        model::IPModel model;
        model.set_name("pfe_status_json_io_test");
        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = (x(0) + x(1) - x(2) - x(3) == 1);
        f(1)    = (x(0) + x(1) + x(2) + x(3) == 3);
        model.minimize(x(0) + 2 * x(1) + 3 * x(2) + 4 * x(3));

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = false;
        option.cdcl.is_enabled                 = false;
        option.lagrange_dual.is_enabled        = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.inner_iteration_max = 5;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();

        const std::string NAME_JSON =
            "/tmp/printemps_test_status_pfe_name.json";
        const std::string ARRAY_JSON =
            "/tmp/printemps_test_status_pfe_array.json";
        std::remove(NAME_JSON.c_str());
        std::remove(ARRAY_JSON.c_str());

        result.status.write_json_by_name(NAME_JSON);
        result.status.write_json_by_array(ARRAY_JSON);

        const auto PARSED_NAME  = utility::json::read_json_object(NAME_JSON);
        const auto PARSED_ARRAY = utility::json::read_json_object(ARRAY_JSON);
        EXPECT_TRUE(PARSED_NAME.find("partial_feasible_enumeration_groups"));
        EXPECT_TRUE(PARSED_ARRAY.find("partial_feasible_enumeration_groups"));

        std::remove(NAME_JSON.c_str());
        std::remove(ARRAY_JSON.c_str());
    }
}

/*****************************************************************************/
TEST(TestStatus, write_json_by_name) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestStatus, write_json_by_array) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestStatus, termination_status_maps) {
    EXPECT_EQ(TerminationStatus::REACH_TARGET,
              TerminationStatusMap.at("REACH_TARGET"));
    EXPECT_EQ("REACH_TARGET",
              TerminationStatusInverseMap.at(TerminationStatus::REACH_TARGET));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/