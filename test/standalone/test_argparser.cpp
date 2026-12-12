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
TEST(TestArgParser, constructor) {
    standalone::ArgParser argparser;
    const auto           &CONFIGURATION = argparser.configuration();

    EXPECT_TRUE(CONFIGURATION.instance_file_name.empty());
    EXPECT_TRUE(CONFIGURATION.option_file_name.empty());
    EXPECT_TRUE(CONFIGURATION.initial_solution_file_name.empty());
    EXPECT_TRUE(CONFIGURATION.mutable_variable_file_name.empty());
    EXPECT_TRUE(CONFIGURATION.fixed_variable_file_name.empty());
    EXPECT_TRUE(CONFIGURATION.selection_constraint_file_name.empty());
    EXPECT_TRUE(CONFIGURATION.flippable_variable_pair_file_name.empty());

    EXPECT_EQ(
        standalone::StandaloneConfiguration::DEFAULT_MINIMUM_COMMON_ELEMENT,
        CONFIGURATION.minimum_common_element);
    EXPECT_EQ(standalone::StandaloneConfiguration::
                  DEFAULT_ACCEPT_CONTINUOUS_VARIABLES,
              CONFIGURATION.accept_continuous_variables);
    EXPECT_EQ(standalone::StandaloneConfiguration::
                  DEFAULT_EXTRACT_FLIPPABLE_VARIABLE_PAIRS,
              CONFIGURATION.extract_flippable_variable_pairs);
    EXPECT_EQ(standalone::StandaloneConfiguration::
                  DEFAULT_INCLUDE_INSTANCE_LOADING_TIME,
              CONFIGURATION.include_instance_loading_time);
    EXPECT_EQ(standalone::StandaloneConfiguration::DEFAULT_EXPORT_JSON_INSTANCE,
              CONFIGURATION.export_json_instance);
    EXPECT_EQ(standalone::StandaloneConfiguration::DEFAULT_IS_ENABLED_PROFILE,
              CONFIGURATION.is_enabled_profile);

    EXPECT_FALSE(CONFIGURATION.explicit_is_minimization.has_value());
    EXPECT_FALSE(CONFIGURATION.iteration_max.has_value());
    EXPECT_FALSE(CONFIGURATION.time_max.has_value());
    EXPECT_FALSE(CONFIGURATION.verbose.has_value());
    EXPECT_FALSE(CONFIGURATION.number_of_threads.has_value());
    EXPECT_FALSE(CONFIGURATION.seed.has_value());
    EXPECT_TRUE(CONFIGURATION.option_overrides.empty());
}

/*****************************************************************************/
TEST(TestArgParser, initialize) {
    standalone::ArgParser argparser;
    const char *argv[] = {"printemps", "-p",        "option.json", "-k",
                          "10",        "-t",        "5.5",         "-r",
                          "42",        "--profile", "a.mps"};
    EXPECT_EQ(standalone::ArgParser::ParseStatus::Success,
              argparser.parse(11, argv));

    argparser.initialize();
    const auto &CONFIGURATION = argparser.configuration();

    EXPECT_TRUE(CONFIGURATION.instance_file_name.empty());
    EXPECT_TRUE(CONFIGURATION.option_file_name.empty());
    EXPECT_FALSE(CONFIGURATION.iteration_max.has_value());
    EXPECT_FALSE(CONFIGURATION.time_max.has_value());
    EXPECT_FALSE(CONFIGURATION.seed.has_value());
    EXPECT_FALSE(CONFIGURATION.is_enabled_profile);
    EXPECT_TRUE(CONFIGURATION.option_overrides.empty());
}

/*****************************************************************************/
TEST(TestArgParser, set_program_name) {
    standalone::ArgParser argparser;
    argparser.set_program_name("custom_printemps");
    EXPECT_NE(std::string::npos,
              argparser.format_usage().find(
                  "Usage: custom_printemps [OPTIONS] instance_file"));
}

