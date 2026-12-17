/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_STANDALONE_ARGPARSER_H__
#define PRINTEMPS_STANDALONE_ARGPARSER_H__

namespace printemps::standalone {
/*****************************************************************************/
struct OptionOverride {
    std::string section;
    std::string key;
    std::string raw_value;
    std::any    typed_value;
};

/*****************************************************************************/
struct StandaloneConfiguration {
    std::string instance_file_name;
    std::string option_file_name;
    std::string initial_solution_file_name;
    std::string mutable_variable_file_name;
    std::string fixed_variable_file_name;
    std::string selection_constraint_file_name;
    std::string flippable_variable_pair_file_name;

    int  minimum_common_element      = DEFAULT_MINIMUM_COMMON_ELEMENT;
    bool accept_continuous_variables = DEFAULT_ACCEPT_CONTINUOUS_VARIABLES;
    bool extract_flippable_variable_pairs =
        DEFAULT_EXTRACT_FLIPPABLE_VARIABLE_PAIRS;
    bool include_instance_loading_time = DEFAULT_INCLUDE_INSTANCE_LOADING_TIME;
    bool export_json_instance          = DEFAULT_EXPORT_JSON_INSTANCE;
    bool is_enabled_profile            = DEFAULT_IS_ENABLED_PROFILE;

    std::optional<bool>                     explicit_is_minimization;
    std::optional<int>                      iteration_max;
    std::optional<double>                   time_max;
    std::optional<option::verbose::Verbose> verbose;
    std::optional<int>                      number_of_threads;
    std::optional<int>                      seed;

    std::vector<OptionOverride> option_overrides;

    static constexpr int  DEFAULT_MINIMUM_COMMON_ELEMENT           = 5;
    static constexpr bool DEFAULT_ACCEPT_CONTINUOUS_VARIABLES      = false;
    static constexpr bool DEFAULT_EXTRACT_FLIPPABLE_VARIABLE_PAIRS = false;
    static constexpr bool DEFAULT_INCLUDE_INSTANCE_LOADING_TIME    = false;
    static constexpr bool DEFAULT_EXPORT_JSON_INSTANCE             = false;
    static constexpr bool DEFAULT_IS_ENABLED_PROFILE               = false;
    static constexpr int  DEFAULT_NUMBER_OF_THREADS                = -1;

    /*************************************************************************/
    inline void initialize(void) {
        *this = StandaloneConfiguration{};
    }
};

/*****************************************************************************/
class ArgParser {
   public:
    using ParseStatus = utility::ArgParser::ParseStatus;

   private:
    StandaloneConfiguration m_configuration;
    utility::ArgParser      m_parser;

