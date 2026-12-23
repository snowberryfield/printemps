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
/// Covers: constructor, initialize(), setup(), print_table_header(),
/// print_table_initial(), print_table_body(), print_table_footer(),
/// print_conflict_constraints_summary()
TEST(TestCDCLCoreLogger, setup) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);
    const auto STATIC_MODEL = CDCLStaticModelBuilder::build(&instance);
    CDCLCoreStateManager state_manager(&STATIC_MODEL, option);

    CDCLCoreLogger logger;
    logger.setup(&STATIC_MODEL, &state_manager, &option);

    // Silent paths produce no stdout
    {
        testing::internal::CaptureStdout();
        logger.print_table_header(false);
        logger.print_table_initial(false);
        logger.print_table_body(CDCLIterationEventType::None, false);
        logger.print_table_footer(false);
        logger.print_conflict_constraints_summary();
        EXPECT_TRUE(testing::internal::GetCapturedStdout().empty());
    }

    // Enabled paths emit formatted table and event markers
    {
        testing::internal::CaptureStdout();
        logger.print_table_header(true);
        logger.print_table_initial(true);
        logger.print_table_body(CDCLIterationEventType::Restart, true);
        logger.print_table_body(CDCLIterationEventType::Backjump, true);
        logger.print_table_footer(true);
        const std::string OUTPUT = testing::internal::GetCapturedStdout();
        EXPECT_NE(std::string::npos, OUTPUT.find("Iteration| Level"));
        EXPECT_NE(std::string::npos, OUTPUT.find("r|"));
        EXPECT_NE(std::string::npos, OUTPUT.find("b|"));
        EXPECT_NE(std::string::npos,
                  OUTPUT.find("Search was restarted from decision level 0."));
    }

    // Conflict summary prints when conflicts exist and verbose >= Outer
    {
        option.output.verbose = option::verbose::Outer;
        state_manager.increment_number_of_conflicts();
        state_manager.record_conflict_constraint(
            CDCLConstraintReference{CDCLConstraintType::CLAUSE, 0});
        testing::internal::CaptureStdout();
        logger.print_conflict_constraints_summary();
        const std::string OUTPUT = testing::internal::GetCapturedStdout();
        EXPECT_NE(std::string::npos, OUTPUT.find("CDCL conflict constraints:"));
        EXPECT_NE(std::string::npos, OUTPUT.find("Unique=1"));
    }

    // After initialize(), pointers are cleared and calls safely emit nothing
    logger.initialize();
    testing::internal::CaptureStdout();
    logger.print_table_body(CDCLIterationEventType::None, true);
    logger.print_conflict_constraints_summary();
    EXPECT_TRUE(testing::internal::GetCapturedStdout().empty());
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
