/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_H__
#define PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_H__

#include "matrix_model/matrix_model.h"
#include "lagrange_dual_core_termination_status.h"
#include "lagrange_dual_core_state.h"
#include "lagrange_dual_core_state_manager.h"
#include "lagrange_dual_core_result.h"

namespace printemps::solver::lagrange_dual::core {
/*****************************************************************************/
class LagrangeDualCore {
   private:
    matrix_model::MatrixModel*           m_instance_ptr;
    std::optional<std::function<bool()>> m_check_interrupt;
    option::Option                       m_option;

    double                  m_initial_step_size;
    double                  m_global_penalty_coefficient;
    bool                    m_has_global_penalty_coefficient;
    bool                    m_has_initial_incumbent_state;
    solution::SolutionScore m_initial_current_score;
    solution::SolutionScore m_global_augmented_incumbent_score;
    double                  m_local_augmented_incumbent_objective;
    double                  m_global_augmented_incumbent_objective;
    double                  m_feasible_incumbent_objective;
    bool                    m_is_all_integer_objective_coefficients;
    double                  m_objective_constant_offset;

    std::vector<std::vector<int>> m_feasible_primals;

    LagrangeDualCoreStateManager m_state_manager;
    LagrangeDualCoreResult       m_result;

    /*************************************************************************/
    inline void preprocess(void) {
        m_feasible_primals.clear();
        m_state_manager.setup(m_instance_ptr, m_option);
        if (m_initial_step_size > 0.0) {
            m_state_manager.set_initial_step_size(m_initial_step_size);
        }
        if (m_has_global_penalty_coefficient) {
            m_state_manager.set_global_penalty_coefficient(
                m_global_penalty_coefficient);
        }
        if (m_has_initial_incumbent_state) {
            m_state_manager.set_initial_incumbent_state(
                m_initial_current_score, m_global_augmented_incumbent_score,
                m_local_augmented_incumbent_objective,
                m_global_augmented_incumbent_objective,
                m_feasible_incumbent_objective);
        }
    }

    /*************************************************************************/
    inline void postprocess(void) {
        m_state_manager.materialize_lagrangian_incumbent();
        m_result = LagrangeDualCoreResult(m_state_manager.state(), m_option);
    }

