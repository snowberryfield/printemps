/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>
#include "common/scoped_working_directory.h"

namespace {
using namespace printemps;

/*****************************************************************************/
class TestInfeasibilityBehavior : public ::testing::Test {
   protected:
    option::Option m_option;

    void SetUp(void) override {
        m_option.output.verbose = option::verbose::Off;
    }

    void expect_infeasible(model::IPModel*       a_model_ptr,
                           const option::Option& a_OPTION) const {
        solver::IPSolver solver(a_model_ptr, a_OPTION);
        const auto       RESULT = solver.solve();
        EXPECT_EQ(solver::TerminationStatus::INFEASIBLE,
                  RESULT.status.termination_status);
        EXPECT_TRUE(RESULT.status.is_proven_infeasible());
        EXPECT_FALSE(RESULT.status.is_found_feasible_solution);
    }
};

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, preprocess_infeasible) {
    /**
     * Contradictory cycle on binary variables:
     * x0 == x1 == x2 == x3 == x4 == 1 - x0
     * which implies x0 == 1 - x0 (no binary solution).
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 5, 0, 1);
    auto&          f = model.create_constraints("f", 5);

    f(0) = (x(0) == x(1));
    f(1) = (x(1) == x(2));
    f(2) = (x(2) == x(3));
    f(3) = (x(3) == x(4));
    f(4) = (x(4) == 1 - x(0));

    auto option = m_option;

    expect_infeasible(&model, option);
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, pdlp_infeasible) {
    /**
     * LP relaxation is infeasible:
     * x >= 0, y >= 0
     * x + y <= 1
     * x + y >= 2
     */
    model::IPModel model;
    auto&          x  = model.create_variables("x", 2, 0, 10);
    auto&          c0 = model.create_constraint("c0");
    auto&          c1 = model.create_constraint("c1");
    c0                = (x(0) + x(1) <= 1);
    c1                = (x(0) + x(1) >= 2);

    auto option                           = m_option;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = true;
    option.pdlp.target                    = option::pdlp_target::All;
    option.cdcl.is_enabled                = false;

    expect_infeasible(&model, option);
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, cdcl_infeasible) {
    /**
     * Binary infeasible problem:
     * x0 + x1 == 1 and x0 - x1 == 0 (both in {0, 1})
     */
    model::IPModel model;
    auto&          x  = model.create_variables("x", 2, 0, 1);
    auto&          c0 = model.create_constraint("c0");
    auto&          c1 = model.create_constraint("c1");
    c0                = (x(0) + x(1) == 1);
    c1                = (x(0) == x(1));

    auto option                           = m_option;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = true;

    expect_infeasible(&model, option);
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, feasible_solution_status) {
    /**
     * Trivial feasible problem:
     * x0 + x1 <= 1
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    auto&          c = model.create_constraint("c");
    c                = (x(0) + x(1) <= 1);

    auto option = m_option;

    solver::IPSolver solver(&model, option);
    const auto       RESULT = solver.solve();

    EXPECT_EQ(RESULT.status.termination_status,
              solver::TerminationStatus::REACH_TARGET);
    EXPECT_FALSE(RESULT.status.is_proven_infeasible());
    EXPECT_TRUE(RESULT.status.is_found_feasible_solution);
    EXPECT_EQ(RESULT.solution.termination_status(),
              solver::TerminationStatus::REACH_TARGET);
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, json_serialization) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 5, 0, 1);
    auto&          f = model.create_constraints("f", 5);

    f(0) = (x(0) == x(1));
    f(1) = (x(1) == x(2));
    f(2) = (x(2) == x(3));
    f(3) = (x(3) == x(4));
    f(4) = (x(4) == 1 - x(0));

    auto option = m_option;

    solver::IPSolver solver(&model, option);
    const auto       RESULT = solver.solve();

    utility::json::JSONObject json_object;
    RESULT.status.add_summary(&json_object);

    EXPECT_EQ(std::any_cast<std::string>(json_object.at("termination_status")),
              "INFEASIBLE");

    EXPECT_TRUE(RESULT.solution.is_proven_infeasible());
    EXPECT_EQ(RESULT.solution.termination_status(),
              solver::TerminationStatus::INFEASIBLE);

    test_utility::ScopedWorkingDirectory working_directory;
    const std::string                    JSON_FILE =
        working_directory.path("test_named_solution.json");
    RESULT.solution.write_json_by_name(JSON_FILE);
    auto solution_json = utility::json::read_json_object(JSON_FILE);
    EXPECT_EQ(solution_json.get<std::string>("termination_status"),
              "INFEASIBLE");
    EXPECT_FALSE(solution_json.get<bool>("is_found_feasible_solution"));
    EXPECT_EQ(solution_json.at("objective").type(), typeid(std::nullptr_t));
    EXPECT_EQ(solution_json.at("total_violation").type(),
              typeid(std::nullptr_t));
    EXPECT_EQ(solution_json.at("variables").type(), typeid(std::nullptr_t));
    EXPECT_EQ(solution_json.at("expressions").type(), typeid(std::nullptr_t));
    EXPECT_EQ(solution_json.at("constraints").type(), typeid(std::nullptr_t));
    EXPECT_EQ(solution_json.at("violations").type(), typeid(std::nullptr_t));

    const std::string SOL_FILE =
        working_directory.path("test_named_solution.sol");
    RESULT.solution.write_solution(SOL_FILE);
    std::ifstream solution_ifs(SOL_FILE);
    std::string   first_line;
    std::getline(solution_ifs, first_line);
    EXPECT_EQ(first_line, "=infeasible=");
    std::string second_line;
    EXPECT_FALSE(std::getline(solution_ifs, second_line));
    solution_ifs.close();
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, preprocess_trivial_constraint_infeasible) {
    /**
     * Trivial unsatisfiable constraint:
     * x0, x1 >= 0, x0 + x1 <= -1 (impossible since min is 0 > -1)
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 10);
    auto&          c = model.create_constraint("c");
    c                = (x(0) + x(1) <= -1);

    auto option = m_option;

    expect_infeasible(&model, option);
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, preprocess_trivial_equality_infeasible) {
    /**
     * Trivial unsatisfiable equality constraint:
     * x0 in [0, 5], x0 == 10
     */
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 5);
    auto&          c = model.create_constraint("c");
    c                = (x == 10);

    auto option = m_option;

    expect_infeasible(&model, option);
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, standalone_infeasible_solution_output) {
    test_utility::ScopedWorkingDirectory working_directory;
    const std::string OPB_FILE = "test_infeasible_standalone.opb";
    std::ofstream     output_file_stream(OPB_FILE);
    output_file_stream << "* #variable= 1 #constraint= 2\n";
    output_file_stream << "1 x1 >= 2 ;\n";
    output_file_stream << "1 x1 <= 0 ;\n";
    output_file_stream.close();

    std::vector<const char*> argv = {"printemps", OPB_FILE.c_str(), "-v",
                                     "Off"};
    standalone::Standalone   standalone(argv.size(), argv.data());
    standalone.run();

    EXPECT_TRUE(std::ifstream("incumbent.json").good());
    EXPECT_TRUE(std::ifstream("incumbent.sol").good());
    EXPECT_TRUE(std::ifstream("status.json").good());

    // Check incumbent.sol has only "=infeasible="
    std::ifstream solution_input_file_stream("incumbent.sol");
    std::string   solution_line;
    std::getline(solution_input_file_stream, solution_line);
    EXPECT_EQ(solution_line, "=infeasible=");
    std::string solution_next_line;
    EXPECT_FALSE(std::getline(solution_input_file_stream, solution_next_line));
    solution_input_file_stream.close();

    // Check incumbent.json has null fields and INFEASIBLE termination_status
    auto json = utility::json::read_json_object("incumbent.json");
    EXPECT_EQ(json.get<std::string>("termination_status"), "INFEASIBLE");
    EXPECT_FALSE(json.get<bool>("is_found_feasible_solution"));
    EXPECT_EQ(json.at("objective").type(), typeid(std::nullptr_t));
    EXPECT_EQ(json.at("total_violation").type(), typeid(std::nullptr_t));
    EXPECT_EQ(json.at("variables").type(), typeid(std::nullptr_t));
    EXPECT_EQ(json.at("expressions").type(), typeid(std::nullptr_t));
    EXPECT_EQ(json.at("constraints").type(), typeid(std::nullptr_t));
    EXPECT_EQ(json.at("violations").type(), typeid(std::nullptr_t));
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, standalone_feasible_solution_output) {
    test_utility::ScopedWorkingDirectory working_directory;
    const std::string OPB_FILE = "test_feasible_standalone.opb";
    std::ofstream     output_file_stream(OPB_FILE);
    output_file_stream << "* #variable= 1 #constraint= 1\n";
    output_file_stream << "1 x1 >= 0 ;\n";
    output_file_stream.close();

    std::vector<const char*> argv = {"printemps", OPB_FILE.c_str(), "-v",
                                     "Off"};
    standalone::Standalone   standalone(argv.size(), argv.data());
    standalone.run();

    EXPECT_TRUE(std::ifstream("incumbent.json").good());
    EXPECT_TRUE(std::ifstream("incumbent.sol").good());
    EXPECT_TRUE(std::ifstream("status.json").good());

    // Check incumbent.sol starts with =obj=
    std::ifstream solution_ifs("incumbent.sol");
    std::string   solution_line;
    std::getline(solution_ifs, solution_line);
    EXPECT_EQ(solution_line.rfind("=obj=", 0), 0UL);
    solution_ifs.close();

    // Check incumbent.json has OPTIMAL termination_status and valid fields
    auto json = utility::json::read_json_object("incumbent.json");
    EXPECT_EQ(json.get<std::string>("termination_status"), "OPTIMAL");
    EXPECT_TRUE(json.get<bool>("is_found_feasible_solution"));
    EXPECT_NE(json.at("objective").type(), typeid(std::nullptr_t));
    EXPECT_NE(json.at("total_violation").type(), typeid(std::nullptr_t));
    EXPECT_NE(json.at("variables").type(), typeid(std::nullptr_t));
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, reach_target_termination_status) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    auto&          c = model.create_constraint("c");
    c                = (x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    auto option                           = m_option;
    option.general.target_objective_value = 0.0;

    solver::IPSolver solver(&model, option);
    const auto       RESULT = solver.solve();

    EXPECT_EQ(RESULT.status.termination_status,
              solver::TerminationStatus::REACH_TARGET);
    EXPECT_TRUE(RESULT.status.is_found_feasible_solution);
    EXPECT_EQ(RESULT.solution.termination_status(),
              solver::TerminationStatus::REACH_TARGET);
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior, no_feasible_solution_found_iteration_over) {
    model::IPModel model;
    auto&          x  = model.create_variables("x", 2, 0, 1);
    auto&          c1 = model.create_constraint("c1");
    auto&          c2 = model.create_constraint("c2");
    c1                = (x(0) + x(1) >= 2);
    c2                = (x(0) + x(1) <= 1);

    auto option                            = m_option;
    option.preprocess.is_enabled_presolve  = false;
    option.cdcl.is_enabled                 = false;
    option.lagrange_dual.is_enabled        = false;
    option.local_search.is_enabled         = false;
    option.tabu_search.outer_iteration_max = 0;

    solver::IPSolver solver(&model, option);
    const auto       RESULT = solver.solve();

    EXPECT_EQ(RESULT.status.termination_status,
              solver::TerminationStatus::ITERATION_OVER);
    EXPECT_FALSE(RESULT.status.is_found_feasible_solution);
    EXPECT_FALSE(RESULT.status.is_proven_infeasible());
    EXPECT_EQ(RESULT.solution.termination_status(),
              solver::TerminationStatus::ITERATION_OVER);
}

/*****************************************************************************/
TEST_F(TestInfeasibilityBehavior,
       preprocess_infeasible_initial_penalty_coefficient) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);

    model.create_constraint("c0", x(0) + x(1) >= 2);
    model.create_constraint("c1", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    auto option                                = m_option;
    option.preprocess.is_enabled_presolve      = true;
    option.penalty.initial_penalty_coefficient = 1234.5;

    solver::IPSolver solver(&model, option);
    const auto       RESULT = solver.solve();

    EXPECT_EQ(RESULT.status.termination_status,
              solver::TerminationStatus::INFEASIBLE);
    EXPECT_TRUE(RESULT.status.is_proven_infeasible());
    ASSERT_GT(RESULT.status.penalty_coefficients.count("c0"), 0U);
    ASSERT_GT(RESULT.status.penalty_coefficients.count("c1"), 0U);
    EXPECT_DOUBLE_EQ(
        RESULT.status.penalty_coefficients.at("c0").flat_indexed_values(0),
        1234.5);
    EXPECT_DOUBLE_EQ(
        RESULT.status.penalty_coefficients.at("c1").flat_indexed_values(0),
        1234.5);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
