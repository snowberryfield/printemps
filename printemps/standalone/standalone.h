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
    ArgParser           m_argparser;
    mip::MIP            m_mip;
    opb::OPB            m_opb;
    wcnf::WCNF          m_wcnf;
    model::IPModel      m_model;
    option::Option      m_option;
    utility::TimeKeeper m_time_keeper;
    bool                m_should_run;
    int                 m_exit_code;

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
        m_mip.initialize();
        m_opb.initialize();
        m_wcnf.initialize();
        m_model.initialize();
        m_option.initialize();
        m_time_keeper.initialize();
        m_should_run = false;
        m_exit_code  = 0;
    }

    /*************************************************************************/
    inline void setup(const int argc, const char *argv[]) {
        if (argc <= 1 || argv[1] == nullptr) {
            /**
             * If no argument is specified, display usage and skip execution.
             */
            if (argc > 0 && argv[0] != nullptr) {
                const std::string PROGRAM_PATH(argv[0]);
                const auto        POSITION = PROGRAM_PATH.find_last_of("/\\");
                m_argparser.set_program_name(
                    POSITION == std::string::npos
                        ? PROGRAM_PATH
                        : PROGRAM_PATH.substr(POSITION + 1));
            }
            m_argparser.print_usage();
            m_should_run = false;
            m_exit_code  = 1;
            return;
        }

        m_time_keeper.set_start_time();

        /**
         * Parse the command line arguments.
         */
        const auto STATUS = m_argparser.parse(argc, argv);
        if (STATUS == ArgParser::ParseStatus::HelpRequested) {
            m_argparser.print_usage();
            m_should_run = false;
            m_exit_code  = 0;
            return;
        }
        if (STATUS == ArgParser::ParseStatus::VersionRequested) {
            m_argparser.print_version();
            m_should_run = false;
            m_exit_code  = 0;
            return;
        }

        const auto &CONFIGURATION = m_argparser.configuration();

        /**
         * Read the specified instance file and convert to the model.
         */
        const std::string EXTENSION = printemps::utility::extract_extension(
            CONFIGURATION.instance_file_name);

        if (EXTENSION == "mps" || EXTENSION == "lp") {
            m_mip.read(CONFIGURATION.instance_file_name);
            m_model.mip_handler().import(
                m_mip, CONFIGURATION.accept_continuous_variables);
        } else if (EXTENSION == "opb" || EXTENSION == "wbo" ||
                   EXTENSION == "pb") {
            m_opb.read_opb(CONFIGURATION.instance_file_name);
            m_model.opb_handler().import(m_opb);
        } else if (EXTENSION == "wcnf") {
            m_wcnf.read_wcnf(CONFIGURATION.instance_file_name);
            m_model.wcnf_handler().import(m_wcnf);
        } else {
            throw std::runtime_error(printemps::utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The specified instance file format is not supported."));
        }

        m_model.set_name(
            printemps::utility::base_name(CONFIGURATION.instance_file_name));

        if (CONFIGURATION.explicit_is_minimization.has_value()) {
            m_model.set_is_minimization(
                *CONFIGURATION.explicit_is_minimization);
        }

        /**
         * If the option file is given, the option values specified in the file
         * will be used for the calculation. Otherwise, the default values will
         * be used.
         */
        bool is_specified_iteration_max_in_file = false;
        bool is_specified_time_max_in_file      = false;

        if (!CONFIGURATION.option_file_name.empty()) {
            m_option.setup(CONFIGURATION.option_file_name);
            const auto OPTION_OBJECT =
                utility::json::read_json_object(CONFIGURATION.option_file_name);
            if (OPTION_OBJECT.find("general")) {
                const auto &GENERAL_OBJECT =
                    std::any_cast<const utility::json::JsonObject &>(
                        OPTION_OBJECT.at("general"));
                is_specified_time_max_in_file = GENERAL_OBJECT.find("time_max");
            }
            if (OPTION_OBJECT.find("tabu_search")) {
                const auto &TABU_SEARCH_OBJECT =
                    std::any_cast<const utility::json::JsonObject &>(
                        OPTION_OBJECT.at("tabu_search"));
                is_specified_iteration_max_in_file =
                    TABU_SEARCH_OBJECT.find("outer_iteration_max");
            }
        }

        /**
         * Apply direct CLI option overrides (--<section>.<key> VALUE).
         */
        if (!CONFIGURATION.option_overrides.empty()) {
            auto option_json = m_option.to_json();
            for (const auto &override_item : CONFIGURATION.option_overrides) {
                auto &section_json = std::any_cast<utility::json::JsonObject &>(
                    option_json[override_item.section]);
                section_json[override_item.key] = override_item.typed_value;
                if (override_item.section == "tabu_search" &&
                    override_item.key == "outer_iteration_max") {
                    is_specified_iteration_max_in_file = true;
                }
                if (override_item.section == "general" &&
                    override_item.key == "time_max") {
                    is_specified_time_max_in_file = true;
                }
            }
            try {
                m_option.setup(option_json);
            } catch (const std::out_of_range &) {
                throw std::runtime_error(
                    printemps::utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Invalid enum value specified in CLI option "
                        "override."));
            }
        }

        if (CONFIGURATION.iteration_max.has_value()) {
            m_option.tabu_search.outer_iteration_max =
                *CONFIGURATION.iteration_max;
        }
        if (CONFIGURATION.time_max.has_value()) {
            m_option.general.time_max = *CONFIGURATION.time_max;
        }

        /**
         * If only one of iteration_max or time_max is specified (via option
         * file, CLI option override, or shortcut flag -k/-t), make the other
         * unlimited (-1).
         */
        const bool IS_SPECIFIED_ITERATION_MAX =
            is_specified_iteration_max_in_file ||
            CONFIGURATION.iteration_max.has_value();
        const bool IS_SPECIFIED_TIME_MAX =
            is_specified_time_max_in_file ||
            CONFIGURATION.time_max.has_value();

        if (IS_SPECIFIED_ITERATION_MAX && !IS_SPECIFIED_TIME_MAX) {
            m_option.general.time_max = -1.0;
        } else if (!IS_SPECIFIED_ITERATION_MAX && IS_SPECIFIED_TIME_MAX) {
            m_option.tabu_search.outer_iteration_max = -1;
        }
        if (CONFIGURATION.verbose.has_value()) {
            m_option.output.verbose = *CONFIGURATION.verbose;
        }
        if (CONFIGURATION.number_of_threads.has_value()) {
            m_option.parallel.number_of_threads_move_evaluation =
                *CONFIGURATION.number_of_threads;
            m_option.parallel.number_of_threads_cdcl =
                *CONFIGURATION.number_of_threads;
            m_option.parallel.number_of_threads_preprocess =
                *CONFIGURATION.number_of_threads;
#ifdef _OPENMP
            if (*CONFIGURATION.number_of_threads > 0) {
                omp_set_num_threads(*CONFIGURATION.number_of_threads);
            }
#endif
        }
        if (CONFIGURATION.seed.has_value()) {
            m_option.general.seed = *CONFIGURATION.seed;
        }

        /**
         * If the mutable variable file is given, only the variables listed in
         * the file can be changed.
         */
        if (!CONFIGURATION.mutable_variable_file_name.empty()) {
            const auto MUTABLE_VARIABLE_NAMES = printemps::helper::read_names(
                CONFIGURATION.mutable_variable_file_name);
            m_model.initial_solution_handler().unfix_variables(
                MUTABLE_VARIABLE_NAMES);
        }

        /**
         * If the fixed variable file is given, the values of the variables will
         * be fixed at the specified values.
         */
        if (!CONFIGURATION.fixed_variable_file_name.empty()) {
            auto fixed_variables_and_values =
                printemps::helper::read_names_and_values(
                    CONFIGURATION.fixed_variable_file_name);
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
        if (!CONFIGURATION.selection_constraint_file_name.empty()) {
            const auto SELECTION_CONSTRAINT_NAMES =
                printemps::helper::read_names(
                    CONFIGURATION.selection_constraint_file_name);
            m_model.builder().setup_user_defined_selection_constraints(
                SELECTION_CONSTRAINT_NAMES);
        }

        /**
         * If the flippable variable pair file is given, register 2-flip moves
         * and activate two-flip neighborhood moves.
         */
        if (!CONFIGURATION.flippable_variable_pair_file_name.empty()) {
            const auto VARIABLE_NAME_PAIRS = printemps::helper::read_name_pairs(
                CONFIGURATION.flippable_variable_pair_file_name);
            m_option.neighborhood.is_enabled_two_flip_move = true;
            m_model.builder().setup_flippable_variable_ptr_pairs(
                VARIABLE_NAME_PAIRS);
        }

        /**
         * If the initial solution file is given, the values of the variables in
         * the file will be used as the initial values. Otherwise, the default
         * values will be used.
         */
        if (!CONFIGURATION.initial_solution_file_name.empty()) {
            auto initial_solution = printemps::helper::read_names_and_values(
                CONFIGURATION.initial_solution_file_name);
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
        m_should_run = true;
        m_exit_code  = 0;
    }

    /*************************************************************************/
    inline void solve(void) {
        const auto &CONFIGURATION = m_argparser.configuration();

        /**
         * Run the solver with callback function
         */
        printemps::solver::IPSolver solver;

        if (CONFIGURATION.include_instance_loading_time) {
            solver.setup(&m_model, m_option, m_time_keeper);
        } else {
            solver.setup(&m_model, m_option);
        }
        solver.set_check_interrupt([]() { return interrupted; });

        std::unique_ptr<printemps::utility::profiler::Profiler> profiler;
        if (CONFIGURATION.is_enabled_profile) {
            profiler =
                std::make_unique<printemps::utility::profiler::Profiler>();
            printemps::utility::profiler::set_active_profiler(profiler.get());
        }

        const auto RESULT = solver.solve();

        if (CONFIGURATION.is_enabled_profile && profiler != nullptr) {
            profiler->write_json("profile.json");
            printemps::utility::profiler::set_active_profiler(nullptr);
            if (m_option.output.verbose >=
                printemps::option::verbose::Minimal) {
                printemps::utility::print_single_line(true);
                printemps::utility::print("# Profiling report", true);
                std::cout << profiler->create_report_table() << std::endl;
            }
        }

        const bool IS_ENABLED_SUMMARY =
            m_option.output.verbose >= printemps::option::verbose::Minimal;

        utility::print_single_line(IS_ENABLED_SUMMARY);

        if (RESULT.status.is_proven_infeasible()) {
            printemps::utility::print_info(
                " -- Status: INFEASIBLE (No feasible solution exists)",
                IS_ENABLED_SUMMARY);
        } else {
            if (RESULT.solution.is_feasible()) {
                printemps::utility::print_info(
                    " -- Status: " +
                        solver::TerminationStatusInverseMap.at(
                            RESULT.solution.termination_status()) +
                        " (Feasible solution found)",
                    IS_ENABLED_SUMMARY);
            } else {
                printemps::utility::print_info(
                    " -- Status: " +
                        solver::TerminationStatusInverseMap.at(
                            RESULT.solution.termination_status()) +
                        " (No feasible solution found)",
                    IS_ENABLED_SUMMARY);
            }

            printemps::utility::print_info(
                " -- Objective: " + std::to_string(RESULT.solution.objective()),
                IS_ENABLED_SUMMARY);

            printemps::utility::print_info(
                " -- Total violation: " +
                    std::to_string(RESULT.solution.total_violation()),
                IS_ENABLED_SUMMARY);

            if (m_model.neighborhood().is_cache_enabled()) {
                const auto  &CACHE = m_model.neighborhood().evaluation_cache();
                const double HIT_RATE = CACHE.cache_hit_rate() * 100.0;
                printemps::utility::print_info(
                    " -- Evaluation cache hit rate: " +
                        printemps::utility::to_string(HIT_RATE, "%.2f%%"),
                    IS_ENABLED_SUMMARY);
            }
        }
        RESULT.solution.write_json_by_name("incumbent.json");
        RESULT.solution.write_solution("incumbent.sol");
        RESULT.status.write_json_by_name("status.json");

        if (m_option.output.is_enabled_store_feasible_solutions) {
            RESULT.feasible_solution_archive.write_solutions_json(
                "feasible.json");
        }

        if (CONFIGURATION.export_json_instance) {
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
            m_argparser.configuration().minimum_common_element,
            m_option.output.verbose >= printemps::option::verbose::Outer,
            m_option.parallel.is_enabled_preprocess_parallelization,
            m_option.parallel.number_of_threads_preprocess);
        extractor.write_pairs("flip.txt", RESULT);
    }

    /*************************************************************************/
    inline int run(void) {
        if (!m_should_run) {
            return m_exit_code;
        }
        if (!m_argparser.configuration().extract_flippable_variable_pairs) {
            this->solve();
        } else {
            this->extract_flippable_variable_pairs();
        }
        return m_exit_code;
    }

    /*************************************************************************/
    inline const option::Option &option(void) const noexcept {
        return m_option;
    }

    /*************************************************************************/
    inline const ArgParser &argparser(void) const noexcept {
        return m_argparser;
    }

    /*************************************************************************/
    inline const StandaloneConfiguration &configuration(void) const noexcept {
        return m_argparser.configuration();
    }

    /*************************************************************************/
    inline bool should_run(void) const noexcept {
        return m_should_run;
    }

    /*************************************************************************/
    inline int exit_code(void) const noexcept {
        return m_exit_code;
    }
};
}  // namespace printemps::standalone
#endif
/*****************************************************************************/
// END
/*****************************************************************************/