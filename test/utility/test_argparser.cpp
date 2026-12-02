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
class TestUtilityArgParser : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestUtilityArgParser, constructor) {
    utility::ArgParser parser("mytool", "1.2.3", "MyTool 1.2.3");
    EXPECT_EQ("mytool", parser.program_name());
    EXPECT_EQ("MyTool 1.2.3", parser.format_version());
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, initialize) {
    utility::ArgParser parser("mytool", "1.2.3", "MyTool 1.2.3");
    parser.initialize();
    EXPECT_EQ("program", parser.program_name());
    EXPECT_EQ("program", parser.format_version());
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, parse_integer) {
    EXPECT_EQ(42, utility::ArgParser::parse_integer("42", "-n"));
    EXPECT_EQ(-1, utility::ArgParser::parse_integer("-1", "-n"));
    EXPECT_THROW(utility::ArgParser::parse_integer("12abc", "-n"),
                 std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, parse_integer64) {
    EXPECT_EQ(10000000000LL,
              utility::ArgParser::parse_integer64("10000000000", "-n"));
    EXPECT_THROW(utility::ArgParser::parse_integer64("invalid", "-n"),
                 std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, parse_double) {
    EXPECT_DOUBLE_EQ(2.5, utility::ArgParser::parse_double("2.5", "-t"));
    EXPECT_DOUBLE_EQ(-1.0, utility::ArgParser::parse_double("-1.0", "-t"));
    EXPECT_THROW(utility::ArgParser::parse_double("2.5x", "-t"),
                 std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, parse_boolean) {
    EXPECT_TRUE(utility::ArgParser::parse_boolean("true", "-b"));
    EXPECT_TRUE(utility::ArgParser::parse_boolean("TRUE", "-b"));
    EXPECT_TRUE(utility::ArgParser::parse_boolean("1", "-b"));
    EXPECT_TRUE(utility::ArgParser::parse_boolean("yes", "-b"));
    EXPECT_TRUE(utility::ArgParser::parse_boolean("ON", "-b"));
    EXPECT_FALSE(utility::ArgParser::parse_boolean("false", "-b"));
    EXPECT_FALSE(utility::ArgParser::parse_boolean("0", "-b"));
    EXPECT_FALSE(utility::ArgParser::parse_boolean("no", "-b"));
    EXPECT_FALSE(utility::ArgParser::parse_boolean("Off", "-b"));
    EXPECT_THROW(utility::ArgParser::parse_boolean("maybe", "-b"),
                 std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, set_program_name) {
    /// This test is covered by format_usage().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, set_version) {
    /// This test is covered by format_version().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, set_header) {
    /// This test is covered by format_usage().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, enable_help_option) {
    /// This test is covered by parse().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, enable_version_option) {
    /// This test is covered by parse().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, set_line_width) {
    /// This test is covered by format_usage().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, set_description_indent) {
    /// This test is covered by format_usage().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, set_dynamic_option_handler) {
    utility::ArgParser                               parser;
    std::vector<std::pair<std::string, std::string>> captured;
    std::string                                      input_file;

    parser.add_positional("input").required(true).bind(input_file);
    parser.set_dynamic_option_handler(
        [&](const std::string                      &a_NAME,
            const std::optional<std::string>       &a_INLINE_VALUE,
            const std::function<std::string(void)> &a_CONSUME_NEXT) {
            if (a_NAME.rfind("--dynamic.", 0) != 0) {
                return false;
            }
            const std::string VALUE =
                a_INLINE_VALUE.has_value() ? *a_INLINE_VALUE : a_CONSUME_NEXT();
            captured.emplace_back(a_NAME, VALUE);
            return true;
        });

    const auto STATUS = parser.parse(
        {"mytool", "--dynamic.alpha", "10", "--dynamic.beta=hello", "a.mps"});
    EXPECT_EQ(utility::ArgParser::ParseStatus::Success, STATUS);
    ASSERT_EQ(2u, captured.size());
    EXPECT_EQ("--dynamic.alpha", captured[0].first);
    EXPECT_EQ("10", captured[0].second);
    EXPECT_EQ("--dynamic.beta", captured[1].first);
    EXPECT_EQ("hello", captured[1].second);

    EXPECT_THROW(parser.parse({"mytool", "--other.value", "1", "a.mps"}),
                 std::runtime_error);
    EXPECT_THROW(parser.parse({"mytool", "a.mps", "--dynamic.alpha"}),
                 std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, add_help_note) {
    /// This test is covered by format_usage().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, add_option) {
    utility::ArgParser parser;
    EXPECT_THROW(parser.add_option({}), std::logic_error);
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, add_flag) {
    utility::ArgParser parser;
    EXPECT_THROW(parser.add_flag({}), std::logic_error);
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, add_positional) {
    /// This test is covered by parse().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, program_name) {
    /// This test is covered by constructor() and parse().
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, format_version) {
    utility::ArgParser parser;
    parser.set_program_name("mytool");
    parser.set_version("2.0.0");
    EXPECT_EQ("mytool 2.0.0", parser.format_version());

    parser.set_header("MyTool v2.0.0");
    EXPECT_EQ("MyTool v2.0.0", parser.format_version());
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, print_version) {
    utility::ArgParser parser("mytool", "1.0.0", "MyTool 1.0.0");
    std::ostringstream output_stream;
    parser.print_version(output_stream);
    EXPECT_EQ("MyTool 1.0.0\n", output_stream.str());
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, format_usage) {
    utility::ArgParser parser;
    parser.set_program_name("mytool");
    parser.set_version("1.0.0");
    parser.set_header("MyTool 1.0.0");
    parser.set_line_width(80);
    parser.set_description_indent(26);

    std::string file_name;
    bool        flag = false;
    std::string input_file;

    parser.add_option("-f")
        .group("Input")
        .value_name("FILE")
        .default_label("stdin")
        .help(
            "A very long description that definitely exceeds eighty "
            "characters when combined with the left column indentation so "
            "that it must be wrapped cleanly at word boundaries.")
        .bind(file_name);
    parser.add_flag("--very-long-option-name-exceeding-indent")
        .group("Advanced")
        .help("This description starts on the next line and wraps properly.")
        .bind(flag);
    parser.add_positional("input")
        .required(true)
        .help("Input file path.")
        .bind(input_file);
    std::optional<std::string> output_file;
    parser.add_positional("output")
        .required(false)
        .help("Optional output file path.")
        .bind(output_file);
    parser.add_help_note("Notes", "Note", "Additional usage note.");

    const std::string USAGE = parser.format_usage();
    EXPECT_NE(std::string::npos, USAGE.find("MyTool 1.0.0"));
    EXPECT_NE(std::string::npos,
              USAGE.find("Usage: mytool [OPTIONS] input [output]"));
    EXPECT_NE(std::string::npos, USAGE.find("(default: stdin)"));
    EXPECT_NE(std::string::npos, USAGE.find("Arguments:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("Input:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("Advanced:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("Notes:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("General:\n"));
    EXPECT_NE(std::string::npos, USAGE.find("-h, --help"));
    EXPECT_NE(std::string::npos, USAGE.find("--version"));

    std::istringstream input_stream(USAGE);
    std::string        line;
    while (std::getline(input_stream, line)) {
        EXPECT_LE(line.size(), 80u) << "Line exceeded 80 chars: " << line;
    }
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, print_usage) {
    utility::ArgParser parser("mytool", "1.0.0", "MyTool 1.0.0");
    std::ostringstream output_stream;
    parser.print_usage(output_stream);
    EXPECT_EQ(parser.format_usage(), output_stream.str());
}

/*****************************************************************************/
TEST_F(TestUtilityArgParser, parse) {
    // Options, flags, positionals, and inline values
    {
        utility::ArgParser    parser;
        std::string           output_file;
        std::optional<int>    count;
        std::optional<double> ratio;
        bool                  verbose = false;
        std::string           input_file;

        parser.add_option({"-o", "--output"})
            .value_name("FILE")
            .bind(output_file);
        parser.add_option("-n").value_name("COUNT").bind(count);
        parser.add_option("--ratio").value_name("RATIO").bind(ratio);
        parser.add_flag({"-v", "--verbose"}).bind(verbose);
        parser.add_positional("input").required(true).bind(input_file);

        const auto STATUS =
            parser.parse({"/usr/local/bin/mytool", "-o", "out.txt", "-n", "-1",
                          "--ratio=2.5", "-v", "in.mps"});
        EXPECT_EQ(utility::ArgParser::ParseStatus::Success, STATUS);
        EXPECT_EQ("mytool", parser.program_name());
        EXPECT_EQ("out.txt", output_file);
        ASSERT_TRUE(count.has_value());
        EXPECT_EQ(-1, *count);
        ASSERT_TRUE(ratio.has_value());
        EXPECT_DOUBLE_EQ(2.5, *ratio);
        EXPECT_TRUE(verbose);
        EXPECT_EQ("in.mps", input_file);
    }

    // Help and version
    {
        utility::ArgParser parser("", "1.2.3", "MyTool 1.2.3");
        std::string        input_file;
        parser.enable_help_option(true);
        parser.enable_version_option(true);
        parser.add_positional("input").required(true).bind(input_file);

        EXPECT_EQ(utility::ArgParser::ParseStatus::HelpRequested,
                  parser.parse({"./mytool", "-h"}));
        EXPECT_EQ(utility::ArgParser::ParseStatus::HelpRequested,
                  parser.parse({"./mytool", "--help"}));
        EXPECT_EQ(utility::ArgParser::ParseStatus::VersionRequested,
                  parser.parse({"./mytool", "--version"}));
    }

    // Double dash terminates option parsing
    {
        utility::ArgParser parser;
        std::string        input_file;
        parser.add_positional("input").required(true).bind(input_file);

        const auto STATUS = parser.parse({"mytool", "--", "-weird-name.mps"});
        EXPECT_EQ(utility::ArgParser::ParseStatus::Success, STATUS);
        EXPECT_EQ("-weird-name.mps", input_file);
    }

    // Mutually exclusive flags
    {
        utility::ArgParser parser;
        bool               flag_alpha = false;
        bool               flag_beta  = false;

        parser.add_flag("-a").excludes("-b").bind(flag_alpha);
        parser.add_flag("-b").excludes("-a").bind(flag_beta);

        EXPECT_EQ(utility::ArgParser::ParseStatus::Success,
                  parser.parse({"mytool", "-a"}));
        EXPECT_THROW(parser.parse({"mytool", "-a", "-b"}), std::runtime_error);
    }

    // Error cases
    {
        utility::ArgParser parser;
        int                number = 0;
        bool               flag   = false;
        std::string        input_file;

        parser.add_option("-n").bind(number);
        parser.add_flag("--flag").bind(flag);
        parser.add_positional("input").required(true).bind(input_file);

        EXPECT_THROW(parser.parse({"mytool"}), std::runtime_error);
        EXPECT_THROW(parser.parse({"mytool", "--unknown", "a.mps"}),
                     std::runtime_error);
        EXPECT_THROW(parser.parse({"mytool", "a.mps", "-n"}),
                     std::runtime_error);
        EXPECT_THROW(parser.parse({"mytool", "-n", "12abc", "a.mps"}),
                     std::runtime_error);
        EXPECT_THROW(parser.parse({"mytool", "--flag=true", "a.mps"}),
                     std::runtime_error);
        EXPECT_THROW(parser.parse({"mytool", "a.mps", "b.mps"}),
                     std::runtime_error);
    }

    // argc/argv overload, aliases, custom actions, converters, and optional
    // positionals
    {
        utility::ArgParser         parser;
        std::optional<std::string> tag;
        int                        scaled_value = 0;
        std::optional<int>         optional_scaled;
        bool                       action_flag_triggered = false;
        std::string                action_value;
        int                        positional_integer = 0;
        double                     positional_double  = 0.0;
        std::optional<std::string> optional_positional;

        parser.add_option("--tag").aliases({"-T"}).bind(tag);
        parser.add_option("--scale").bind(
            scaled_value,
            [](const std::string &a_VALUE) { return std::stoi(a_VALUE) * 2; });
        parser.add_option("--opt-scale")
            .bind(optional_scaled, [](const std::string &a_VALUE) {
                return std::stoi(a_VALUE) * 3;
            });
        parser.add_flag("--trigger").action([&](void) {
            action_flag_triggered = true;
        });
        parser.add_option("--custom").action([&](const std::string &a_VALUE) {
            action_value = a_VALUE;
        });
        parser.add_positional("count").required(true).bind(positional_integer);
        parser.add_positional("weight").required(true).bind(positional_double);
        parser.add_positional("extra").required(false).bind(
            optional_positional);

        const char *argv[] = {
            "/bin/mytool",   "-T",        "release",     "--scale", "7",
            "--opt-scale=4", "--trigger", "--custom=ok", "12",      "3.5"};
        const auto STATUS = parser.parse(10, argv);
        EXPECT_EQ(utility::ArgParser::ParseStatus::Success, STATUS);
        EXPECT_EQ("mytool", parser.program_name());
        ASSERT_TRUE(tag.has_value());
        EXPECT_EQ("release", *tag);
        EXPECT_EQ(14, scaled_value);
        ASSERT_TRUE(optional_scaled.has_value());
        EXPECT_EQ(12, *optional_scaled);
        EXPECT_TRUE(action_flag_triggered);
        EXPECT_EQ("ok", action_value);
        EXPECT_EQ(12, positional_integer);
        EXPECT_DOUBLE_EQ(3.5, positional_double);
        EXPECT_FALSE(optional_positional.has_value());
    }

    // Disabling built-in help and version options
    {
        utility::ArgParser parser("mytool", "1.0.0");
        parser.enable_help_option(false);
        parser.enable_version_option(false);

        EXPECT_THROW(parser.parse({"mytool", "-h"}), std::runtime_error);
        EXPECT_THROW(parser.parse({"mytool", "--help"}), std::runtime_error);
        EXPECT_THROW(parser.parse({"mytool", "--version"}), std::runtime_error);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
