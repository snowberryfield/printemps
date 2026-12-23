/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_LOGGER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_LOGGER_H__

namespace printemps::solver::tabu_search::controller {
template <class T_Variable, class T_Expression>
class TabuSearchController;
}  // namespace printemps::solver::tabu_search::controller

namespace printemps::solver::tabu_search::controller::component {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Logger {
   private:
    std::string   m_file_name;
    std::ofstream m_ofstream;

    TabuSearchController<T_Variable, T_Expression>      *m_controller_ptr;
    TabuSearchControllerState<T_Variable, T_Expression> *m_state_ptr;

    /*************************************************************************/
    Logger(const Logger &)            = delete;
    Logger &operator=(const Logger &) = delete;

   public:
    /*************************************************************************/
    Logger(void) {
        this->initialize();
    }

    /*************************************************************************/
    Logger(const std::string                              &a_FILE_NAME,
           TabuSearchController<T_Variable, T_Expression> *a_controller_ptr,
           TabuSearchControllerState<T_Variable, T_Expression> *a_state_ptr,
           const bool a_IS_APPEND = false) {
        this->setup(a_FILE_NAME, a_controller_ptr, a_state_ptr, a_IS_APPEND);
    }

    /*************************************************************************/
    inline void initialize(void) {
        if (m_ofstream.is_open()) {
            m_ofstream.close();
        }

        m_controller_ptr = nullptr;
        m_state_ptr      = nullptr;
    }

    /*************************************************************************/
    inline void setup(
        const std::string                                   &a_FILE_NAME,
        TabuSearchController<T_Variable, T_Expression>      *a_controller_ptr,
        TabuSearchControllerState<T_Variable, T_Expression> *a_state_ptr,
        const bool a_IS_APPEND = false) {
        this->initialize();
        m_file_name = a_FILE_NAME;
        if (a_IS_APPEND) {
            m_ofstream.open(a_FILE_NAME, std::ios::out | std::ios::app);
        } else {
            m_ofstream.open(a_FILE_NAME, std::ios::out | std::ios::trunc);
        }

        m_controller_ptr = a_controller_ptr;
        m_state_ptr      = a_state_ptr;
    }

    /*************************************************************************/
    inline void write_instance_info(void) {
        auto model_ptr = m_controller_ptr->model_ptr();
        m_ofstream << "#instance_name: " << model_ptr->name() << '\n';
        m_ofstream << "#number_of_variables: "
                   << model_ptr->reference().number_of_variables() << '\n';
        m_ofstream << "#number_of_constraints: "
                   << model_ptr->reference().number_of_constraints() << '\n';
    }

    /*************************************************************************/
    inline void write_header(void) {
        m_ofstream                                           //
            << "#iteration "                                 //
            << "cumulative_iteration "                       //
            << "tabu_search_run_count "                      //
            << "has_other_solver_since_last_tabu_search "    //
            << "elapsed_time "                               //
            << "averaged_inner_iteration_speed "             //
            << "averaged_move_evaluation_speed "             //
            << "local_objective "                            //
            << "local_violation "                            //
            << "global_objective "                           //
            << "global_violation "                           //
            << "primal_intensity "                           //
            << "dual_intensity "                             //
            << "performance "                                //
            << "update_status "                              //
            << "distance_from_current_solution "             //
            << "distance_from_global_solution "              //
            << "employing_local_solution_flag "              //
            << "employing_global_solution_flag "             //
            << "employing_previous_solution_flag "           //
            << "is_enabled_penalty_coefficient_relaxing "    //
            << "is_enabled_penalty_coefficient_tightening "  //
            << "penalty_coefficient_reset_flag "             //
            << "penalty_coefficient_relaxing_rate "          //
            << "penalty_coefficient_tightening_rate "        //
            << "is_enabled_forcibly_initial_modification "   //
            << "number_of_initial_modification "             //
            << "initial_tabu_tenure "                        //
            << "number_of_threads_move_evaluation "          //
            << "averaged_number_of_threads_move_evaluation"  //
            << '\n';                                         //
    }

