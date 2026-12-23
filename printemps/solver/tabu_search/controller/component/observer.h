/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_OBSERVER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_OBSERVER_H__

namespace printemps::solver::tabu_search::controller::component {
/*****************************************************************************/
struct Observation {
    tabu_search::core::TabuSearchCoreResult tabu_search_result;
    int                                     total_update_status;

    long   total_number_of_inner_iterations;
    long   total_number_of_evaluated_moves;
    double averaged_inner_iteration_speed;
    double averaged_move_evaluation_speed;

    int iteration_after_global_augmented_incumbent_update;

    double current_primal_intensity;
    double previous_primal_intensity;
    double current_dual_intensity;
    double previous_dual_intensity;

    int distance_from_current_solution;
    int distance_from_global_solution;

    bool is_global_augmented_incumbent_updated;
    bool previous_is_feasible_incumbent_updated;
    bool current_is_feasible_incumbent_updated;
    bool is_not_updated;
    bool is_objective_improved;
    bool is_feasibility_improved;
    bool is_improved;
    bool is_inner_stagnation;
    bool is_outer_stagnation;

    /*************************************************************************/
    Observation(void) {
        this->initialize();
    }

    /*************************************************************************/
    void initialize(void) {
        this->tabu_search_result.initialize();
        this->total_update_status = 0;

        this->total_number_of_inner_iterations = 0;
        this->total_number_of_evaluated_moves  = 0;
        this->averaged_inner_iteration_speed   = 0.0;
        this->averaged_move_evaluation_speed   = 0.0;

        this->iteration_after_global_augmented_incumbent_update = 0;

        this->current_primal_intensity  = 0.0;
        this->previous_primal_intensity = 0.0;
        this->current_dual_intensity    = 0.0;
        this->previous_dual_intensity   = 0.0;

        this->distance_from_current_solution = 0;
        this->distance_from_global_solution  = 0;

        this->is_global_augmented_incumbent_updated  = false;
        this->previous_is_feasible_incumbent_updated = false;
        this->current_is_feasible_incumbent_updated  = false;
        this->is_not_updated                         = false;
        this->is_objective_improved                  = false;
        this->is_feasibility_improved                = false;
        this->is_improved                            = false;
        this->is_inner_stagnation                    = false;
        this->is_outer_stagnation                    = false;
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Observer {
   private:
    GlobalState<T_Variable, T_Expression>* m_global_state_ptr;
    option::Option                         m_option;

   public:
    /*************************************************************************/
    Observer(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_global_state_ptr = nullptr;
        m_option.initialize();
    }

    /*************************************************************************/
    inline void setup(GlobalState<T_Variable, T_Expression>* a_global_state_ptr,
                      const option::Option&                  a_OPTION,
                      Observation* a_observation_ptr) {
        this->initialize();
        m_global_state_ptr = a_global_state_ptr;
        m_option           = a_OPTION;

        a_observation_ptr->initialize();
        a_observation_ptr->current_primal_intensity =
            m_global_state_ptr->memory.primal_intensity();
        a_observation_ptr->previous_primal_intensity = 0.0;

        a_observation_ptr->current_dual_intensity =
            m_global_state_ptr->memory.dual_intensity();
        a_observation_ptr->previous_dual_intensity = 0.0;
    }

    /*************************************************************************/
    inline void update(const tabu_search::core::TabuSearchCoreResult& a_RESULT,
                       const double a_TABU_SEARCH_ELAPSED_TIME,
                       const solution::SparseSolution<T_Variable, T_Expression>&
                           a_CURRENT_SOLUTION,
                       const solution::SparseSolution<T_Variable, T_Expression>&
                                    a_GLOBAL_AUGMENTED_INCUMBENT_SOLUTION,
                       const int    a_ITERATION_AFTER_RELAXATION,
                       Observation* a_observation_ptr) {
        PROFILE("update_distance") {
            this->update_distance(a_CURRENT_SOLUTION,
                                  a_GLOBAL_AUGMENTED_INCUMBENT_SOLUTION,
                                  a_observation_ptr);
        }

        PROFILE("update_last_tabu_search_result") {
            this->update_last_tabu_search_result(
                a_RESULT, a_TABU_SEARCH_ELAPSED_TIME, a_observation_ptr);
        }

        PROFILE("update_intensity") {
            this->update_intensity(a_observation_ptr);
        }

        PROFILE("update_is_improved") {
            this->update_is_improved(a_CURRENT_SOLUTION, a_observation_ptr);
        }

        PROFILE("update_is_inner_stagnation") {
            this->update_is_inner_stagnation(a_ITERATION_AFTER_RELAXATION,
                                             a_observation_ptr);
        }

        PROFILE("update_is_outer_stagnation") {
            this->update_is_outer_stagnation(a_observation_ptr);
        }
    }

    /*************************************************************************/
    inline void update_distance(
        const solution::SparseSolution<T_Variable, T_Expression>&
            a_CURRENT_SOLUTION,
        const solution::SparseSolution<T_Variable, T_Expression>&
                     a_GLOBAL_AUGMENTED_INCUMBENT_SOLUTION,
        Observation* a_observation_ptr) const {
        const auto LOCAL_AUGMENTED_INCUMBENT_SOLUTION_SPARSE =
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_sparse_solution(false);

        a_observation_ptr->distance_from_current_solution =
            LOCAL_AUGMENTED_INCUMBENT_SOLUTION_SPARSE.distance(
                a_CURRENT_SOLUTION);

        a_observation_ptr->distance_from_global_solution =
            LOCAL_AUGMENTED_INCUMBENT_SOLUTION_SPARSE.distance(
                a_GLOBAL_AUGMENTED_INCUMBENT_SOLUTION);
    }

    /*************************************************************************/
    inline void update_last_tabu_search_result(
        const tabu_search::core::TabuSearchCoreResult& a_RESULT,
        const double a_TABU_SEARCH_ELAPSED_TIME,
        Observation* a_observation_ptr) const {
        a_observation_ptr->tabu_search_result = a_RESULT;
        a_observation_ptr->is_global_augmented_incumbent_updated =
            (a_observation_ptr->tabu_search_result.total_update_status &
             solution::IncumbentHolderConstant::
                 STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE);

        a_observation_ptr->previous_is_feasible_incumbent_updated =
            a_observation_ptr->current_is_feasible_incumbent_updated;
        a_observation_ptr->current_is_feasible_incumbent_updated =
            (a_observation_ptr->tabu_search_result.total_update_status &
             solution::IncumbentHolderConstant::
                 STATUS_FEASIBLE_INCUMBENT_UPDATE);

        a_observation_ptr->is_not_updated =
            (a_observation_ptr->tabu_search_result.total_update_status ==
             solution::IncumbentHolderConstant::STATUS_NOT_UPDATED);

        if (a_observation_ptr->is_global_augmented_incumbent_updated) {
            a_observation_ptr
                ->iteration_after_global_augmented_incumbent_update = 0;
        } else {
            a_observation_ptr
                ->iteration_after_global_augmented_incumbent_update++;
        }

        a_observation_ptr->total_number_of_inner_iterations +=
            a_RESULT.number_of_iterations;
        a_observation_ptr->total_number_of_evaluated_moves +=
            a_RESULT.number_of_evaluated_moves;

        a_observation_ptr->averaged_inner_iteration_speed =
            a_observation_ptr->total_number_of_inner_iterations /
            a_TABU_SEARCH_ELAPSED_TIME;

        a_observation_ptr->averaged_move_evaluation_speed =
            a_observation_ptr->total_number_of_evaluated_moves /
            a_TABU_SEARCH_ELAPSED_TIME;

        a_observation_ptr->total_update_status |= a_RESULT.total_update_status;
    }

    /*************************************************************************/
    inline void update_intensity(Observation* a_observation_ptr) const {
        a_observation_ptr->previous_primal_intensity =
            a_observation_ptr->current_primal_intensity;
        a_observation_ptr->current_primal_intensity =
            m_global_state_ptr->memory.primal_intensity();

        a_observation_ptr->previous_dual_intensity =
            a_observation_ptr->current_dual_intensity;
        a_observation_ptr->current_dual_intensity =
            m_global_state_ptr->memory.dual_intensity();
    }

    /*************************************************************************/
    inline void update_is_improved(
        const solution::SparseSolution<T_Variable, T_Expression>&
                     a_REFERENCE_SOLUTION,
        Observation* a_observation_ptr) const {
        const auto& LOCAL_AUGMENTED_INCUMBENT_SCORE =
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_score();

        a_observation_ptr->is_objective_improved =
            (LOCAL_AUGMENTED_INCUMBENT_SCORE.objective <
             a_REFERENCE_SOLUTION.objective);

        a_observation_ptr->is_feasibility_improved =
            (LOCAL_AUGMENTED_INCUMBENT_SCORE.total_violation <
             a_REFERENCE_SOLUTION.total_violation);

        a_observation_ptr->is_improved =
            a_observation_ptr->is_objective_improved ||
            a_observation_ptr->is_feasibility_improved;
    }

    /*************************************************************************/
    inline void update_is_inner_stagnation(
        const int    a_ITERATION_AFTER_RELAXATION,
        Observation* a_observation_ptr) const {
        a_observation_ptr->is_inner_stagnation =
            !a_observation_ptr->is_improved &&
            a_ITERATION_AFTER_RELAXATION >
                m_option.penalty.inner_stagnation_threshold;
    }

    /*************************************************************************/
    inline void update_is_outer_stagnation(
        Observation* a_observation_ptr) const {
        a_observation_ptr->is_outer_stagnation =
            a_observation_ptr
                ->iteration_after_global_augmented_incumbent_update >=
            m_option.penalty.outer_stagnation_threshold;
    }
};
}  // namespace printemps::solver::tabu_search::controller::component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
