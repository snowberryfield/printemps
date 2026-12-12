/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_EXTRA_PB_COMPETITION_PB_COMPETITION_SOLVER_ARGPARSER_H__
#define PRINTEMPS_EXTRA_PB_COMPETITION_PB_COMPETITION_SOLVER_ARGPARSER_H__

namespace printemps::extra::pb_competition {
/*****************************************************************************/
struct PBCompetitionSolverArgparser {
    using ParseStatus = utility::ArgParser::ParseStatus;

    std::string pb_file_name;
    std::string initial_solution_file_name;
    std::string fixed_variable_file_name;

    int    iteration_max;
    double time_max;
    int    number_of_threads;
    int    seed;

    bool is_specified_iteration_max;
    bool is_specified_time_max;
    bool is_specified_number_of_threads;
    bool is_specified_seed;

    static constexpr bool DEFAULT_INCLUDE_OPB_LOADING_TIME = false;
    static constexpr int  DEFAULT_NUMBER_OF_THREADS        = -1;

   private:
    utility::ArgParser    m_parser;
    std::optional<int>    m_iteration_max_option;
    std::optional<double> m_time_max_option;
    std::optional<int>    m_number_of_threads_option;
    std::optional<int>    m_seed_option;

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
                "Invalid random seed value for -r: '" + a_VALUE + "'."));
        }
    }

    /*************************************************************************/
    inline void setup_parser(void) {
        m_parser.initialize();
        m_parser.set_program_name("pb_competition_solver");
        m_parser.set_version(constant::VERSION);
        m_parser.set_header("PRINTEMPS " + constant::VERSION + " (" +
                            constant::PROJECT_URL + ")");
        m_parser.enable_help_option(true);
        m_parser.enable_version_option(true);

        m_parser.add_option("-k")
            .value_name("ITERATION_MAX")
            .help(
                "Specify the allowed maximum number of outer loop iterations. "
                "Negative value indicates no limit.")
            .default_label(std::to_string(
                option::TabuSearchOption::DEFAULT_OUTER_ITERATION_MAX))
            .bind(m_iteration_max_option);

        m_parser.add_option("-t")
            .value_name("TIME_MAX")
            .help(
                "Specify the allowed maximum computational time for "
                "optimization calculation in seconds. Negative value indicates "
                "no limit.")
            .default_label(utility::ArgParser::format_number(
                option::GeneralOption::DEFAULT_TIME_MAX))
            .bind(m_time_max_option)
            .finite();

        m_parser.add_option("-j")
            .value_name("NUMBER_OF_THREADS")
            .help("Specify the number of threads for parallelization.")
            .default_label(std::to_string(DEFAULT_NUMBER_OF_THREADS) +
                           ", maximum value available")
            .bind(m_number_of_threads_option)
            .min(-1)
            .forbid(0);

        m_parser.add_option("-r")
            .value_name("SEED")
            .help("Specify the random seed.")
            .default_label(std::to_string(option::GeneralOption::DEFAULT_SEED))
            .bind(m_seed_option, parse_seed);

        m_parser.add_option("-i")
            .value_name("INITIAL_SOLUTION_FILE")
            .help("Specify the file name of an initial solution.")
            .bind(this->initial_solution_file_name);

        m_parser.add_option("-f")
            .value_name("FIXED_VARIABLE_FILE")
            .help("Specify the file name of fixed variables and their values.")
            .bind(this->fixed_variable_file_name);

        m_parser.add_positional("opb_file")
            .required(true)
            .help("Path to the target OPB/WBO instance file.")
            .bind(this->pb_file_name);
    }

   public:
    /*************************************************************************/
    PBCompetitionSolverArgparser(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->pb_file_name.clear();
        this->initial_solution_file_name.clear();
        this->fixed_variable_file_name.clear();

        this->iteration_max =
            option::TabuSearchOption::DEFAULT_OUTER_ITERATION_MAX;
        this->time_max          = option::GeneralOption::DEFAULT_TIME_MAX;
        this->number_of_threads = DEFAULT_NUMBER_OF_THREADS;
        this->seed              = option::GeneralOption::DEFAULT_SEED;

        this->is_specified_iteration_max     = false;
        this->is_specified_time_max          = false;
        this->is_specified_number_of_threads = false;
        this->is_specified_seed              = false;

        m_iteration_max_option.reset();
        m_time_max_option.reset();
        m_number_of_threads_option.reset();
        m_seed_option.reset();

        this->setup_parser();
    }

    /*************************************************************************/
    inline void print_usage(std::ostream &a_output_stream = std::cout) const {
        m_parser.print_usage(a_output_stream);
    }

    /*************************************************************************/
    inline void print_version(std::ostream &a_output_stream = std::cout) const {
        m_parser.print_version(a_output_stream);
    }

    /*************************************************************************/
    inline ParseStatus parse(const int argc, const char *argv[]) {
        this->initialize();
        const auto STATUS = m_parser.parse(argc, argv);
        if (STATUS != ParseStatus::Success) {
            return STATUS;
        }

        if (m_iteration_max_option.has_value()) {
            this->iteration_max              = *m_iteration_max_option;
            this->is_specified_iteration_max = true;
        }
        if (m_time_max_option.has_value()) {
            this->time_max              = *m_time_max_option;
            this->is_specified_time_max = true;
        }
        if (m_number_of_threads_option.has_value()) {
            this->number_of_threads              = *m_number_of_threads_option;
            this->is_specified_number_of_threads = true;
        }
        if (m_seed_option.has_value()) {
            this->seed              = *m_seed_option;
            this->is_specified_seed = true;
        }
        return STATUS;
    }
};
}  // namespace printemps::extra::pb_competition
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