    /*************************************************************************/
    inline void write_log(void) {
        if (!m_ofstream.is_open()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "This log file " + m_file_name + " is not opened."));
        }
        auto  global_state_ptr = m_controller_ptr->global_state_ptr();
        auto &global_incumbent = global_state_ptr->incumbent_holder
                                     .global_augmented_incumbent_score();
        auto &local_incumbent = global_state_ptr->incumbent_holder
                                    .local_augmented_incumbent_score();

        const auto &STATE = *m_state_ptr;

        bool employing_local_solution_flag =
            STATE.strategy.initial_solution_mode == InitialSolutionMode::Local;
        bool employing_global_solution_flag =
            STATE.strategy.initial_solution_mode == InitialSolutionMode::Global;
        bool employing_previous_solution_flag =
            STATE.strategy.initial_solution_mode ==
            InitialSolutionMode::Previous;

        bool is_enabled_penalty_coefficient_relaxing =
            STATE.strategy.penalty_coefficient_update_mode ==
            PenaltyCoefficientUpdateMode::Relax;
        bool is_enabled_penalty_coefficient_tightening =
            STATE.strategy.penalty_coefficient_update_mode ==
            PenaltyCoefficientUpdateMode::Tighten;
        bool penalty_coefficient_reset_flag =
            STATE.strategy.penalty_coefficient_update_mode ==
            PenaltyCoefficientUpdateMode::Reset;

        const auto &STATISTICS = global_state_ptr->execution_statistics;
        const long  CUMULATIVE_ITERATION =
            STATISTICS.number_of_tabu_search_outer_iterations + STATE.iteration;
        const int TABU_SEARCH_RUN_COUNT =
            std::max(1, STATISTICS.number_of_tabu_search_runs);
        const bool HAS_OTHER_SOLVER =
            STATISTICS.has_other_solver_since_last_tabu_search;

        m_ofstream                                                      //
            << STATE.iteration << " "                                   //
            << CUMULATIVE_ITERATION << " "                              //
            << TABU_SEARCH_RUN_COUNT << " "                             //
            << HAS_OTHER_SOLVER << " "                                  //
            << STATE.total_elapsed_time << " "                          //
            << STATE.observation.averaged_inner_iteration_speed << " "  //
            << STATE.observation.averaged_move_evaluation_speed << " "  //
            << local_incumbent.objective << " "                         //
            << local_incumbent.total_violation << " "                   //
            << global_incumbent.objective << " "                        //
            << global_incumbent.total_violation << " "                  //
            << STATE.observation.current_primal_intensity << " "        //
            << STATE.observation.current_dual_intensity << " "          //
            << STATE.observation.tabu_search_result.performance << " "  //
            << STATE.observation.tabu_search_result.total_update_status
            << " "                                                       //
            << STATE.observation.distance_from_current_solution << " "   //
            << STATE.observation.distance_from_global_solution << " "    //
            << employing_local_solution_flag << " "                      //
            << employing_global_solution_flag << " "                     //
            << employing_previous_solution_flag << " "                   //
            << is_enabled_penalty_coefficient_relaxing << " "            //
            << is_enabled_penalty_coefficient_tightening << " "          //
            << penalty_coefficient_reset_flag << " "                     //
            << STATE.penalty.penalty_coefficient_relaxing_rate << " "    //
            << STATE.penalty.penalty_coefficient_tightening_rate << " "  //
            << STATE.strategy.is_enabled_forcibly_initial_modification
            << " "                                                            //
            << STATE.option.number_of_initial_modification << " "             //
            << STATE.option.initial_tabu_tenure << " "                        //
            << STATE.thread_count.number_of_threads_move_evaluation << " "    //
            << STATE.thread_count.averaged_number_of_threads_move_evaluation  //
            << '\n';
    }
};
}  // namespace printemps::solver::tabu_search::controller::component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
