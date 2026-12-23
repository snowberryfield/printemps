/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>
#include <fstream>
#include <memory>
#include "common/scoped_working_directory.h"

namespace {
using namespace printemps;
using namespace printemps::solver::tabu_search::controller;

/*****************************************************************************/
class TestTabuSearchControllerLogger : public ::testing::Test {
   protected:
    std::unique_ptr<test_utility::ScopedWorkingDirectory> m_working_directory;
    std::string                                           m_log_file_path;

    virtual void SetUp(void) {
        m_working_directory =
            std::make_unique<test_utility::ScopedWorkingDirectory>();
        m_log_file_path = m_working_directory->path("tabu_search_logger.log");
    }
    virtual void TearDown(void) {
        m_working_directory.reset();
    }
};

/*****************************************************************************/
TEST_F(TestTabuSearchControllerLogger, constructor) {
    component::Logger<int, double> logger;
    EXPECT_THROW(logger.write_log(), std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerLogger, initialize) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.minimize(2 * x(0) + 3 * x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    solver::GlobalState<int, double> global_state;
    global_state.model_ptr = &model;
    global_state.memory.setup(&model);
    solution::SparseSolution<int, double> initial_solution;
    utility::TimeKeeper                   time_keeper;
    TabuSearchController<int, double>     controller(
        &model, &global_state, initial_solution, time_keeper, std::nullopt,
        [](solver::GlobalState<int, double>*) {}, option);
    TabuSearchControllerState<int, double> state;

    component::Logger<int, double> logger;
    logger.setup(m_log_file_path, &controller, &state);
    EXPECT_NO_THROW(logger.write_log());

    // initialize() closes the file stream and resets pointers
    logger.initialize();
    EXPECT_THROW(logger.write_log(), std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerLogger, setup) {
    model::IPModel model;
    model.set_name("logger_test_model");
    auto& x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.minimize(2 * x(0) + 3 * x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    solver::GlobalState<int, double> global_state;
    global_state.model_ptr = &model;
    global_state.memory.setup(&model);
    solution::SparseSolution<int, double> initial_solution;
    utility::TimeKeeper                   time_keeper;
    TabuSearchController<int, double>     controller(
        &model, &global_state, initial_solution, time_keeper, std::nullopt,
        [](solver::GlobalState<int, double>*) {}, option);
    TabuSearchControllerState<int, double> state;

    {
        component::Logger<int, double> logger;
        logger.setup(m_log_file_path, &controller, &state);
        logger.write_instance_info();
        logger.write_header();
        logger.write_log();
        logger.initialize();
    }

    std::ifstream input_file_stream(m_log_file_path);
    ASSERT_TRUE(input_file_stream.is_open());
    std::string content((std::istreambuf_iterator<char>(input_file_stream)),
                        std::istreambuf_iterator<char>());
    EXPECT_NE(std::string::npos,
              content.find("#instance_name: logger_test_model"));
    EXPECT_NE(std::string::npos,
              content.find("#iteration cumulative_iteration "
                           "tabu_search_run_count "
                           "has_other_solver_since_last_tabu_search "
                           "elapsed_time"));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
