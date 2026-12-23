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
TEST(TestSolutionArchive, initialize) {
    solution::SolutionArchive<int, double> archive(
        100, solution::SortMode::Ascending, "name", 10, 20);
    EXPECT_EQ(100, archive.max_size());
    EXPECT_EQ("name", archive.name());

    archive.initialize();

    EXPECT_EQ(0, archive.size());
    EXPECT_EQ(0, archive.max_size());
    EXPECT_EQ(solution::SortMode::Off, archive.sort_mode());
    EXPECT_TRUE(archive.solutions().empty());
    EXPECT_EQ("", archive.name());
    EXPECT_EQ(0, archive.number_of_variables());
    EXPECT_EQ(0, archive.number_of_constraints());
}

/*****************************************************************************/
TEST(TestSolutionArchive, setup) {
    {
        solution::SolutionArchive<int, double>  //
            archive(100, solution::SortMode::Ascending, "name", 10, 20);

        EXPECT_EQ(0, archive.size());
        EXPECT_EQ(100, archive.max_size());
        EXPECT_EQ(solution::SortMode::Ascending, archive.sort_mode());
        EXPECT_TRUE(archive.solutions().empty());
        EXPECT_EQ("name", archive.name());
        EXPECT_EQ(10, archive.number_of_variables());
        EXPECT_EQ(20, archive.number_of_constraints());
    }
    {
        solution::SolutionArchive<int, double>  //
            archive(200, solution::SortMode::Descending, "name", 10, 20);

        EXPECT_EQ(0, archive.size());
        EXPECT_EQ(200, archive.max_size());
        EXPECT_EQ(solution::SortMode::Descending, archive.sort_mode());
        EXPECT_TRUE(archive.solutions().empty());
        EXPECT_EQ("name", archive.name());
        EXPECT_EQ(10, archive.number_of_variables());
        EXPECT_EQ(20, archive.number_of_constraints());
    }
}

/*****************************************************************************/
TEST(TestSolutionArchive, push) {
    solution::SparseSolution<int, double> solution_0;
    solution_0.objective        = 10;
    solution_0.variables["x_0"] = 0;
    solution_0.variables["x_1"] = 0;
    solution_0.variables["x_2"] = 0;
    solution_0.variables["x_3"] = 0;

    solution::SparseSolution<int, double> solution_1;
    solution_1.objective        = 10;
    solution_1.variables["x_0"] = 0;
    solution_1.variables["x_1"] = 0;
    solution_1.variables["x_2"] = 0;
    solution_1.variables["x_3"] = 0;

    solution::SparseSolution<int, double> solution_2;
    solution_2.objective        = 5;
    solution_2.variables["x_0"] = 0;
    solution_2.variables["x_1"] = 0;
    solution_2.variables["x_2"] = 1;
    solution_2.variables["x_3"] = 1;

    solution::SparseSolution<int, double> solution_3;
    solution_3.objective        = 20;
    solution_3.variables["x_0"] = 1;
    solution_3.variables["x_1"] = 1;
    solution_3.variables["x_2"] = 1;
    solution_3.variables["x_3"] = 1;

    std::vector<solution::SparseSolution<int, double>> solutions = {
        solution_0, solution_1, solution_2, solution_3};

    {
        solution::SolutionArchive<int, double>  //
            archive(2, solution::SortMode::Ascending, "name", 10, 20);

        archive.push(solution_0);
        EXPECT_EQ(1, archive.size());

        archive.push(solution_1);
        EXPECT_EQ(1, archive.size());

        archive.push(solution_2);
        EXPECT_EQ(2, archive.size());

        archive.push(solution_3);
        EXPECT_EQ(2, archive.size());

        EXPECT_EQ(5, archive.solutions()[0].objective);
        EXPECT_EQ(10, archive.solutions()[1].objective);
    }
    {
        solution::SolutionArchive<int, double>  //
            archive(2, solution::SortMode::Descending, "name", 10, 20);

        archive.push(solutions);
        EXPECT_EQ(2, archive.size());
        EXPECT_EQ(20, archive.solutions()[0].objective);
        EXPECT_EQ(10, archive.solutions()[1].objective);
    }

    {
        solution::SolutionArchive<int, double>  //
            archive(2, solution::SortMode::Off, "name", 10, 20);

        archive.push(solution_0);
        EXPECT_EQ(1, archive.size());

        archive.push(solution_1);
        EXPECT_EQ(1, archive.size());

        archive.push(solution_2);
        EXPECT_EQ(2, archive.size());

        archive.push(solution_3);
        EXPECT_EQ(2, archive.size());

        EXPECT_EQ(5, archive.solutions()[0].objective);
        EXPECT_EQ(20, archive.solutions()[1].objective);
    }
}

/*****************************************************************************/
TEST(TestSolutionArchive, sort_mode) {
    solution::SolutionArchive<int, double> archive;
    archive.setup(5, solution::SortMode::Ascending, "model", 2, 1);
    EXPECT_EQ(solution::SortMode::Ascending, archive.sort_mode());

    archive.setup(5, solution::SortMode::Descending, "model", 2, 1);
    EXPECT_EQ(solution::SortMode::Descending, archive.sort_mode());
}

/*****************************************************************************/
TEST(TestSolutionArchive, has_feasible_solution) {
    solution::SolutionArchive<int, double> archive;
    archive.setup(5, solution::SortMode::Ascending, "model", 1, 1);
    EXPECT_FALSE(archive.has_feasible_solution());

    solution::SparseSolution<int, double> infeasible_solution;
    infeasible_solution.is_feasible    = false;
    infeasible_solution.objective      = 10.0;
    infeasible_solution.variables["x"] = 0;
    archive.push(infeasible_solution);
    EXPECT_FALSE(archive.has_feasible_solution());

    solution::SparseSolution<int, double> feasible_solution;
    feasible_solution.is_feasible    = true;
    feasible_solution.objective      = 20.0;
    feasible_solution.variables["x"] = 1;
    archive.push(feasible_solution);
    EXPECT_TRUE(archive.update_has_feasible_solution());
    EXPECT_TRUE(archive.has_feasible_solution());

    archive.remove_infeasible_solutions();
    EXPECT_EQ(1, archive.size());
    EXPECT_TRUE(archive.has_feasible_solution());
    EXPECT_DOUBLE_EQ(20.0, archive.solutions()[0].objective);

    // write_solutions_json writes archived solutions to JSON file
    {
        test_utility::ScopedWorkingDirectory working_directory;
        const std::string                    JSON_PATH =
            working_directory.path("archived_solutions.json");
        archive.write_solutions_json(JSON_PATH);
        std::ifstream input_stream(JSON_PATH);
        ASSERT_TRUE(input_stream.is_open());
        std::string content((std::istreambuf_iterator<char>(input_stream)),
                            std::istreambuf_iterator<char>());
        EXPECT_NE(std::string::npos, content.find("\"model\""));
        EXPECT_NE(std::string::npos, content.find("\"solutions\""));
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