/*****************************************************************************/
TEST(TestArgParser, parse) {
    // Standard options
    {
        standalone::ArgParser argparser;
        const char           *argv[] = {"printemps", "test.mps"};
        EXPECT_EQ(standalone::ArgParser::ParseStatus::Success,
                  argparser.parse(2, argv));
        EXPECT_EQ("test.mps", argparser.configuration().instance_file_name);
    }

    {
        standalone::ArgParser argparser;
        const char *argv[] = {"printemps", "-p", "option.json", "test.mps"};
        argparser.parse(4, argv);
        EXPECT_EQ("option.json", argparser.configuration().option_file_name);
    }

    {
        standalone::ArgParser argparser;
        const char *argv[] = {"printemps", "-i", "initial.sol", "test.mps"};
        argparser.parse(4, argv);
        EXPECT_EQ("initial.sol",
                  argparser.configuration().initial_solution_file_name);
    }

    {
        standalone::ArgParser argparser;
        const char *argv[] = {"printemps", "-m", "mutable.txt", "test.mps"};
        argparser.parse(4, argv);
        EXPECT_EQ("mutable.txt",
                  argparser.configuration().mutable_variable_file_name);
    }

    {
        standalone::ArgParser argparser;
        const char *argv[] = {"printemps", "-f", "fixed.txt", "test.mps"};
        argparser.parse(4, argv);
        EXPECT_EQ("fixed.txt",
                  argparser.configuration().fixed_variable_file_name);
    }

    {
        standalone::ArgParser argparser;
        const char *argv[] = {"printemps", "-s", "selection.txt", "test.mps"};
        argparser.parse(4, argv);
        EXPECT_EQ("selection.txt",
                  argparser.configuration().selection_constraint_file_name);
    }

    {
        standalone::ArgParser argparser;
        const char *argv[] = {"printemps", "-x", "flip.txt", "test.mps"};
        argparser.parse(4, argv);
        EXPECT_EQ("flip.txt",
                  argparser.configuration().flippable_variable_pair_file_name);
    }

    {
        standalone::ArgParser argparser;
        const char           *argv[] = {"printemps", "-c", "10", "test.mps"};
        argparser.parse(4, argv);
        EXPECT_EQ(10, argparser.configuration().minimum_common_element);
    }

    {
        standalone::ArgParser argparser;
        const char           *argv[] = {"printemps", "-k", "10", "test.mps"};
        argparser.parse(4, argv);
        ASSERT_TRUE(argparser.configuration().iteration_max.has_value());
        EXPECT_EQ(10, *argparser.configuration().iteration_max);
    }

    {
        standalone::ArgParser argparser;
        const char           *argv[] = {"printemps", "-t", "10.5", "test.mps"};
        argparser.parse(4, argv);
        ASSERT_TRUE(argparser.configuration().time_max.has_value());
        EXPECT_DOUBLE_EQ(10.5, *argparser.configuration().time_max);
    }

    {
        standalone::ArgParser argparser;
        const char           *argv[] = {"printemps", "-j", "8", "test.mps"};
        argparser.parse(4, argv);
        ASSERT_TRUE(argparser.configuration().number_of_threads.has_value());
        EXPECT_EQ(8, *argparser.configuration().number_of_threads);
    }

    {
        standalone::ArgParser argparser;
        const char           *argv[] = {"printemps", "-j", "-1", "test.mps"};
        argparser.parse(4, argv);
        ASSERT_TRUE(argparser.configuration().number_of_threads.has_value());
        EXPECT_EQ(-1, *argparser.configuration().number_of_threads);
    }

    {
        standalone::ArgParser argparser;
        EXPECT_THROW(argparser.parse({"printemps", "-j", "0", "test.mps"}),
                     std::runtime_error);
        EXPECT_THROW(argparser.parse({"printemps", "-j", "-2", "test.mps"}),
                     std::runtime_error);
        EXPECT_THROW(argparser.parse({"printemps", "-c", "0", "test.mps"}),
                     std::runtime_error);
        EXPECT_THROW(argparser.parse({"printemps", "-t", "nan", "test.mps"}),
                     std::runtime_error);
    }

    {
        standalone::ArgParser argparser;
        const char           *argv[] = {"printemps", "-r", "12345", "test.mps"};
        argparser.parse(4, argv);
        ASSERT_TRUE(argparser.configuration().seed.has_value());
        EXPECT_EQ(12345, *argparser.configuration().seed);
    }

    // Verbose levels
    {
        const std::vector<std::pair<std::string, option::verbose::Verbose>>
            CASES = {
                {"Off", option::verbose::Off},
                {"Warning", option::verbose::Warning},
                {"Minimal", option::verbose::Minimal},
                {"Outer", option::verbose::Outer},
                {"Inner", option::verbose::Inner},
                {"Full", option::verbose::Full},
                {"Debug", option::verbose::Debug},
            };

        for (const auto &test_case : CASES) {
            standalone::ArgParser argparser;
            argparser.parse({"printemps", "-v", test_case.first, "test.mps"});
            ASSERT_TRUE(argparser.configuration().verbose.has_value());
            EXPECT_EQ(test_case.second, *argparser.configuration().verbose);
        }
    }

    // Flags and aliases
    {
        standalone::ArgParser argparser;
        argparser.parse({"printemps", "--accept-continuous", "test.mps"});
        EXPECT_TRUE(argparser.configuration().accept_continuous_variables);
    }

    {
        standalone::ArgParser argparser;
        argparser.parse(
            {"printemps", "--extract-flippable-variable-pairs", "test.mps"});
        EXPECT_TRUE(argparser.configuration().extract_flippable_variable_pairs);
    }

    {
        standalone::ArgParser argparser;
        argparser.parse(
            {"printemps", "--include-instance-loading-time", "test.mps"});
        EXPECT_TRUE(argparser.configuration().include_instance_loading_time);
    }

    {
        standalone::ArgParser argparser;
        argparser.parse({"printemps", "--export-json-instance", "test.mps"});
        EXPECT_TRUE(argparser.configuration().export_json_instance);
    }

    {
        standalone::ArgParser argparser;
        argparser.parse({"printemps", "--profile", "test.mps"});
        EXPECT_TRUE(argparser.configuration().is_enabled_profile);
    }

    for (const auto &flag :
         std::vector<std::string>{"--minimization", "--minimize", "--min"}) {
        standalone::ArgParser argparser;
        argparser.parse({"printemps", flag, "test.mps"});
        ASSERT_TRUE(
            argparser.configuration().explicit_is_minimization.has_value());
        EXPECT_TRUE(*argparser.configuration().explicit_is_minimization);
    }

    for (const auto &flag :
         std::vector<std::string>{"--maximization", "--maximize", "--max"}) {
        standalone::ArgParser argparser;
        argparser.parse({"printemps", flag, "test.mps"});
        ASSERT_TRUE(
            argparser.configuration().explicit_is_minimization.has_value());
        EXPECT_FALSE(*argparser.configuration().explicit_is_minimization);
    }

    // Direct option overrides (--<section>.<key>)
    {
        standalone::ArgParser argparser;
        const auto            STATUS =
            argparser.parse({"printemps", "--general.time_max", "45.5",
                             "--tabu_search.outer_iteration_max=200",
                             "--neighborhood.is_enabled_two_flip_move", "true",
                             "--output.verbose=Minimal",
                             "--evaluation_cache.max_edge_count=5000000000",
                             "--general.algorithm_sequence=CDCL,TabuSearch",
                             "--pdlp.target", "All", "test.mps"});

        EXPECT_EQ(standalone::ArgParser::ParseStatus::Success, STATUS);
        const auto &OVERRIDES = argparser.configuration().option_overrides;
        ASSERT_EQ(7u, OVERRIDES.size());

        EXPECT_EQ("pdlp", OVERRIDES[6].section);
        EXPECT_EQ("target", OVERRIDES[6].key);
        EXPECT_EQ("All", std::any_cast<std::string>(OVERRIDES[6].typed_value));

        EXPECT_EQ("general", OVERRIDES[0].section);
        EXPECT_EQ("time_max", OVERRIDES[0].key);
        EXPECT_DOUBLE_EQ(45.5, std::any_cast<double>(OVERRIDES[0].typed_value));

        EXPECT_EQ("tabu_search", OVERRIDES[1].section);
        EXPECT_EQ("outer_iteration_max", OVERRIDES[1].key);
        EXPECT_EQ(200, std::any_cast<int>(OVERRIDES[1].typed_value));

        EXPECT_EQ("neighborhood", OVERRIDES[2].section);
        EXPECT_EQ("is_enabled_two_flip_move", OVERRIDES[2].key);
        EXPECT_TRUE(std::any_cast<bool>(OVERRIDES[2].typed_value));

        EXPECT_EQ("output", OVERRIDES[3].section);
        EXPECT_EQ("verbose", OVERRIDES[3].key);
        EXPECT_EQ("Minimal",
                  std::any_cast<std::string>(OVERRIDES[3].typed_value));

        EXPECT_EQ("evaluation_cache", OVERRIDES[4].section);
        EXPECT_EQ("max_edge_count", OVERRIDES[4].key);
        EXPECT_EQ(5000000000LL,
                  std::any_cast<int64_t>(OVERRIDES[4].typed_value));

        EXPECT_EQ("general", OVERRIDES[5].section);
        EXPECT_EQ("algorithm_sequence", OVERRIDES[5].key);
        const auto PARSED_SEQUENCE =
            std::any_cast<utility::json::JsonArray>(OVERRIDES[5].typed_value);
        ASSERT_EQ(2u, PARSED_SEQUENCE.body.size());
        EXPECT_EQ("CDCL", PARSED_SEQUENCE.get<std::string>(0));
        EXPECT_EQ("TabuSearch", PARSED_SEQUENCE.get<std::string>(1));
    }

    // Validation errors
    {
        standalone::ArgParser argparser;
        EXPECT_THROW(argparser.parse({"printemps", "-k", "10"}),
                     std::runtime_error);
        EXPECT_THROW(argparser.parse({"printemps", "-m", "mutable.txt", "-f",
                                      "fixed.txt", "test.mps"}),
                     std::runtime_error);
        EXPECT_THROW(
            argparser.parse({"printemps", "--min", "--max", "test.mps"}),
            std::runtime_error);
        EXPECT_THROW(argparser.parse({"printemps", "--unknown", "test.mps"}),
                     std::runtime_error);
        EXPECT_THROW(argparser.parse({"printemps", "test.mps", "-p"}),
                     std::runtime_error);
        EXPECT_THROW(
            argparser.parse({"printemps", "-v", "Invalid", "test.mps"}),
            std::runtime_error);
        EXPECT_THROW(argparser.parse(
                         {"printemps", "--nonexistent.foo", "1", "test.mps"}),
                     std::runtime_error);
        EXPECT_THROW(argparser.parse({"printemps", "--general.nonexistent", "1",
                                      "test.mps"}),
                     std::runtime_error);
        EXPECT_THROW(argparser.parse({"printemps", "--general.time_max", "abc",
                                      "test.mps"}),
                     std::runtime_error);
        EXPECT_THROW(argparser.parse({"printemps",
                                      "--neighborhood.is_enabled_two_flip_move",
                                      "maybe", "test.mps"}),
                     std::runtime_error);
        EXPECT_THROW(
            argparser.parse({"printemps", "-r", "not_a_seed", "test.mps"}),
            std::runtime_error);
    }
}