    /*************************************************************************/
    static inline option::verbose::Verbose parse_verbose(
        const std::string &a_VALUE) {
        const auto ITERATOR = option::verbose::VerboseMap.find(a_VALUE);
        if (ITERATOR == option::verbose::VerboseMap.end()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Invalid verbose level for -v: '" + a_VALUE +
                    "'. Valid values are Off, Warning, Minimal, Outer, Inner, "
                    "Full, or Debug."));
        }
        return ITERATOR->second;
    }

    /*************************************************************************/
    static inline int parse_seed(const std::string &a_VALUE) {
        try {
            std::size_t position = 0;
            const long  PARSED   = std::stol(a_VALUE, &position);
            if (position != a_VALUE.size()) {
                throw std::invalid_argument("trailing characters");
            }
            return static_cast<int32_t>(static_cast<uint32_t>(PARSED));
        } catch (const std::exception &) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Invalid seed value for -r: '" + a_VALUE + "'."));
        }
    }

    /*************************************************************************/
    static inline const utility::json::JSONObject &option_schema(void) {
        static const utility::json::JSONObject SCHEMA =
            option::Option{}.to_json();
        return SCHEMA;
    }

    /*************************************************************************/
    inline bool handle_dynamic_option(
        const std::string                      &a_NAME,
        const std::optional<std::string>       &a_INLINE_VALUE,
        const std::function<std::string(void)> &a_CONSUME_NEXT) {
        if (a_NAME.rfind("--", 0) != 0) {
            return false;
        }
        const std::string FULL_KEY     = a_NAME.substr(2);
        const auto        DOT_POSITION = FULL_KEY.find('.');
        if (DOT_POSITION == std::string::npos || DOT_POSITION == 0 ||
            DOT_POSITION + 1 >= FULL_KEY.size()) {
            return false;
        }

        const std::string SECTION = FULL_KEY.substr(0, DOT_POSITION);
        const std::string KEY     = FULL_KEY.substr(DOT_POSITION + 1);
        const auto       &SCHEMA  = option_schema();

        if (!SCHEMA.find(SECTION)) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Unknown option section '" + SECTION + "' in '" + a_NAME +
                    "'."));
        }

        const auto &SECTION_OBJECT =
            std::any_cast<const utility::json::JSONObject &>(
                SCHEMA.at(SECTION));
        if (!SECTION_OBJECT.find(KEY)) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Unknown option key '" + KEY + "' in section '" + SECTION +
                    "' (" + a_NAME + ")."));
        }

        const std::string RAW_VALUE =
            a_INLINE_VALUE.has_value() ? *a_INLINE_VALUE : a_CONSUME_NEXT();
        const auto &EXPECTED_TYPE = SECTION_OBJECT.at(KEY).type();

        std::any typed_value;
        if (EXPECTED_TYPE == typeid(int)) {
            typed_value = utility::ArgParser::parse_integer(RAW_VALUE, a_NAME);
        } else if (EXPECTED_TYPE == typeid(int64_t)) {
            typed_value =
                utility::ArgParser::parse_integer64(RAW_VALUE, a_NAME);
        } else if (EXPECTED_TYPE == typeid(double)) {
            typed_value = utility::ArgParser::parse_double(RAW_VALUE, a_NAME);
        } else if (EXPECTED_TYPE == typeid(bool)) {
            typed_value = utility::ArgParser::parse_boolean(RAW_VALUE, a_NAME);
        } else if (EXPECTED_TYPE == typeid(std::string)) {
            typed_value = RAW_VALUE;
        } else if (EXPECTED_TYPE == typeid(utility::json::JSONArray)) {
            utility::json::JSONArray parsed_array;
            std::string              trimmed = RAW_VALUE;
            const auto               FIRST   = trimmed.find_first_not_of(" \t");
            if (FIRST != std::string::npos) {
                const auto LAST = trimmed.find_last_not_of(" \t");
                trimmed         = trimmed.substr(FIRST, LAST - FIRST + 1);
            } else {
                trimmed.clear();
            }
            if (trimmed.size() >= 2 && trimmed.front() == '[' &&
                trimmed.back() == ']') {
                trimmed = trimmed.substr(1, trimmed.size() - 2);
            }
            std::stringstream string_stream(trimmed);
            std::string       token;
            while (std::getline(string_stream, token, ',')) {
                const auto TOKEN_FIRST = token.find_first_not_of(" \t\"'");
                if (TOKEN_FIRST == std::string::npos) {
                    continue;
                }
                const auto TOKEN_LAST = token.find_last_not_of(" \t\"'");
                parsed_array.emplace_back(
                    token.substr(TOKEN_FIRST, TOKEN_LAST - TOKEN_FIRST + 1));
            }
            typed_value = parsed_array;
        } else {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Unsupported option type for '" + a_NAME + "'."));
        }

        m_configuration.option_overrides.push_back(
            OptionOverride{SECTION, KEY, RAW_VALUE, std::move(typed_value)});
        return true;
    }

    /*************************************************************************/
    inline void setup_parser(void) {
        m_parser.initialize();
        m_parser.set_version(constant::VERSION);
        m_parser.set_header("PRINTEMPS " + constant::VERSION + " (" +
                            constant::PROJECT_URL + ")");
        m_parser.enable_help_option(true);
        m_parser.enable_version_option(true);

        m_parser.add_option("-p")
            .group("Input / Output")
            .value_name("FILE")
            .help("Specify option file name.")
            .bind(m_configuration.option_file_name);

        m_parser.add_option("-i")
            .group("Input / Output")
            .value_name("FILE")
            .help("Specify initial solution file name.")
            .bind(m_configuration.initial_solution_file_name);

        m_parser.add_option("-m")
            .group("Input / Output")
            .value_name("FILE")
            .help("Specify mutable variable file name.")
            .excludes("-f")
            .bind(m_configuration.mutable_variable_file_name);

        m_parser.add_option("-f")
            .group("Input / Output")
            .value_name("FILE")
            .help("Specify fixed variable file name.")
            .excludes("-m")
            .bind(m_configuration.fixed_variable_file_name);

        m_parser.add_option("-s")
            .group("Input / Output")
            .value_name("FILE")
            .help("Specify user-defined selection constraint file name.")
            .bind(m_configuration.selection_constraint_file_name);

        m_parser.add_option("-x")
            .group("Input / Output")
            .value_name("FILE")
            .help("Specify flippable variable pair file name.")
            .bind(m_configuration.flippable_variable_pair_file_name);

        m_parser.add_flag("--export-json-instance")
            .group("Input / Output")
            .help("Export the target instance as JSON format.")
            .bind(m_configuration.export_json_instance);

        m_parser.add_option("-k")
            .group("Solver")
            .value_name("INT")
            .help(
                "Specify the allowed maximum number of tabu search outer loop "
                "iterations. Negative value indicates no limit; if only -t is "
                "specified without -p or --tabu_search.outer_iteration_max, "
                "this is set to no limit.")
            .default_label(std::to_string(
                option::TabuSearchOption::DEFAULT_OUTER_ITERATION_MAX))
            .bind(m_configuration.iteration_max);

        std::ostringstream default_time_max_stream;
        default_time_max_stream << option::GeneralOption::DEFAULT_TIME_MAX;

        m_parser.add_option("-t")
            .group("Solver")
            .value_name("SECONDS")
            .help(
                "Specify the allowed maximum computational time for "
                "optimization calculation in seconds. Negative value "
                "indicates no limit; if only -k is specified without -p or "
                "--general.time_max, this is set to no limit.")
            .default_label(default_time_max_stream.str())
            .bind(m_configuration.time_max)
            .finite();

        m_parser.add_option("-v")
            .group("Solver")
            .value_name("LEVEL")
            .help(
                "Specify the log level of standard output (Off, Warning, "
                "Minimal, Outer, Inner, Full, or Debug).")
            .default_label(option::verbose::VerboseInverseMap.at(
                option::OutputOption::DEFAULT_VERBOSE))
            .bind(m_configuration.verbose, parse_verbose);

        m_parser.add_option("-j")
            .group("Solver")
            .value_name("THREADS")
            .help("Specify the number of threads for parallelization.")
            .default_label(
                std::to_string(
                    StandaloneConfiguration::DEFAULT_NUMBER_OF_THREADS) +
                ", maximum value available")
            .bind(m_configuration.number_of_threads)
            .min(-1)
            .forbid(0);

        m_parser.add_option("-r")
            .group("Solver")
            .value_name("SEED")
            .help("Specify the random seed.")
            .default_label(std::to_string(option::GeneralOption::DEFAULT_SEED))
            .bind(m_configuration.seed, parse_seed);

        m_parser.add_flag("--include-instance-loading-time")
            .group("Solver")
            .help("Include instance file loading time in the calculation time.")
            .bind(m_configuration.include_instance_loading_time);

        m_parser.add_flag("--profile")
            .group("Solver")
            .help("Profile the solver execution.")
            .bind(m_configuration.is_enabled_profile);

        m_parser.add_option("-c")
            .group("Model / Preprocessing")
            .value_name("INT")
            .help(
                "Specify the minimum number of common elements between two "
                "constraints, used as the threshold for extracting flippable "
                "variable pairs.")
            .default_label(std::to_string(
                StandaloneConfiguration::DEFAULT_MINIMUM_COMMON_ELEMENT))
            .bind(m_configuration.minimum_common_element)
            .min(1);

        m_parser.add_flag("--accept-continuous")
            .group("Model / Preprocessing")
            .help("Accept continuous variables as integer variables.")
            .bind(m_configuration.accept_continuous_variables);

        m_parser.add_flag("--extract-flippable-variable-pairs")
            .group("Model / Preprocessing")
            .help("Extract 2-flippable variable pairs.")
            .bind(m_configuration.extract_flippable_variable_pairs);

        m_parser.add_flag("--minimization")
            .group("Model / Preprocessing")
            .aliases({"--minimize", "--min"})
            .help(
                "Minimize the objective function value regardless of the "
                "settings in the instance file.")
            .excludes("--maximization")
            .action([this](void) {
                m_configuration.explicit_is_minimization = true;
            });

        m_parser.add_flag("--maximization")
            .group("Model / Preprocessing")
            .aliases({"--maximize", "--max"})
            .help(
                "Maximize the objective function value regardless of the "
                "settings in the instance file.")
            .excludes("--minimization")
            .action([this](void) {
                m_configuration.explicit_is_minimization = false;
            });

        m_parser.add_positional("instance_file")
            .required(true)
            .help(
                "Path to the target instance file (.mps, .lp, .opb, .wbo, "
                ".pb, or .wcnf).")
            .bind(m_configuration.instance_file_name);

        m_parser.add_help_note(
            "Option Overrides", "--<section>.<key> VALUE",
            "Override any solver option directly (e.g., --general.time_max 60, "
            "--tabu_search.inner_iteration_max 500, "
            "--neighborhood.is_enabled_two_flip_move true). Supports both "
            "'--section.key VALUE' and '--section.key=VALUE'.");

        m_parser.add_help_note(
            "Option Overrides", "Precedence",
            "Default < option file (-p) < --<section>.<key> < shortcut flags "
            "(-k, -t, -v, -j, -r). Repeated flags use the last specified "
            "value.");

        m_parser.set_dynamic_option_handler(
            [this](const std::string                      &a_NAME,
                   const std::optional<std::string>       &a_INLINE_VALUE,
                   const std::function<std::string(void)> &a_CONSUME_NEXT) {
                return this->handle_dynamic_option(a_NAME, a_INLINE_VALUE,
                                                   a_CONSUME_NEXT);
            });
    }

   public:
    /*************************************************************************/
    ArgParser(void) {
        this->initialize();
    }

    ArgParser(const ArgParser &)            = delete;
    ArgParser &operator=(const ArgParser &) = delete;
    ArgParser(ArgParser &&)                 = delete;
    ArgParser &operator=(ArgParser &&)      = delete;

    /*************************************************************************/
    inline void initialize(void) {
        m_configuration.initialize();
        this->setup_parser();
    }

    /*************************************************************************/
    inline void set_program_name(const std::string &a_PROGRAM_NAME) {
        m_parser.set_program_name(a_PROGRAM_NAME);
    }

    /*************************************************************************/
    inline ParseStatus parse(const int argc, const char *argv[]) {
        m_configuration.initialize();
        return m_parser.parse(argc, argv);
    }

    /*************************************************************************/
    inline ParseStatus parse(const std::vector<std::string> &a_ARGUMENTS) {
        m_configuration.initialize();
        return m_parser.parse(a_ARGUMENTS);
    }

    /*************************************************************************/
    inline const StandaloneConfiguration &configuration(void) const noexcept {
        return m_configuration;
    }

    /*************************************************************************/
    inline std::string format_usage(void) const {
        return m_parser.format_usage();
    }

    /*************************************************************************/
    inline void print_usage(std::ostream &a_output_stream = std::cout) const {
        m_parser.print_usage(a_output_stream);
    }

    /*************************************************************************/
    inline std::string format_version(void) const {
        return m_parser.format_version();
    }

    /*************************************************************************/
    inline void print_version(std::ostream &a_output_stream = std::cout) const {
        m_parser.print_version(a_output_stream);
    }
};
}  // namespace printemps::standalone
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
