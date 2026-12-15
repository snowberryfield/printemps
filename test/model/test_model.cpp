/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>
#include <fstream>
#include "common/scoped_working_directory.h"

namespace {
using namespace printemps;

/*****************************************************************************/
TEST(TestModel, initialize) {
    model::Model<int, double> model;

    /// These declarations are for googletest constraint.
    /// http://opencv.jp/googletestdocs/FAQ.html#faq-the-compiler-complains-about-undefined-reference
    auto max_number_of_variable_proxies =
        model_handler::ComponentCreatorConstant::MAX_NUMBER_OF_VARIABLE_PROXIES;
    auto max_number_of_expression_proxies = model_handler::
        ComponentCreatorConstant::MAX_NUMBER_OF_EXPRESSION_PROXIES;
    auto max_number_of_constraint_proxies = model_handler::
        ComponentCreatorConstant::MAX_NUMBER_OF_CONSTRAINT_PROXIES;

    EXPECT_EQ("", model.name());

    EXPECT_EQ(max_number_of_variable_proxies,
              static_cast<int>(model.variable_proxies().capacity()));
    EXPECT_EQ(max_number_of_expression_proxies,
              static_cast<int>(model.expression_proxies().capacity()));
    EXPECT_EQ(max_number_of_constraint_proxies,
              static_cast<int>(model.constraint_proxies().capacity()));

    EXPECT_TRUE(model.variable_names().empty());
    EXPECT_TRUE(model.expression_names().empty());
    EXPECT_TRUE(model.constraint_names().empty());

    EXPECT_FALSE(model.is_defined_objective());
    EXPECT_TRUE(model.is_minimization());
    EXPECT_FALSE(model.is_solved());
    EXPECT_FALSE(model.is_all_integer_coefficients());
    EXPECT_FALSE(model.is_all_integer_objective_coefficients());
    EXPECT_FALSE(model.is_all_binary_variables());
    EXPECT_FALSE(model.is_monotone());
    EXPECT_FALSE(model.is_feasible());
    EXPECT_FALSE(model.current_is_feasible());
    EXPECT_FALSE(model.previous_is_feasible());
    EXPECT_DOUBLE_EQ(0.0, model.global_penalty_coefficient());
    EXPECT_DOUBLE_EQ(1.0, model.sign());

    EXPECT_TRUE(model.selections().empty());
    EXPECT_TRUE(model.current_violative_constraint_ptrs().empty());

    EXPECT_TRUE(model.flippable_variable_ptr_pairs().empty());
}

/*****************************************************************************/
TEST(TestModel, build) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, set_name) {
    model::Model<int, double> model;
    EXPECT_EQ("", model.name());
    model.set_name("name");
    EXPECT_EQ("name", model.name());
}

/*****************************************************************************/
TEST(TestModel, minimize) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, maximize) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_defined_objective) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, set_is_minimization) {
    model::Model<int, double> model;
    EXPECT_TRUE(model.is_minimization());
    model.set_is_minimization(false);
    EXPECT_FALSE(model.is_minimization());
    model.set_is_minimization(true);
    EXPECT_TRUE(model.is_minimization());
}

/*****************************************************************************/
TEST(TestModel, is_minimization) {
    /// This test is covered by set_is_minimization().
}

/*****************************************************************************/
TEST(TestModel, set_is_solved) {
    model::Model<int, double> model;
    EXPECT_FALSE(model.is_solved());
    model.set_is_solved(true);
    EXPECT_TRUE(model.is_solved());
    model.set_is_solved(false);
    EXPECT_FALSE(model.is_solved());
}

/*****************************************************************************/
TEST(TestModel, is_solved) {
    /// This test is covered by set_is_solved().
}

/*****************************************************************************/
TEST(TestModel, is_all_integer_coefficients) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_all_integer_objective_coefficients) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_all_binary_variables) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_monotone) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_feasible) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, current_is_feasible) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, previous_is_feasible) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, set_global_penalty_coefficient) {
    model::Model<int, double> model;
    model.set_global_penalty_coefficient(1E7);
    EXPECT_DOUBLE_EQ(1E7, model.global_penalty_coefficient());
}

/*****************************************************************************/
TEST(TestModel, global_penalty_coefficient) {
    /// This test is covered by set_global_penalty_coefficient().
}

/*****************************************************************************/
TEST(TestModel, sign) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, constructor_arg_name) {
    model::Model<int, double> model("name");
    EXPECT_EQ("name", model.name());
}

/*****************************************************************************/
TEST(TestModel, name) {
    /// This test is covered by set_name().
}

/*****************************************************************************/
TEST(TestModel, create_variable) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_variables) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_expression) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_expressions) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_constraint) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_constraints) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, variable_proxies) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, expression_proxies) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, constraint_proxies) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, objective) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, variable_names) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, expression_names) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, constraint_names) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, selections) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, current_violative_constraint_ptrs) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, flippable_variable_ptr_pairs) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, neighborhood) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, problem_size_reducer) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, verifier) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, reference) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, reference_original) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, builder) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, component_creator) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, evaluator) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, updater) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, printer) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, mip_handler) {
    /// This test is covered by test_mip_handler.cpp.
}

/*****************************************************************************/
TEST(TestModel, opb_handler) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, wcnf_handler) {
    /// This test is covered by test_wcnf_handler.cpp.
}

/*****************************************************************************/
TEST(TestModel, json_handler) {
    /// This test is covered by test_json_handler.cpp.
}

/*****************************************************************************/
TEST(TestModel, matrix_model_handler) {
    /// This test is covered by test_matrix_model_handler.cpp.
}

