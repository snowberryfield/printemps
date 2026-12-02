/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_STANDALONE_STANDALONE_H__
#define PRINTEMPS_STANDALONE_STANDALONE_H__

#include "argparser.h"

namespace printemps::standalone {
inline bool interrupted = false;
inline void interrupt_handler([[maybe_unused]] int signum) {
    interrupted = true;
}

/*****************************************************************************/
class Standalone {
   private:
    Argparser           m_argparser;
    mps::MPS            m_mps;
    opb::OPB            m_opb;
    wcnf::WCNF          m_wcnf;
    model::IPModel      m_model;
    option::Option      m_option;
    utility::TimeKeeper m_time_keeper;

   public:
    /*************************************************************************/
    Standalone(void) {
        this->initialize();
    }

    /*************************************************************************/
    Standalone(const int argc, const char *argv[]) {
        this->initialize();
        this->setup(argc, argv);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_argparser.initialize();
        m_mps.initialize();
        m_opb.initialize();
        m_wcnf.initialize();
        m_model.initialize();
        m_option.initialize();
        m_time_keeper.initialize();
    }

    /*************************************************************************/
    inline void setup(const int argc, const char *argv[]) {
        if (argv[1] == nullptr) {
            /**
             * If no argument is specified, the usage is displayed and the
             * program exits.
             */
            m_argparser.print_usage();
            exit(1);
        }

        m_time_keeper.set_start_time();

        /**
         * Parse the command line arguments.
         */
        m_argparser.parse(argc, argv);

        /**
         * Only one of Mutable variable file list and fixed variable file list
         * can be specified.
         */
        if (!m_argparser.mutable_variable_file_name.empty() &&
            !m_argparser.fixed_variable_file_name.empty()) {
            throw std::runtime_error(printemps::utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The flags -m and -v cannot be used simultaneously."));
        }

        /**
         * Minimization and maximization cannot be specified at the same time.
         */
        if (m_argparser.is_minimization_explicit &&
            m_argparser.is_maximization_explicit) {
            throw std::runtime_error(printemps::utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The flags --minimization and --maximization cannot be used "
                "simultaneously."));
        }

        /**
         * Read the specified instance file and convert to the model.
         */

        if (m_argparser.instance_file_name.empty()) {
            throw std::runtime_error(printemps::utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "No instance file is specified."));
        }
        const std::string EXTENSION = printemps::utility::extract_extension(
            m_argparser.instance_file_name);

