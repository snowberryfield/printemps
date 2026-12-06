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
class TestNamedSolution : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestNamedSolution, constructor) {
    solution::NamedSolution<int, double> solution;

    EXPECT_EQ("", solution.name());
    EXPECT_EQ(0, solution.number_of_variables());
    EXPECT_EQ(0, solution.number_of_constraints());
    EXPECT_DOUBLE_EQ(0.0, solution.objective());
    EXPECT_DOUBLE_EQ(0.0, solution.total_violation());
    EXPECT_FALSE(solution.is_feasible());
    EXPECT_EQ("UNKNOWN", solution.termination_status());
    EXPECT_FALSE(solution.is_proven_infeasible());
}

/*****************************************************************************/
TEST_F(TestNamedSolution, initialize) {
    model::Model<int, double> model("name");
    auto&                     x = model.create_variables("x", 2, 0, 1);
    auto&                     p = model.create_expression("p");
    auto&                     g = model.create_constraints("g", 2);

    p = x(0) + 2 * x(1);

    g(0) = x(0) + x(1) <= 1;
    g(1) = x(0) - x(1) == 1;
    model.minimize(x(0) + x(1));
    model.builder().update_derived_components(true, false, 1);
    x(0) = 1;
    x(1) = 1;

    model.updater().update();
    auto solution = model.state_exporter().export_named_solution();

    EXPECT_EQ("name", solution.name());
    EXPECT_EQ(2, solution.number_of_variables());
    EXPECT_EQ(2, solution.number_of_constraints());
    EXPECT_DOUBLE_EQ(2.0, solution.objective());
    EXPECT_DOUBLE_EQ(2.0, solution.total_violation());
    EXPECT_FALSE(solution.is_feasible());

    EXPECT_EQ(x(0).value(), solution.variables().at("x")[0]);
    EXPECT_EQ(x(0).value(), solution.variables("x")[0]);

    EXPECT_EQ(p(0).value(), solution.expressions().at("p")[0]);
    EXPECT_EQ(p(0).value(), solution.expressions("p")[0]);

    EXPECT_EQ(g(0).constraint_value(), solution.constraints().at("g")[0]);
    EXPECT_EQ(g(0).constraint_value(), solution.constraints("g")[0]);

    EXPECT_EQ(g(0).violation_value(), solution.violations().at("g")[0]);
    EXPECT_EQ(g(0).violation_value(), solution.violations("g")[0]);

    solution.initialize();
    EXPECT_EQ("", solution.name());
    EXPECT_EQ(0, solution.number_of_variables());
    EXPECT_EQ(0, solution.number_of_constraints());
    EXPECT_DOUBLE_EQ(0.0, solution.objective());
    EXPECT_DOUBLE_EQ(0.0, solution.total_violation());
    EXPECT_FALSE(solution.is_feasible());
    EXPECT_EQ("UNKNOWN", solution.termination_status());
    EXPECT_FALSE(solution.is_proven_infeasible());
}

/*****************************************************************************/
TEST_F(TestNamedSolution, write_solution) {
    model::Model<int, double> model("test_model");
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    x(0) = 1;
    x(1) = 0;
    model.updater().update();
    auto solution = model.state_exporter().export_named_solution();

    const std::string file_name = "test_solution_output.sol";
    solution.write_solution(file_name);

    std::ifstream ifs(file_name);
    ASSERT_TRUE(ifs.is_open());
    std::string content((std::istreambuf_iterator<char>(ifs)),
                        std::istreambuf_iterator<char>());
    ifs.close();
    std::remove(file_name.c_str());

    EXPECT_NE(content.find("x[0] 1\n"), std::string::npos);
    EXPECT_NE(content.find("x[1] 0\n"), std::string::npos);
}

/*****************************************************************************/
TEST_F(TestNamedSolution, variables_without_arguments) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, variables_with_arguments) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, expressions_without_arguments) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, expressions_with_arguments) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, constraints_without_arguments) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, constraints_with_arguments) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, violations_without_arguments) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, violations_with_arguments) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, name) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, number_of_variables) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, number_of_constraints) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, objective) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, total_violation) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, is_feasible) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestNamedSolution, termination_status) {
    solution::NamedSolution<int, double> solution;
    EXPECT_EQ("UNKNOWN", solution.termination_status());
    solution.set_termination_status("OPTIMAL");
    EXPECT_EQ("OPTIMAL", solution.termination_status());
}

/*****************************************************************************/
TEST_F(TestNamedSolution, is_proven_infeasible) {
    solution::NamedSolution<int, double> solution;
    EXPECT_FALSE(solution.is_proven_infeasible());
    solution.set_is_proven_infeasible(true);
    EXPECT_TRUE(solution.is_proven_infeasible());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/