/*****************************************************************************/
TEST(TestArgParser, format_usage) {
    standalone::ArgParser argparser;
    EXPECT_EQ(standalone::ArgParser::ParseStatus::HelpRequested,
              argparser.parse({"./printemps", "-h"}));
    EXPECT_EQ(standalone::ArgParser::ParseStatus::HelpRequested,
              argparser.parse({"./printemps", "--help"}));

    const std::string USAGE = argparser.format_usage();
    EXPECT_NE(std::string::npos,
              USAGE.find("Usage: printemps [OPTIONS] instance_file"));
    EXPECT_NE(std::string::npos, USAGE.find("Arguments:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("Input / Output:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("Solver:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("Model / Preprocessing:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("Option Overrides:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("Precedence"));
    EXPECT_NE(std::string::npos, USAGE.find("General:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("--profile"));
    EXPECT_NE(std::string::npos, USAGE.find("-h, --help"));
    EXPECT_NE(std::string::npos, USAGE.find("--version"));
    EXPECT_EQ(std::string::npos, USAGE.find("VERVOSE"));

    std::istringstream input_stream(USAGE);
    std::string        line;
    while (std::getline(input_stream, line)) {
        EXPECT_LE(line.size(), 80u) << "Line exceeded 80 chars: " << line;
    }
}

/*****************************************************************************/
TEST(TestArgParser, print_usage) {
    standalone::ArgParser argparser;
    argparser.set_program_name("printemps");
    std::ostringstream output_stream;
    argparser.print_usage(output_stream);
    EXPECT_EQ(argparser.format_usage(), output_stream.str());
}

/*****************************************************************************/
TEST(TestArgParser, format_version) {
    standalone::ArgParser argparser;
    EXPECT_EQ(standalone::ArgParser::ParseStatus::VersionRequested,
              argparser.parse({"./printemps", "--version"}));
    EXPECT_NE(std::string::npos,
              argparser.format_version().find(constant::VERSION));
}

/*****************************************************************************/
TEST(TestArgParser, print_version) {
    standalone::ArgParser argparser;
    std::ostringstream    output_stream;
    argparser.print_version(output_stream);
    EXPECT_EQ(argparser.format_version() + "\n", output_stream.str());
}

/*****************************************************************************/
TEST(TestArgParser, configuration) {
    /// This test is covered by constructor() and parse().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