        if (EXTENSION == "mps") {
            m_mps.read_mps(m_argparser.instance_file_name);
            m_model.mps_handler().import(
                m_mps, m_argparser.accept_continuous_variables);
        } else if (EXTENSION == "opb" || EXTENSION == "wbo" ||
                   EXTENSION == "pb") {
            m_opb.read_opb(m_argparser.instance_file_name);
            m_model.opb_handler().import(m_opb);
        } else if (EXTENSION == "wcnf") {
            m_wcnf.read_wcnf(m_argparser.instance_file_name);
            m_model.wcnf_handler().import(m_wcnf);
        } else {
            throw std::runtime_error(printemps::utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The specified instance file format is not supported."));
        }

        m_model.set_name(
            printemps::utility::base_name(m_argparser.instance_file_name));

        if (m_argparser.is_minimization_explicit) {
            m_model.set_is_minimization(true);
        } else if (m_argparser.is_maximization_explicit) {
            m_model.set_is_minimization(false);
        }

        /**
         * If the option file is given, the option values specified in the file
         * will be used for the calculation. Otherwise, the default values will
         * be used.
         */
        bool is_specified_iteration_max_in_file = false;
        bool is_specified_time_max_in_file      = false;

        if (!m_argparser.option_file_name.empty()) {
            m_option.setup(m_argparser.option_file_name);
            const auto OPTION_OBJECT =
                utility::json::read_json_object(m_argparser.option_file_name);
            if (OPTION_OBJECT.find("general")) {
                const auto &GENERAL_OBJECT =
                    std::any_cast<const utility::json::JsonObject &>(
                        OPTION_OBJECT.at("general"));
                is_specified_iteration_max_in_file =
                    GENERAL_OBJECT.find("iteration_max");
                is_specified_time_max_in_file = GENERAL_OBJECT.find("time_max");
            }
        }
        if (m_argparser.is_specified_iteration_max) {
            m_option.general.iteration_max = m_argparser.iteration_max;
        }
        if (m_argparser.is_specified_time_max) {
            m_option.general.time_max = m_argparser.time_max;
        }

        /**
         * If only one of iteration_max or time_max is specified from command
         * line, make the other unlimited (-1) if it is not specified in the
         * option file.
         */
        if (m_argparser.is_specified_iteration_max &&
            !m_argparser.is_specified_time_max) {
            if (!is_specified_time_max_in_file) {
                m_option.general.time_max = -1.0;
            }
        } else if (!m_argparser.is_specified_iteration_max &&
                   m_argparser.is_specified_time_max) {
            if (!is_specified_iteration_max_in_file) {
                m_option.general.iteration_max = -1;
            }
        }
        if (m_argparser.is_specified_verbose) {
            m_option.output.verbose = m_argparser.verbose;
        }
        if (m_argparser.is_specified_number_of_threads) {
            m_option.parallel.number_of_threads_move_evaluation =
                m_argparser.number_of_threads;
            m_option.parallel.number_of_threads_cdcl =
                m_argparser.number_of_threads;
            m_option.parallel.number_of_threads_preprocess =
                m_argparser.number_of_threads;
#ifdef _OPENMP
            omp_set_num_threads(m_argparser.number_of_threads);
#endif
        }
        if (m_argparser.is_specified_seed) {
            m_option.general.seed = m_argparser.seed;
        }

        /**
         * If the mutable variable file is given, only the variables listed in
         * the file can be changed.
         */
        if (!m_argparser.mutable_variable_file_name.empty()) {
            const auto MUTABLE_VARIABLE_NAMES = printemps::helper::read_names(
                m_argparser.mutable_variable_file_name);
            m_model.initial_solution_handler().unfix_variables(
                MUTABLE_VARIABLE_NAMES);
        }

        /**
         * If the fixed variable file is given, the values of the variables will
         * be fixed at the specified values.
         */
        if (!m_argparser.fixed_variable_file_name.empty()) {
            auto fixed_variables_and_values =
                printemps::helper::read_names_and_values(
                    m_argparser.fixed_variable_file_name);
            if (EXTENSION == "opb" || EXTENSION == "wbo" || EXTENSION == "pb") {
                m_opb.augment_solution(&fixed_variables_and_values);
            }
            m_model.initial_solution_handler().fix_variables(
                fixed_variables_and_values);
        }

        /**
         * If the selection constraint file is given, the constraints listed in
         * the file will be regarded as user-defined selection constraints.
         */
        if (!m_argparser.selection_constraint_file_name.empty()) {
            const auto SELECTION_CONSTRAINT_NAMES =
                printemps::helper::read_names(
                    m_argparser.selection_constraint_file_name);
            m_model.builder().setup_user_defined_selection_constraints(
                SELECTION_CONSTRAINT_NAMES);
        }

        /**
         * If the flippable variable pair file is given, register 2-flip moves
         * and activate two-flip neighborhood moves.
         */
        if (!m_argparser.flippable_variable_pair_file_name.empty()) {
            const auto VARIABLE_NAME_PAIRS = printemps::helper::read_name_pairs(
                m_argparser.flippable_variable_pair_file_name);
            m_option.neighborhood.is_enabled_two_flip_move = true;
            m_model.builder().setup_flippable_variable_ptr_pairs(
                VARIABLE_NAME_PAIRS);
        }

        /**
         * If the initial solution file is given, the values of the variables in
         * the file will be used as the initial values. Otherwise, the default
         * values will be used.
         */
        if (!m_argparser.initial_solution_file_name.empty()) {
            auto initial_solution = printemps::helper::read_names_and_values(
                m_argparser.initial_solution_file_name);
            if (EXTENSION == "opb" || EXTENSION == "wbo") {
                m_opb.augment_solution(&initial_solution);
            }
            m_model.initial_solution_handler().import_solution(initial_solution,
                                                               false);
        }

        signal(SIGINT, interrupt_handler);
        signal(SIGTERM, interrupt_handler);
#ifndef _WIN32
        signal(SIGXCPU, interrupt_handler);
#endif
    }

