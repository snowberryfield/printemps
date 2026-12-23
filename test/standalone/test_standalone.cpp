/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <fstream>
#include <printemps.h>
#include "common/scoped_working_directory.h"

namespace {
using namespace printemps;

inline std::string find_test_file(const std::string& relative_path) {
    if (std::ifstream(relative_path).good()) {
        return relative_path;
    }
    const std::string FROM_BUILD = "./build/test/Release/" + relative_path;
    if (std::ifstream(FROM_BUILD).good()) {
        return FROM_BUILD;
    }
    const std::string FROM_ROOT = "test/" + relative_path;
    if (std::ifstream(FROM_ROOT).good()) {
        return FROM_ROOT;
    }
    return relative_path;
}

/*****************************************************************************/
TEST(TestStandalone, initialize) {
    const std::string MPS_FILE = find_test_file("dat/mps/test_00.mps");
    const char*       argv[] = {"printemps", "--accept-continuous", "-k", "50",
                                MPS_FILE.c_str()};
    standalone::Standalone standalone(5, argv);
    EXPECT_TRUE(standalone.should_run());
    EXPECT_EQ(0, standalone.exit_code());
    EXPECT_EQ(MPS_FILE, standalone.configuration().instance_file_name);
    EXPECT_EQ(MPS_FILE,
              standalone.argparser().configuration().instance_file_name);

    standalone.initialize();
    EXPECT_FALSE(standalone.should_run());
    EXPECT_EQ(0, standalone.exit_code());
    EXPECT_TRUE(standalone.configuration().instance_file_name.empty());
}

/*****************************************************************************/
TEST(TestStandalone, setup) {
    /// Option iteration and time limits without option file
    {
        const std::string MPS_FILE = find_test_file("dat/mps/test_00.mps");

        /**
         * Case 1: Neither iteration_max nor time_max is specified.
         * Both should remain default.
         */
        {
            const char*            argv[] = {"printemps", "--accept-continuous",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(3, argv);
            EXPECT_EQ(option::TabuSearchOption::DEFAULT_OUTER_ITERATION_MAX,
                      standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(option::GeneralOption::DEFAULT_TIME_MAX,
                             standalone.option().general.time_max);
        }

        /**
         * Case 2: Only iteration_max (-k) is specified.
         * iteration_max should be the specified value, and time_max should be
         * unlimited (-1).
         */
        {
            const char* argv[] = {"printemps", "--accept-continuous", "-k",
                                  "50", MPS_FILE.c_str()};
            standalone::Standalone standalone(5, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(-1.0, standalone.option().general.time_max);
        }

        /**
         * Case 3: Only time_max (-t) is specified.
         * iteration_max should be unlimited (-1), and time_max should be the
         * specified value.
         */
        {
            const char* argv[] = {"printemps", "--accept-continuous", "-t",
                                  "30.0", MPS_FILE.c_str()};
            standalone::Standalone standalone(5, argv);
            EXPECT_EQ(-1, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(30.0, standalone.option().general.time_max);
        }

        /**
         * Case 4: Both iteration_max (-k) and time_max (-t) are specified.
         * Both should be the specified values.
         */
        {
            const char* argv[] = {
                "printemps", "--accept-continuous", "-k", "50", "-t",
                "30.0",      MPS_FILE.c_str()};
            standalone::Standalone standalone(7, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(30.0, standalone.option().general.time_max);
        }
    }

    /// Option iteration and time limits with option file
    {
        const std::string MPS_FILE = find_test_file("dat/mps/test_00.mps");
        const std::string OPTION_FILE =
            find_test_file("dat/option/option_00.json");

        /**
         * Case 1: Option file is specified without -k or -t.
         * Values in the option file should be used.
         * In option_00.json: iteration_max = 1, time_max = 0.1
         */
        {
            const char* argv[] = {"printemps", "--accept-continuous", "-p",
                                  OPTION_FILE.c_str(), MPS_FILE.c_str()};
            standalone::Standalone standalone(5, argv);
            EXPECT_EQ(1, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(0.1, standalone.option().general.time_max);
        }

        /**
         * Case 2: Option file is specified with only -k.
         * iteration_max is overwritten, and time_max remains the value from
         * option file.
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_FILE.c_str(),
                                             "-k",
                                             "50",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(7, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(0.1, standalone.option().general.time_max);
        }

        /**
         * Case 3: Option file is specified with only -t.
         * time_max is overwritten, and iteration_max remains the value from
         * option file.
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_FILE.c_str(),
                                             "-t",
                                             "30.0",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(7, argv);
            EXPECT_EQ(1, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(30.0, standalone.option().general.time_max);
        }

        /**
         * Case 4: Option file is specified with both -k and -t.
         * Both should be overwritten.
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_FILE.c_str(),
                                             "-k",
                                             "50",
                                             "-t",
                                             "30.0",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(9, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(30.0, standalone.option().general.time_max);
        }
    }

    /// Option iteration and time limits with option file without limits
    {
        const std::string MPS_FILE = find_test_file("dat/mps/test_00.mps");
        const std::string OPTION_FILE =
            find_test_file("dat/option/option_01.json");

        /**
         * Case 1: Option file without limits is specified without -k or -t.
         * Both should remain default.
         */
        {
            const char* argv[] = {"printemps", "--accept-continuous", "-p",
                                  OPTION_FILE.c_str(), MPS_FILE.c_str()};
            standalone::Standalone standalone(5, argv);
            EXPECT_EQ(option::TabuSearchOption::DEFAULT_OUTER_ITERATION_MAX,
                      standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(option::GeneralOption::DEFAULT_TIME_MAX,
                             standalone.option().general.time_max);
        }

        /**
         * Case 2: Option file without limits is specified with only -k.
         * iteration_max should be the specified value, and time_max should be
         * unlimited (-1).
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_FILE.c_str(),
                                             "-k",
                                             "50",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(7, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(-1.0, standalone.option().general.time_max);
        }

        /**
         * Case 3: Option file without limits is specified with only -t.
         * iteration_max should be unlimited (-1), and time_max should be the
         * specified value.
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_FILE.c_str(),
                                             "-t",
                                             "30.0",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(7, argv);
            EXPECT_EQ(-1, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(30.0, standalone.option().general.time_max);
        }

        /**
         * Case 4: Option file without limits is specified with both -k and -t.
         * Both should be the specified values.
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_FILE.c_str(),
                                             "-k",
                                             "50",
                                             "-t",
                                             "30.0",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(9, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(30.0, standalone.option().general.time_max);
        }
    }

    /// Option iteration and time limits with partial general limits
    {
        const std::string MPS_FILE =
            std::filesystem::absolute(find_test_file("dat/mps/test_00.mps"))
                .string();
        test_utility::ScopedWorkingDirectory working_directory;
        const auto                           WRITE_FILE = [&working_directory](
                                    const std::string& a_NAME,
                                    const std::string& a_CONTENT) {
            const std::string PATH = working_directory.path(a_NAME);
            std::ofstream     output_file_stream(PATH);
            output_file_stream << a_CONTENT << std::endl;
            return PATH;
        };

        const std::string OPTION_ITERATION_FILE =
            WRITE_FILE("test_option_iteration_only.json",
                       "{\"tabu_search\": {\"outer_iteration_max\": 20}}");
        const std::string OPTION_TIME_FILE =
            WRITE_FILE("test_option_time_only.json",
                       "{\"general\": {\"time_max\": 15.0}}");

        /**
         * Option file with only iteration_max (20):
         * - Specifying only -t 30.0 keeps iteration_max from option file (20).
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_ITERATION_FILE.c_str(),
                                             "-t",
                                             "30.0",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(7, argv);
            EXPECT_EQ(20, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(30.0, standalone.option().general.time_max);
        }

        /**
         * Option file with only iteration_max (20):
         * - Specifying only -k 50 sets iteration_max to 50 and time_max to
         * unlimited (-1) because time_max is not in option file.
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_ITERATION_FILE.c_str(),
                                             "-k",
                                             "50",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(7, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(-1.0, standalone.option().general.time_max);
        }

        /**
         * Option file with only time_max (15.0):
         * - Specifying only -k 50 keeps time_max from option file (15.0).
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_TIME_FILE.c_str(),
                                             "-k",
                                             "50",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(7, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(15.0, standalone.option().general.time_max);
        }

        /**
         * Option file with only time_max (15.0):
         * - Specifying only -t 30.0 sets time_max to 30.0 and iteration_max to
         * unlimited (-1) because iteration_max is not in option file.
         */
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_TIME_FILE.c_str(),
                                             "-t",
                                             "30.0",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(7, argv);
            EXPECT_EQ(-1, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(30.0, standalone.option().general.time_max);
        }

        /**
         * Option file with only time_max (15.0) and without -k or -t:
         * - time_max uses the value from option file (15.0), and iteration_max
         * becomes unlimited (-1).
         */
        {
            const char* argv[] = {"printemps", "--accept-continuous", "-p",
                                  OPTION_TIME_FILE.c_str(), MPS_FILE.c_str()};
            standalone::Standalone standalone(5, argv);
            EXPECT_EQ(-1, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(15.0, standalone.option().general.time_max);
        }

        /**
         * Option file with only iteration_max (20) and without -k or -t:
         * - iteration_max uses the value from option file (20), and time_max
         * becomes unlimited (-1).
         */
        {
            const char* argv[] = {"printemps", "--accept-continuous", "-p",
                                  OPTION_ITERATION_FILE.c_str(),
                                  MPS_FILE.c_str()};
            standalone::Standalone standalone(5, argv);
            EXPECT_EQ(20, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(-1.0, standalone.option().general.time_max);
        }
    }

    /// Help version and no args
    {
        {
            const char*            argv[] = {"printemps"};
            standalone::Standalone standalone(1, argv);
            EXPECT_FALSE(standalone.should_run());
            EXPECT_EQ(1, standalone.exit_code());
            EXPECT_EQ(1, standalone.run());
        }
        {
            const char*            argv[] = {"printemps", "--help"};
            standalone::Standalone standalone(2, argv);
            EXPECT_FALSE(standalone.should_run());
            EXPECT_EQ(0, standalone.exit_code());
            EXPECT_EQ(0, standalone.run());
        }
        {
            const char*            argv[] = {"printemps", "--version"};
            standalone::Standalone standalone(2, argv);
            EXPECT_FALSE(standalone.should_run());
            EXPECT_EQ(0, standalone.exit_code());
            EXPECT_EQ(0, standalone.run());
        }
    }

    /// Normal solve execution via run()
    {
        const std::string      MPS_FILE = find_test_file("dat/mps/test_00.mps");
        const char*            argv[]   = {"printemps",
                                           "--accept-continuous",
                                           "--output.verbose=Off",
                                           "--general.time_max=2.0",
                                           "--tabu_search.outer_iteration_max=5",
                                           MPS_FILE.c_str()};
        standalone::Standalone standalone(6, argv);
        EXPECT_TRUE(standalone.should_run());
        EXPECT_EQ(0, standalone.run());
    }

    /// Direct option overrides
    {
        const std::string MPS_FILE = find_test_file("dat/mps/test_00.mps");
        const std::string OPTION_FILE =
            find_test_file("dat/option/option_00.json");

        // Direct overrides across multiple sections (double, int, int64_t,
        // bool, enum)
        {
            const char* argv[] = {
                "printemps",
                "--accept-continuous",
                "--general.time_max",
                "42.5",
                "--tabu_search.inner_iteration_max=300",
                "--neighborhood.is_enabled_two_flip_move",
                "true",
                "--output.verbose=Minimal",
                "--evaluation_cache.max_edge_count=2000000",
                "--general.algorithm_sequence=CDCL,LocalSearch,TabuSearch",
                MPS_FILE.c_str()};
            standalone::Standalone standalone(11, argv);
            EXPECT_DOUBLE_EQ(42.5, standalone.option().general.time_max);
            EXPECT_EQ(-1, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_EQ(300, standalone.option().tabu_search.inner_iteration_max);
            EXPECT_TRUE(
                standalone.option().neighborhood.is_enabled_two_flip_move);
            EXPECT_EQ(option::verbose::Minimal,
                      standalone.option().output.verbose);
            EXPECT_EQ(2000000,
                      standalone.option().evaluation_cache.max_edge_count);
            ASSERT_EQ(3u,
                      standalone.option().general.algorithm_sequence.size());
            EXPECT_EQ(option::algorithm_type::AlgorithmType::CDCL,
                      standalone.option().general.algorithm_sequence[0]);
            EXPECT_EQ(option::algorithm_type::AlgorithmType::LocalSearch,
                      standalone.option().general.algorithm_sequence[1]);
            EXPECT_EQ(option::algorithm_type::AlgorithmType::TabuSearch,
                      standalone.option().general.algorithm_sequence[2]);
        }

        // Override on top of -p option file (option_00.json has
        // iteration_max=1, time_max=0.1)
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_FILE.c_str(),
                                             "--general.time_max=99.0",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(6, argv);
            EXPECT_EQ(1, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(99.0, standalone.option().general.time_max);
        }

        // Precedence: option file (-p) < --<section>.<key> < shortcut flags
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "-p",
                                             OPTION_FILE.c_str(),
                                             "--general.time_max=99.0",
                                             "--tabu_search.outer_iteration_max=200",
                                             "--general.seed=10",
                                             "--output.verbose=Full",
                                             "-t",
                                             "12.5",
                                             "-k",
                                             "75",
                                             "-r",
                                             "20",
                                             "-v",
                                             "Minimal",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(17, argv);
            EXPECT_DOUBLE_EQ(12.5, standalone.option().general.time_max);
            EXPECT_EQ(75, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_EQ(20, standalone.option().general.seed);
            EXPECT_EQ(option::verbose::Minimal,
                      standalone.option().output.verbose);
        }

        // Direct --general.iteration_max / --general.time_max preserved when
        // only the complementary shortcut flag (-t / -k) is specified
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "--tabu_search.outer_iteration_max=50",
                                             "-t",
                                             "10.0",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(6, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(10.0, standalone.option().general.time_max);
        }
        {
            const char*            argv[] = {"printemps",
                                             "--accept-continuous",
                                             "--general.time_max=20.0",
                                             "-k",
                                             "50",
                                             MPS_FILE.c_str()};
            standalone::Standalone standalone(6, argv);
            EXPECT_EQ(50, standalone.option().tabu_search.outer_iteration_max);
            EXPECT_DOUBLE_EQ(20.0, standalone.option().general.time_max);
        }

        // Invalid enum value in override throws runtime_error with details
        {
            const char* argv[] = {"printemps", "--accept-continuous",
                                  "--output.verbose=NotALevel",
                                  MPS_FILE.c_str()};
            try {
                standalone::Standalone standalone(4, argv);
                FAIL() << "Expected std::runtime_error";
            } catch (const std::runtime_error& e) {
                const std::string MESSAGE(e.what());
                EXPECT_NE(MESSAGE.find("NotALevel"), std::string::npos);
                EXPECT_NE(MESSAGE.find("verbose"), std::string::npos);
                EXPECT_NE(MESSAGE.find("Minimal"), std::string::npos);
            }
        }
    }

    /// Lp file loading
    {
        test_utility::ScopedWorkingDirectory working_directory;
        const std::string                    LP_FILE =
            working_directory.path("test_standalone_sample.lp");
        {
            std::ofstream output_file_stream(LP_FILE);
            output_file_stream << "Maximize\n"
                               << " obj: 2 x1 + 3 x2\n"
                               << "Subject To\n"
                               << " c1: x1 + x2 <= 1\n"
                               << "Binaries\n"
                               << " x1 x2\n"
                               << "End\n";
        }

        const char*            argv[] = {"printemps", "-k",  "10",
                                         "-v",        "Off", LP_FILE.c_str()};
        standalone::Standalone standalone(6, argv);
        EXPECT_TRUE(standalone.should_run());
        EXPECT_EQ(0, standalone.exit_code());
        EXPECT_EQ(LP_FILE, standalone.configuration().instance_file_name);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