    /*************************************************************************/
    inline bool satisfy_time_over_terminate_condition(
        const double a_TIME_OFFSET) {
        const auto& STATE  = m_state_manager.state();
        const auto& OPTION = this->m_option;

        if (STATE.elapsed_time > OPTION.lagrange_dual.time_max) {
            m_state_manager.set_termination_status(
                LagrangeDualCoreTerminationStatus::TIME_OVER);
            return true;
        }

        if (OPTION.general.time_max >= 0 &&
            STATE.elapsed_time + a_TIME_OFFSET > OPTION.general.time_max) {
            m_state_manager.set_termination_status(
                LagrangeDualCoreTerminationStatus::TIME_OVER);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_interrupted_terminate_condition(void) {
        if (this->check_interrupt()) {
            m_state_manager.set_termination_status(
                LagrangeDualCoreTerminationStatus::INTERRUPTION);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_iteration_over_terminate_condition(void) {
        const auto& STATE  = m_state_manager.state();
        const auto& OPTION = this->m_option;

        if (STATE.iteration >= OPTION.lagrange_dual.iteration_max) {
            m_state_manager.set_termination_status(
                LagrangeDualCoreTerminationStatus::ITERATION_OVER);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_reach_target_terminate_condition(void) {
        const auto& STATE  = m_state_manager.state();
        const auto& OPTION = this->m_option;

        if (STATE.feasible_incumbent_objective <=
            OPTION.general.target_objective_value) {
            m_state_manager.set_termination_status(
                LagrangeDualCoreTerminationStatus::REACH_TARGET);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_converge_terminate_condition(void) {
        if (m_instance_ptr->number_of_constraints == 0) {
            m_state_manager.set_termination_status(
                LagrangeDualCoreTerminationStatus::CONVERGE);
            return true;
        }

        const auto& STATE  = m_state_manager.state();
        const auto& OPTION = this->m_option;
        if (STATE.queue.size() == OPTION.lagrange_dual.queue_size &&
            STATE.queue.size() > 0) {
            const double QUEUE_MAX = STATE.queue.max();
            const double QUEUE_MIN = STATE.queue.min();
            const double SCALE =
                std::max({1.0, std::fabs(QUEUE_MAX), std::fabs(QUEUE_MIN)});
            if ((QUEUE_MAX - QUEUE_MIN) <
                SCALE * OPTION.lagrange_dual.tolerance) {
                m_state_manager.set_termination_status(
                    LagrangeDualCoreTerminationStatus::CONVERGE);
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_optimal_terminate_condition(void) {
        if (m_option.lagrange_dual.tolerance <= 0.0) {
            return false;
        }

        const auto& STATE = m_state_manager.state();

        if (!STATE.has_lagrangian_incumbent ||
            STATE.feasible_incumbent_objective >=
                solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE) {
            return false;
        }

        double dual_bound = STATE.lagrangian_incumbent;
        if (m_is_all_integer_objective_coefficients) {
            dual_bound = utility::ceil_with_offset(
                dual_bound, m_objective_constant_offset, constant::EPSILON);
        }

        if (STATE.feasible_incumbent_objective <=
            dual_bound + constant::EPSILON) {
            m_state_manager.set_termination_status(
                LagrangeDualCoreTerminationStatus::OPTIMAL);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline void print_table_header(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        utility::print(
            "---------+------------+-----------+----------------------+--------"
            "--------------",
            true);
        utility::print(
            "Iteration| Lagrangian | Step Size |   Current Solution   |"
            "  Incumbent Solution ",
            true);
        utility::print(
            "         |            |           |   Objective (Viol.)  | "
            "  Objective (Viol.)  ",
            true);
        utility::print(
            "---------+------------+-----------+----------------------+--------"
            "--------------",
            true);
    }

    /*************************************************************************/
    inline void print_table_initial(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        const auto&  STATE = m_state_manager.state();
        const double SIGN  = m_instance_ptr->is_minimization ? 1.0 : -1.0;

        const auto& CURRENT_SOLUTION_SCORE = STATE.current_solution_score;
        const auto& INCUMBENT_SOLUTION_SCORE =
            STATE.global_augmented_incumbent_score;

        std::string color_current_feasible_begin   = "";
        std::string color_current_feasible_end     = "";
        std::string color_incumbent_feasible_begin = "";
        std::string color_incumbent_feasible_end   = "";

        if (utility::is_styling_enabled()) {
            if (CURRENT_SOLUTION_SCORE.is_feasible) {
                color_current_feasible_begin = constant::CYAN;
                color_current_feasible_end   = constant::NO_COLOR;
            }

            if (INCUMBENT_SOLUTION_SCORE.is_feasible) {
                color_incumbent_feasible_begin = constant::CYAN;
                color_incumbent_feasible_end   = constant::NO_COLOR;
            }
        }

        std::printf(  //
            " INITIAL |  %9.2e | %9.2e | %9.2e %s(%8.2e)%s | %9.2e "
            "%s(%8.2e)%s\n",
            STATE.lagrangian * SIGN, STATE.step_size,
            CURRENT_SOLUTION_SCORE.objective * SIGN,
            color_current_feasible_begin.c_str(),
            CURRENT_SOLUTION_SCORE.is_feasible
                ? 0.0
                : CURRENT_SOLUTION_SCORE.total_violation,  //
            color_current_feasible_end.c_str(),
            INCUMBENT_SOLUTION_SCORE.objective * SIGN,
            color_incumbent_feasible_begin.c_str(),
            std::max(INCUMBENT_SOLUTION_SCORE.total_violation, 0.0),
            color_incumbent_feasible_end.c_str());
    }

    /*************************************************************************/
    inline void print_table_body(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        const auto&  STATE = m_state_manager.state();
        const double SIGN  = m_instance_ptr->is_minimization ? 1.0 : -1.0;

        const auto& CURRENT_SOLUTION_SCORE = STATE.current_solution_score;
        const auto& INCUMBENT_SOLUTION_SCORE =
            STATE.global_augmented_incumbent_score;

        char mark_current                    = ' ';
        char mark_global_augmented_incumbent = ' ';

        if (STATE.update_status &  //
            solution::IncumbentHolderConstant::
                STATUS_FEASIBLE_INCUMBENT_UPDATE) {
            mark_current                    = '*';
            mark_global_augmented_incumbent = '*';
        } else if (STATE.update_status &  //
                   solution::IncumbentHolderConstant::
                       STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
            mark_current                    = '#';
            mark_global_augmented_incumbent = '#';
        }

        std::string color_current_feasible_begin   = "";
        std::string color_current_feasible_end     = "";
        std::string color_incumbent_feasible_begin = "";
        std::string color_incumbent_feasible_end   = "";
        std::string color_incumbent_update_begin   = "";
        std::string color_incumbent_update_end     = "";

        if (utility::is_styling_enabled()) {
            if (CURRENT_SOLUTION_SCORE.is_feasible) {
                color_current_feasible_begin = constant::CYAN;
                color_current_feasible_end   = constant::NO_COLOR;
            }

            if (INCUMBENT_SOLUTION_SCORE.is_feasible) {
                color_incumbent_feasible_begin = constant::CYAN;
                color_incumbent_feasible_end   = constant::NO_COLOR;
            }

            if (STATE.update_status &  //
                solution::IncumbentHolderConstant::
                    STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
                color_current_feasible_begin = constant::YELLOW;
                color_current_feasible_end   = constant::NO_COLOR;

                color_incumbent_feasible_begin = constant::YELLOW;
                color_incumbent_feasible_end   = constant::NO_COLOR;

                color_incumbent_update_begin = constant::YELLOW;
                color_incumbent_update_end   = constant::NO_COLOR;
            }
        }

        std::printf(  //
            "%s |  %9.2e | %9.2e |%s%c%9.2e%s %s(%8.2e)%s |%s%c%9.2e%s "
            "%s(%8.2e)%s\n",
            utility::int_format(STATE.iteration, 8).c_str(),  //
            STATE.lagrangian * SIGN,                          //
            STATE.step_size,                                  //
            color_incumbent_update_begin.c_str(),
            mark_current,  //
            CURRENT_SOLUTION_SCORE.objective * SIGN,
            color_incumbent_update_end.c_str(),
            color_current_feasible_begin.c_str(),
            CURRENT_SOLUTION_SCORE.is_feasible
                ? 0.0
                : CURRENT_SOLUTION_SCORE.total_violation,
            color_current_feasible_end.c_str(),  //
            color_incumbent_update_begin.c_str(),
            mark_global_augmented_incumbent,
            INCUMBENT_SOLUTION_SCORE.objective * SIGN,
            color_incumbent_update_end.c_str(),
            color_incumbent_feasible_begin.c_str(),
            std::max(INCUMBENT_SOLUTION_SCORE.total_violation, 0.0),
            color_incumbent_feasible_end.c_str());
    }

    /*************************************************************************/
    inline void print_table_footer(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }
        utility::print(
            "---------+------------+-----------+----------------------+--------"
            "--------------",
            true);
        utility::print_info(  //
            " -- *: Feasible incumbent solution was updated.", true);
        utility::print_info(  //
            " -- #: Global incumbent solution was updated.", true);
        utility::print_single_line(true);
    }

   public:
    /*************************************************************************/
    LagrangeDualCore(void) {
        this->initialize();
    }

    /*************************************************************************/
    LagrangeDualCore(
        matrix_model::MatrixModel*                  a_instance_ptr,
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,
        const option::Option&                       a_OPTION) {
        this->setup(a_instance_ptr, a_CHECK_INTERRUPT, a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_instance_ptr = nullptr;
        m_check_interrupt.reset();
        m_option.initialize();

        m_initial_step_size                = 0.0;
        m_global_penalty_coefficient       = 0.0;
        m_has_global_penalty_coefficient   = false;
        m_has_initial_incumbent_state      = false;
        m_initial_current_score            = solution::SolutionScore();
        m_global_augmented_incumbent_score = solution::SolutionScore();
        m_local_augmented_incumbent_objective =
            solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE;
        m_global_augmented_incumbent_objective =
            solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE;
        m_feasible_incumbent_objective =
            solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE;
        m_is_all_integer_objective_coefficients = false;
        m_objective_constant_offset             = 0.0;

        m_feasible_primals.clear();

        m_state_manager.initialize();
        m_result.initialize();
    }

    /*************************************************************************/
    inline void setup(
        matrix_model::MatrixModel*                  a_instance_ptr,
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,
        const option::Option&                       a_OPTION) {
        this->initialize();

        m_instance_ptr    = a_instance_ptr;
        m_check_interrupt = a_CHECK_INTERRUPT;
        m_option          = a_OPTION;
    }

    /*************************************************************************/
    inline void set_initial_step_size(const double a_INITIAL_STEP_SIZE) {
        m_initial_step_size = a_INITIAL_STEP_SIZE;
    }

    /*************************************************************************/
    inline void set_global_penalty_coefficient(
        const double a_GLOBAL_PENALTY_COEFFICIENT) {
        m_global_penalty_coefficient     = a_GLOBAL_PENALTY_COEFFICIENT;
        m_has_global_penalty_coefficient = true;
    }

    /*************************************************************************/
    inline void set_initial_incumbent_state(
        const solution::SolutionScore& a_INITIAL_CURRENT_SCORE,
        const solution::SolutionScore& a_GLOBAL_AUGMENTED_INCUMBENT_SCORE,
        const double                   a_LOCAL_AUGMENTED_INCUMBENT_OBJECTIVE,
        const double                   a_GLOBAL_AUGMENTED_INCUMBENT_OBJECTIVE,
        const double                   a_FEASIBLE_INCUMBENT_OBJECTIVE) {
        m_initial_current_score            = a_INITIAL_CURRENT_SCORE;
        m_global_augmented_incumbent_score = a_GLOBAL_AUGMENTED_INCUMBENT_SCORE;
        m_local_augmented_incumbent_objective =
            a_LOCAL_AUGMENTED_INCUMBENT_OBJECTIVE;
        m_global_augmented_incumbent_objective =
            a_GLOBAL_AUGMENTED_INCUMBENT_OBJECTIVE;
        m_feasible_incumbent_objective = a_FEASIBLE_INCUMBENT_OBJECTIVE;
        m_has_initial_incumbent_state  = true;
    }

    /*************************************************************************/
    inline void set_objective_integrality(
        const bool   a_IS_ALL_INTEGER_OBJECTIVE_COEFFICIENTS,
        const double a_OBJECTIVE_CONSTANT_OFFSET) {
        m_is_all_integer_objective_coefficients =
            a_IS_ALL_INTEGER_OBJECTIVE_COEFFICIENTS;
        m_objective_constant_offset = a_OBJECTIVE_CONSTANT_OFFSET;
    }

    /*************************************************************************/
    inline void run(const double a_TIME_OFFSET = 0.0) {
        utility::TimeKeeper time_keeper;
        time_keeper.set_start_time();

        const auto& STATE = m_state_manager.state();

        PROFILE("preprocess") {
            this->preprocess();
        }

        utility::print_single_line(m_option.output.verbose >=
                                   option::verbose::Outer);
        utility::print_message(
            "Lagrange dual starts.",
            m_option.output.verbose >= option::verbose::Outer);

        this->print_table_header(m_option.output.verbose >=
                                 option::verbose::Inner);
        this->print_table_initial(m_option.output.verbose >=
                                  option::verbose::Inner);

        const int LOG_INTERVAL =
            std::max(m_option.lagrange_dual.log_interval, 1);

        m_state_manager.reset_iteration();

        PROFILE("iterations") {
            while (true) {
                m_state_manager.set_elapsed_time(time_keeper.clock());

                if (this->satisfy_interrupted_terminate_condition()) {
                    break;
                }

                if (this->satisfy_time_over_terminate_condition(
                        a_TIME_OFFSET)) {
                    break;
                }

                if (this->satisfy_iteration_over_terminate_condition()) {
                    break;
                }

                if (this->satisfy_reach_target_terminate_condition()) {
                    break;
                }

                m_state_manager.update();

                if (m_option.output.is_enabled_store_feasible_solutions &&
                    STATE.current_solution_score.is_feasible) {
                    m_feasible_primals.push_back(
                        m_state_manager.export_current_primal_solution());
                }

                if ((STATE.iteration % LOG_INTERVAL) == 0 ||
                    STATE.update_status > 1) {
                    this->print_table_body(m_option.output.verbose >=
                                           option::verbose::Inner);
                }

                if (this->satisfy_converge_terminate_condition()) {
                    break;
                }

                if (this->satisfy_optimal_terminate_condition()) {
                    break;
                }

                m_state_manager.next_iteration();
            }
        }

        this->print_table_footer(m_option.output.verbose >=
                                 option::verbose::Inner);

        m_state_manager.set_elapsed_time(time_keeper.clock());
        PROFILE("postprocess") {
            this->postprocess();
        }
    }

    /*************************************************************************/
    inline const std::vector<std::vector<int>>& feasible_primals(void) const {
        return m_feasible_primals;
    }

    /*************************************************************************/
    inline bool check_interrupt(void) const {
        return m_check_interrupt.has_value() && m_check_interrupt.value()();
    }

    /*************************************************************************/
    inline const LagrangeDualCoreResult& result(void) const {
        return m_result;
    }
};

}  // namespace printemps::solver::lagrange_dual::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