    /*************************************************************************/
    inline void solve(void) {
        /**
         * Run the solver with callback function
         */
        printemps::solver::IPSolver solver;

        if (m_argparser.include_instance_loading_time) {
            solver.setup(&m_model, m_option, m_time_keeper);
        } else {
            solver.setup(&m_model, m_option);
        }
        solver.set_check_interrupt([]() { return interrupted; });

        std::unique_ptr<printemps::utility::profiler::Profiler> profiler;
        if (m_argparser.is_enabled_profile) {
            profiler =
                std::make_unique<printemps::utility::profiler::Profiler>();
            printemps::utility::profiler::set_active_profiler(profiler.get());
        }

        const auto RESULT = solver.solve();

        if (m_argparser.is_enabled_profile && profiler != nullptr) {
            profiler->write_json("profile.json");
            printemps::utility::profiler::set_active_profiler(nullptr);
            if (m_option.output.verbose >=
                printemps::option::verbose::Warning) {
                printemps::utility::print_single_line(true);
                printemps::utility::print("# Profiling report", true);
                std::cout << profiler->create_report_table() << std::endl;
            }
        }

        utility::print_single_line(m_option.output.verbose >=
                                   printemps::option::verbose::Warning);

        if (RESULT.status.is_proven_infeasible()) {
            printemps::utility::print_info(
                " -- Status: INFEASIBLE (No feasible solution exists)",
                m_option.output.verbose >= printemps::option::verbose::Warning);
        } else {
            if (RESULT.solution.is_feasible()) {
                printemps::utility::print_info(
                    " -- Status: " + RESULT.solution.termination_status() +
                        " (Feasible solution found)",
                    m_option.output.verbose >=
                        printemps::option::verbose::Warning);
            } else {
                printemps::utility::print_info(
                    " -- Status: " + RESULT.solution.termination_status() +
                        " (No feasible solution found)",
                    m_option.output.verbose >=
                        printemps::option::verbose::Warning);
            }

            printemps::utility::print_info(
                " -- Objective: " + std::to_string(RESULT.solution.objective()),
                m_option.output.verbose >= printemps::option::verbose::Warning);

            printemps::utility::print_info(
                " -- Total violation: " +
                    std::to_string(RESULT.solution.total_violation()),
                m_option.output.verbose >= printemps::option::verbose::Warning);

            if (m_model.neighborhood().is_cache_enabled()) {
                const auto  &CACHE = m_model.neighborhood().evaluation_cache();
                const double HIT_RATE = CACHE.cache_hit_rate() * 100.0;
                printemps::utility::print_info(
                    " -- Evaluation cache hit rate: " +
                        printemps::utility::to_string(HIT_RATE, "%.2f%%") +
                        " (Hits: " + std::to_string(CACHE.cache_hits()) +
                        " / Accesses: " +
                        std::to_string(CACHE.cache_accesses()) + ")",
                    m_option.output.verbose >=
                        printemps::option::verbose::Warning);
            }
        }
        RESULT.solution.write_json_by_name("incumbent.json");
        RESULT.solution.write_solution("incumbent.sol");
        RESULT.status.write_json_by_name("status.json");

        if (m_option.output.is_enabled_store_feasible_solutions) {
            RESULT.feasible_solution_archive.write_solutions_json(
                "feasible.json");
        }

        if (m_argparser.export_json_instance) {
            m_model.json_handler().write(m_model.name() + ".json");
        }
    }

    /*************************************************************************/
    inline void extract_flippable_variable_pairs(void) {
        /**
         * Extract flippable variable pairs.
         */
        printemps::solver::IPSolver solver(&m_model, m_option);
        solver.preprocess();

        printemps::preprocess::IPFlippableVariablePairExtractor extractor(
            solver.model_ptr());
        const auto RESULT = extractor.run(
            m_argparser.minimum_common_element,
            m_option.output.verbose >= printemps::option::verbose::Outer,
            m_option.parallel.is_enabled_preprocess_parallelization,
            m_option.parallel.number_of_threads_preprocess);
        extractor.write_pairs("flip.txt", RESULT);
    }

    /*************************************************************************/
    inline void run(void) {
        if (!m_argparser.extract_flippable_variable_pairs) {
            this->solve();
        } else {
            this->extract_flippable_variable_pairs();
        }
    }

    /*************************************************************************/
    inline const option::Option &option(void) const {
        return m_option;
    }

    /*************************************************************************/
    inline const Argparser &argparser(void) const {
        return m_argparser;
    }
};
}  // namespace printemps::standalone
#endif
/*****************************************************************************/
// END
/*****************************************************************************/