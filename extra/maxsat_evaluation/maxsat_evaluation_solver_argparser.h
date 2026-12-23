/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_EXTRA_MAXSAT_EVALUATION_MAXSAT_EVALUATION_SOLVER_ARGPARSER_H__
#define PRINTEMPS_EXTRA_MAXSAT_EVALUATION_MAXSAT_EVALUATION_SOLVER_ARGPARSER_H__

namespace printemps::extra::maxsat_evaluation {
/*****************************************************************************/
struct MaxSATEvaluationSolverArgparser {
    using ParseStatus = utility::ArgParser::ParseStatus;

    std::string wcnf_file_name;
    double      timeout_seconds;
    bool        is_specified_timeout;

   private:
    utility::ArgParser    m_parser;
    std::optional<double> m_timeout_seconds_option;

    /*************************************************************************/
    inline void setup_parser(void) {
        m_parser.initialize();
        m_parser.set_program_name("maxsat_evaluation_solver");
        m_parser.set_version(constant::VERSION);
        m_parser.set_header("PRINTEMPS " + constant::VERSION + " (" +
                            constant::PROJECT_URL + ")");
        m_parser.enable_help_option(true);
        m_parser.enable_version_option(true);

        /**
         * The MaxSAT Evaluation 2026 anytime track invokes the solver as
         * `./solver <input.wcnf> <timeout_seconds>`, with no flags.
         */
        m_parser.add_positional("input.wcnf")
            .required(true)
            .help("Path to a WCNF instance (new format, post-2022).")
            .bind(this->wcnf_file_name);

        m_parser.add_positional("timeout_seconds")
            .required(false)
            .help("Wall-clock time limit in seconds.")
            .bind(m_timeout_seconds_option)
            .greater_than(0.0);
    }

   public:
    /*************************************************************************/
    MaxSATEvaluationSolverArgparser(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->wcnf_file_name.clear();
        this->timeout_seconds      = 0.0;
        this->is_specified_timeout = false;
        m_timeout_seconds_option.reset();
        this->setup_parser();
    }

    /*************************************************************************/
    inline void print_usage(std::ostream& a_output_stream = std::cout) const {
        m_parser.print_usage(a_output_stream);
    }

    /*************************************************************************/
    inline void print_version(std::ostream& a_output_stream = std::cout) const {
        m_parser.print_version(a_output_stream);
    }

    /*************************************************************************/
    inline ParseStatus parse(const int argc, const char* argv[]) {
        this->initialize();
        const auto STATUS = m_parser.parse(argc, argv);
        if (STATUS != ParseStatus::Success) {
            return STATUS;
        }

        if (m_timeout_seconds_option.has_value()) {
            this->timeout_seconds      = *m_timeout_seconds_option;
            this->is_specified_timeout = true;
        }
        return STATUS;
    }
};
}  // namespace printemps::extra::maxsat_evaluation
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