/*****************************************************************************/
TEST(TestModel, initial_solution_handler) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, state_exporter) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, inspector) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, solve) {
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.create_constraint("c", x(0) + x(1) >= 1);
        model.minimize(2 * x(0) + 3 * x(1));

        option::Option option;
        option.output.verbose = option::verbose::Off;

        auto result = model.solve(option);
        EXPECT_TRUE(model.is_solved());
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(2.0, result.solution.objective());
        EXPECT_EQ(result.status.termination_status,
                  result.solution.termination_status());
        EXPECT_THROW(model.solve(option), std::runtime_error);
        EXPECT_THROW(model.solve(), std::runtime_error);
    }

    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.create_constraint("c", x(0) + x(1) >= 1);
        model.minimize(2 * x(0) + 3 * x(1));

        int            callback_count = 0;
        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.pdlp.is_enabled                 = false;
        option.lagrange_dual.is_enabled        = false;
        option.cdcl.is_enabled                 = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.is_enabled          = true;
        option.tabu_search.outer_iteration_max = 1;

        auto result =
            model.solver(option)
                .set_callback([&callback_count](auto*) { callback_count++; })
                .set_check_interrupt([]() { return false; })
                .solve();
        EXPECT_TRUE(model.is_solved());
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_GE(callback_count, 1);
    }
}

/*****************************************************************************/
TEST(TestModel, read_files) {
    test_utility::ScopedWorkingDirectory working_directory;

    // LP
    {
        const std::string LP_PATH = working_directory.path("sample.lp");
        std::ofstream     ofs(LP_PATH);
        ofs << "Minimize\n"
            << " obj: 2 x0 + 3 x1\n"
            << "Subject To\n"
            << " c0: x0 + x1 >= 1\n"
            << "Binary\n"
            << " x0 x1\n"
            << "End\n";
        ofs.close();

        model::IPModel model;
        model.read_lp(LP_PATH);
        EXPECT_EQ("sample", model.name());
        option::Option option;
        option.output.verbose = option::verbose::Off;
        auto result           = model.solve(option);
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(2.0, result.solution.objective());

        model::IPModel model_auto;
        model_auto.read_file(LP_PATH);
        EXPECT_EQ("sample", model_auto.name());
        auto result_auto = model_auto.solve(option);
        EXPECT_TRUE(result_auto.solution.is_feasible());
        EXPECT_DOUBLE_EQ(2.0, result_auto.solution.objective());
    }

    // MPS
    {
        const std::string MPS_PATH = working_directory.path("sample.mps");
        std::ofstream     ofs(MPS_PATH);
        ofs << "NAME          sample\n"
            << "ROWS\n"
            << " N  OBJ\n"
            << " G  C0\n"
            << "COLUMNS\n"
            << "    MARK0000  'MARKER'                 'INTORG'\n"
            << "    X0        OBJ       2\n"
            << "    X0        C0        1\n"
            << "    X1        OBJ       3\n"
            << "    X1        C0        1\n"
            << "    MARK0001  'MARKER'                 'INTEND'\n"
            << "RHS\n"
            << "    RHS1      C0        1\n"
            << "BOUNDS\n"
            << " BV BND1      X0\n"
            << " BV BND1      X1\n"
            << "ENDATA\n";
        ofs.close();

        model::IPModel model;
        model.read_mps(MPS_PATH);
        EXPECT_EQ("sample", model.name());
        option::Option option;
        option.output.verbose = option::verbose::Off;
        auto result           = model.solve(option);
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(2.0, result.solution.objective());
    }

    // OPB
    {
        const std::string OPB_PATH = working_directory.path("sample.opb");
        std::ofstream     ofs(OPB_PATH);
        ofs << "* #variable= 2 #constraint= 1\n"
            << "min: +2 x1 +3 x2 ;\n"
            << "+1 x1 +1 x2 >= 1 ;\n";
        ofs.close();

        model::IPModel model;
        model.read_opb(OPB_PATH);
        EXPECT_EQ("sample", model.name());
        option::Option option;
        option.output.verbose = option::verbose::Off;
        auto result           = model.solve(option);
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(2.0, result.solution.objective());
    }

    // WCNF
    {
        const std::string WCNF_PATH = working_directory.path("sample.wcnf");
        std::ofstream     ofs(WCNF_PATH);
        ofs << "h 1 2 0\n"
            << "2 -1 0\n"
            << "3 -2 0\n";
        ofs.close();

        model::IPModel model;
        model.read_wcnf(WCNF_PATH);
        EXPECT_EQ("sample", model.name());
        option::Option option;
        option.output.verbose = option::verbose::Off;
        auto result           = model.solve(option);
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(2.0, result.solution.objective());
    }

    // Unsupported extension
    {
        model::IPModel model;
        EXPECT_THROW(model.read_file(working_directory.path("sample.txt")),
                     std::runtime_error);
    }
}

/*****************************************************************************/
TEST(TestModel, duplicate_component_name_throws) {
    model::IPModel model;
    model.create_variable("x", 0, 1);
    EXPECT_THROW(model.create_variable("x", 0, 1), std::runtime_error);
    EXPECT_THROW(model.create_variables("x", 2), std::runtime_error);

    model.create_expression("e");
    EXPECT_THROW(model.create_expression("e"), std::runtime_error);
    EXPECT_THROW(model.create_expressions("e", 2), std::runtime_error);

    model.create_constraint("c");
    EXPECT_THROW(model.create_constraint("c"), std::runtime_error);
    EXPECT_THROW(model.create_constraints("c", 2), std::runtime_error);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/