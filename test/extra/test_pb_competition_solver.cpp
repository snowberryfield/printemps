/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>
#include "extra/pb_competition/pb_competition_solver.h"

namespace {
using namespace printemps;
namespace pbc = printemps::extra::pb_competition;

/*****************************************************************************/
/*****************************************************************************/
TEST(TestPBCompetitionSolver, supported_pure_opb_intsize_53) {
    const char              *argv[] = {"pb_competition_solver",
                                       "./dat/pb/test_pbc_supported_pure.opb"};
    pbc::PBCompetitionSolver app;
    app.setup(2, argv);
    testing::internal::CaptureStdout();
    app.solve();
    const std::string OUTPUT = testing::internal::GetCapturedStdout();
    EXPECT_EQ(std::string::npos, OUTPUT.find("s UNSUPPORTED"));
    EXPECT_TRUE(OUTPUT.find("s SATISFIABLE") != std::string::npos ||
                OUTPUT.find("s OPTIMUM FOUND") != std::string::npos);
    EXPECT_NE(std::string::npos, OUTPUT.find("v "));
}

/*****************************************************************************/
TEST(TestPBCompetitionSolver, supported_wbo_intsize_52) {
    const char              *argv[] = {"pb_competition_solver",
                                       "./dat/pb/test_pbc_supported_wbo.wbo"};
    pbc::PBCompetitionSolver app;
    app.setup(2, argv);
    testing::internal::CaptureStdout();
    app.solve();
    const std::string OUTPUT = testing::internal::GetCapturedStdout();
    EXPECT_EQ(std::string::npos, OUTPUT.find("s UNSUPPORTED"));
    EXPECT_TRUE(OUTPUT.find("s SATISFIABLE") != std::string::npos ||
                OUTPUT.find("s OPTIMUM FOUND") != std::string::npos);
    EXPECT_NE(std::string::npos, OUTPUT.find("v "));
}

/*****************************************************************************/
TEST(TestPBCompetitionSolver, supported_wbo_border) {
    const char              *argv[] = {"pb_competition_solver",
                                       "./dat/pb/test_pbc_supported_wbo_border.wbo"};
    pbc::PBCompetitionSolver app;
    app.setup(2, argv);
    testing::internal::CaptureStdout();
    app.solve();
    const std::string OUTPUT = testing::internal::GetCapturedStdout();
    EXPECT_EQ(std::string::npos, OUTPUT.find("s UNSUPPORTED"));
    EXPECT_TRUE(OUTPUT.find("s SATISFIABLE") != std::string::npos ||
                OUTPUT.find("s OPTIMUM FOUND") != std::string::npos);
    EXPECT_NE(std::string::npos, OUTPUT.find("v "));
}

/*****************************************************************************/
TEST(TestPBCompetitionSolver, unsupported_pure_opb_intsize_54) {
    EXPECT_EXIT(([]() {
                    std::cout.rdbuf(std::cerr.rdbuf());
                    const char *argv[] = {
                        "pb_competition_solver",
                        "./dat/pb/test_pbc_unsupported_pure.opb"};
                    pbc::PBCompetitionSolver app;
                    app.setup(2, argv);
                    app.solve();
                }()),
                ::testing::ExitedWithCode(0), "s UNSUPPORTED");
}

/*****************************************************************************/
TEST(TestPBCompetitionSolver, unsupported_wbo_intsize_53) {
    EXPECT_EXIT(([]() {
                    std::cout.rdbuf(std::cerr.rdbuf());
                    const char *argv[] = {
                        "pb_competition_solver",
                        "./dat/pb/test_pbc_unsupported_wbo_intsize.wbo"};
                    pbc::PBCompetitionSolver app;
                    app.setup(2, argv);
                    app.solve();
                }()),
                ::testing::ExitedWithCode(0), "s UNSUPPORTED");
}

/*****************************************************************************/
TEST(TestPBCompetitionSolver, unsupported_wbo_sumcost) {
    EXPECT_EXIT(([]() {
                    std::cout.rdbuf(std::cerr.rdbuf());
                    const char *argv[] = {
                        "pb_competition_solver",
                        "./dat/pb/test_pbc_unsupported_wbo_sumcost.wbo"};
                    pbc::PBCompetitionSolver app;
                    app.setup(2, argv);
                    app.solve();
                }()),
                ::testing::ExitedWithCode(0), "s UNSUPPORTED");
}

/*****************************************************************************/
TEST(TestPBCompetitionSolver, argparser_validation) {
    {
        pbc::PBCompetitionSolverArgparser argparser;
        const char                       *argv[] = {"pb_competition_solver",
                                                    "-j",
                                                    "-1",
                                                    "-k",
                                                    "-1",
                                                    "-t",
                                                    "-1",
                                                    "test.opb"};
        EXPECT_EQ(pbc::PBCompetitionSolverArgparser::ParseStatus::Success,
                  argparser.parse(8, argv));
        EXPECT_EQ(-1, argparser.number_of_threads);
        EXPECT_TRUE(argparser.is_specified_number_of_threads);
        EXPECT_EQ(-1, argparser.iteration_max);
        EXPECT_DOUBLE_EQ(-1.0, argparser.time_max);
        EXPECT_EQ("test.opb", argparser.pb_file_name);
    }

    {
        pbc::PBCompetitionSolverArgparser argparser;
        const char *argv_zero[] = {"pb_competition_solver", "-j", "0",
                                   "test.opb"};
        EXPECT_THROW(argparser.parse(4, argv_zero), std::runtime_error);

        const char *argv_negative_two[] = {"pb_competition_solver", "-j", "-2",
                                           "test.opb"};
        EXPECT_THROW(argparser.parse(4, argv_negative_two), std::runtime_error);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
