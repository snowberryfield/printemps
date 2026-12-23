/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLUTION_INCUMBENT_HOLDER_H__
#define PRINTEMPS_SOLUTION_INCUMBENT_HOLDER_H__

namespace printemps::solution {
/*****************************************************************************/
struct IncumbentHolderConstant {
    static constexpr bool   DEFAULT_IS_FOUND_FEASIBLE_SOLUTION      = false;
    static constexpr double DEFAULT_OBJECTIVE                       = HUGE_VALF;
    static constexpr double DEFAULT_DUAL_BOUND                      = 0.0;
    static constexpr int    STATUS_NOT_UPDATED                      = 0;
    static constexpr int    STATUS_LOCAL_AUGMENTED_INCUMBENT_UPDATE = 1;
    static constexpr int    STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE = 2;
    static constexpr int    STATUS_FEASIBLE_INCUMBENT_UPDATE         = 4;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class IncumbentHolder {
   private:
    bool m_is_found_feasible_solution;

    mutable DenseSolution<T_Variable, T_Expression>
        m_local_augmented_incumbent_solution;
    mutable DenseSolution<T_Variable, T_Expression>
        m_global_augmented_incumbent_solution;
    mutable DenseSolution<T_Variable, T_Expression>
        m_feasible_incumbent_solution;

    double m_dual_bound;

    /**
     * following double-type members contain incumbent objective values as
     * minimization problems
     */
    double m_local_augmented_incumbent_objective;
    double m_global_augmented_incumbent_objective;
    double m_feasible_incumbent_objective;

    SolutionScore m_local_augmented_incumbent_score;
    SolutionScore m_global_augmented_incumbent_score;
    SolutionScore m_feasible_incumbent_score;

    model::Model<T_Variable, T_Expression> *m_model_ptr;

    std::vector<T_Variable>             m_base_variables;
    std::unordered_map<int, T_Variable> m_current_diff;
    std::unordered_map<int, T_Variable> m_local_augmented_incumbent_diff;
    std::unordered_map<int, T_Variable> m_global_augmented_incumbent_diff;
    std::unordered_map<int, T_Variable> m_feasible_incumbent_diff;

    mutable std::vector<T_Variable> m_local_augmented_incumbent_variables;
    mutable std::vector<T_Variable> m_global_augmented_incumbent_variables;
    mutable std::vector<T_Variable> m_feasible_incumbent_variables;

    mutable bool m_is_dirty_local_augmented_incumbent_variables;
    mutable bool m_is_dirty_global_augmented_incumbent_variables;
    mutable bool m_is_dirty_feasible_incumbent_variables;

    mutable bool m_is_dirty_local_augmented_incumbent_solution;
    mutable bool m_is_dirty_global_augmented_incumbent_solution;
    mutable bool m_is_dirty_feasible_incumbent_solution;

    /*************************************************************************/
    inline void restore_variable_values(
        model::Model<T_Variable, T_Expression> *a_model_ptr,
        const std::vector<T_Variable>          &a_VALUES) const {
        const auto &VARIABLE_PTRS =
            a_model_ptr->reference().variable.variable_ptrs;
        const int NUMBER_OF_VARIABLES = VARIABLE_PTRS.size();
        for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
            VARIABLE_PTRS[i]->set_value_if_mutable(a_VALUES[i]);
        }
    }

    /*************************************************************************/
    inline void materialize_solution(
        const std::vector<T_Variable>           &a_INCUMBENT_VALUES,
        DenseSolution<T_Variable, T_Expression> *a_solution_ptr,
        bool                                    *a_is_dirty_ptr) const {
        if (!(*a_is_dirty_ptr) || m_model_ptr == nullptr ||
            a_INCUMBENT_VALUES.empty()) {
            *a_is_dirty_ptr = false;
            return;
        }

        if (!m_is_dirty_local_augmented_incumbent_solution &&
            a_solution_ptr != &m_local_augmented_incumbent_solution &&
            a_INCUMBENT_VALUES == m_local_augmented_incumbent_variables) {
            *a_solution_ptr = m_local_augmented_incumbent_solution;
            *a_is_dirty_ptr = false;
            return;
        }

        if (!m_is_dirty_global_augmented_incumbent_solution &&
            a_solution_ptr != &m_global_augmented_incumbent_solution &&
            a_INCUMBENT_VALUES == m_global_augmented_incumbent_variables) {
            *a_solution_ptr = m_global_augmented_incumbent_solution;
            *a_is_dirty_ptr = false;
            return;
        }

        if (!m_is_dirty_feasible_incumbent_solution &&
            a_solution_ptr != &m_feasible_incumbent_solution &&
            a_INCUMBENT_VALUES == m_feasible_incumbent_variables) {
            *a_solution_ptr = m_feasible_incumbent_solution;
            *a_is_dirty_ptr = false;
            return;
        }

        const auto &VARIABLE_PTRS =
            m_model_ptr->reference().variable.variable_ptrs;
        const int               NUMBER_OF_VARIABLES = VARIABLE_PTRS.size();
        std::vector<T_Variable> current_values(NUMBER_OF_VARIABLES);
        for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
            current_values[i] = VARIABLE_PTRS[i]->value();
        }

        this->restore_variable_values(m_model_ptr, a_INCUMBENT_VALUES);
        m_model_ptr->updater().update();
        m_model_ptr->updater()
            .update_dependent_variables_and_disabled_constraints();

        *a_solution_ptr = m_model_ptr->state_exporter().export_dense_solution();

        this->restore_variable_values(m_model_ptr, current_values);
        m_model_ptr->updater().update();
        m_model_ptr->updater()
            .update_dependent_variables_and_disabled_constraints();

        *a_is_dirty_ptr = false;
    }

    /*************************************************************************/
    inline SparseSolution<T_Variable, T_Expression> create_sparse_solution(
        const std::vector<T_Variable>                 &a_INCUMBENT_VALUES,
        const SolutionScore                           &a_SCORE,
        const DenseSolution<T_Variable, T_Expression> &a_FALLBACK_SOLUTION,
        const bool a_IS_ENABLED_EXPORT_VARIABLES = true) const {
        if (m_model_ptr == nullptr || a_INCUMBENT_VALUES.empty()) {
            return a_FALLBACK_SOLUTION.to_sparse();
        }

        SparseSolution<T_Variable, T_Expression> sparse_solution;
        sparse_solution.dense_variables = a_INCUMBENT_VALUES;

        if (a_IS_ENABLED_EXPORT_VARIABLES) {
            const auto &VARIABLE_PTRS =
                m_model_ptr->reference().variable.variable_ptrs;
            const int NUMBER_OF_VARIABLES = VARIABLE_PTRS.size();
            for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
                if (a_INCUMBENT_VALUES[i] != 0) {
                    sparse_solution.variables[VARIABLE_PTRS[i]->name()] =
                        a_INCUMBENT_VALUES[i];
                }
            }
        }

        sparse_solution.objective       = a_SCORE.objective;
        sparse_solution.total_violation = a_SCORE.total_violation;
        sparse_solution.global_augmented_objective =
            a_SCORE.global_augmented_objective;
        sparse_solution.is_feasible = a_SCORE.is_feasible;

        return sparse_solution;
    }

   public:
    /*************************************************************************/
    IncumbentHolder(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_is_found_feasible_solution =
            IncumbentHolderConstant::DEFAULT_IS_FOUND_FEASIBLE_SOLUTION;

        m_local_augmented_incumbent_objective =
            IncumbentHolderConstant::DEFAULT_OBJECTIVE;

        m_global_augmented_incumbent_objective =
            IncumbentHolderConstant::DEFAULT_OBJECTIVE;

        m_feasible_incumbent_objective =
            IncumbentHolderConstant::DEFAULT_OBJECTIVE;

        m_dual_bound = IncumbentHolderConstant::DEFAULT_DUAL_BOUND;

        m_model_ptr = nullptr;
        m_base_variables.clear();
        m_current_diff.clear();
        m_local_augmented_incumbent_diff.clear();
        m_global_augmented_incumbent_diff.clear();
        m_feasible_incumbent_diff.clear();

        m_local_augmented_incumbent_variables.clear();
        m_global_augmented_incumbent_variables.clear();
        m_feasible_incumbent_variables.clear();

        m_is_dirty_local_augmented_incumbent_solution  = false;
        m_is_dirty_global_augmented_incumbent_solution = false;
        m_is_dirty_feasible_incumbent_solution         = false;

        m_is_dirty_local_augmented_incumbent_variables  = false;
        m_is_dirty_global_augmented_incumbent_variables = false;
        m_is_dirty_feasible_incumbent_variables         = false;
    }

    /*************************************************************************/
    inline int try_update_incumbent(
        const DenseSolution<T_Variable, T_Expression> &a_SOLUTION,
        const SolutionScore                           &a_SCORE) {
        int status = IncumbentHolderConstant::STATUS_NOT_UPDATED;

        /**
         * Following comparations must be based on SolutionScore objects
         * of which scores are computed as minimization problems.
         */
        if (a_SCORE.local_augmented_objective + constant::EPSILON <
            m_local_augmented_incumbent_objective) {
            status += IncumbentHolderConstant::
                STATUS_LOCAL_AUGMENTED_INCUMBENT_UPDATE;

            m_local_augmented_incumbent_solution = a_SOLUTION;
            m_local_augmented_incumbent_score    = a_SCORE;
            m_local_augmented_incumbent_objective =
                a_SCORE.local_augmented_objective;
            m_is_dirty_local_augmented_incumbent_solution = false;
        }

        if (a_SCORE.global_augmented_objective + constant::EPSILON <
            m_global_augmented_incumbent_objective) {
            status += IncumbentHolderConstant::
                STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE;

            m_global_augmented_incumbent_solution = a_SOLUTION;
            m_global_augmented_incumbent_score    = a_SCORE;
            m_global_augmented_incumbent_objective =
                a_SCORE.global_augmented_objective;
            m_is_dirty_global_augmented_incumbent_solution = false;
        }

        if (a_SCORE.is_feasible) {
            m_is_found_feasible_solution = true;

            if (a_SCORE.objective + constant::EPSILON <
                m_feasible_incumbent_objective) {
                status +=
                    IncumbentHolderConstant::STATUS_FEASIBLE_INCUMBENT_UPDATE;
                m_feasible_incumbent_score             = a_SCORE;
                m_feasible_incumbent_solution          = a_SOLUTION;
                m_feasible_incumbent_objective         = a_SCORE.objective;
                m_is_dirty_feasible_incumbent_solution = false;
            }
        }
        return status;
    }

    /*************************************************************************/
    inline int try_update_incumbent(
        model::Model<T_Variable, T_Expression>             *a_model_ptr,
        const SolutionScore                                &a_SCORE,
        const neighborhood::Move<T_Variable, T_Expression> *a_MOVE_PTR =
            nullptr) {
        m_model_ptr = a_model_ptr;

        int status = IncumbentHolderConstant::STATUS_NOT_UPDATED;

        if (a_SCORE.is_feasible) {
            m_is_found_feasible_solution = true;
        }

        const auto &VARIABLE_PTRS =
            a_model_ptr->reference().variable.variable_ptrs;
        const int NUMBER_OF_VARIABLES = VARIABLE_PTRS.size();

        if (static_cast<int>(m_base_variables.size()) != NUMBER_OF_VARIABLES) {
            m_base_variables.resize(NUMBER_OF_VARIABLES);
            for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
                m_base_variables[i] = VARIABLE_PTRS[i]->value();
            }
            m_current_diff.clear();
            m_local_augmented_incumbent_diff.clear();
            m_is_dirty_local_augmented_incumbent_variables = true;
        } else if (a_MOVE_PTR != nullptr) {
            auto record_alteration =
                [&](const model_component::Variable<T_Variable, T_Expression>
                        *a_variable_ptr) {
                    if (a_variable_ptr == nullptr) {
                        return;
                    }
                    const int GLOBAL_INDEX = a_variable_ptr->global_index();
                    const T_Variable VALUE = a_variable_ptr->value();
                    if (VALUE == m_base_variables[GLOBAL_INDEX]) {
                        m_current_diff.erase(GLOBAL_INDEX);
                    } else {
                        m_current_diff[GLOBAL_INDEX] = VALUE;
                    }
                };
            if (a_MOVE_PTR->is_univariable_move) {
                record_alteration(a_MOVE_PTR->univariable.variable_ptr);
            } else if (a_MOVE_PTR->is_bivariable_move) {
                record_alteration(a_MOVE_PTR->bivariable.alterations[0].first);
                record_alteration(a_MOVE_PTR->bivariable.alterations[1].first);
            } else {
                for (const auto &alteration : a_MOVE_PTR->general.alterations) {
                    record_alteration(alteration.first);
                }
            }
        } else {
            if (m_is_dirty_global_augmented_incumbent_variables &&
                !m_base_variables.empty()) {
                this->global_augmented_incumbent_variables();
            }
            if (m_is_dirty_feasible_incumbent_variables &&
                !m_base_variables.empty()) {
                this->feasible_incumbent_variables();
            }
            for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
                m_base_variables[i] = VARIABLE_PTRS[i]->value();
            }
            m_current_diff.clear();
            m_local_augmented_incumbent_diff.clear();
            m_is_dirty_local_augmented_incumbent_variables = true;
        }

        const bool UPDATE_LOCAL_AUGMENTED =
            m_local_augmented_incumbent_objective ==
                IncumbentHolderConstant::DEFAULT_OBJECTIVE ||
            (a_SCORE.local_augmented_objective + constant::EPSILON <
             m_local_augmented_incumbent_objective);

        const bool UPDATE_GLOBAL_AUGMENTED =
            m_global_augmented_incumbent_objective ==
                IncumbentHolderConstant::DEFAULT_OBJECTIVE ||
            (a_SCORE.global_augmented_objective + constant::EPSILON <
             m_global_augmented_incumbent_objective);

        const bool UPDATE_FEASIBLE =
            a_SCORE.is_feasible &&
            (m_feasible_incumbent_objective ==
                 IncumbentHolderConstant::DEFAULT_OBJECTIVE ||
             (a_SCORE.objective + constant::EPSILON <
              m_feasible_incumbent_objective));

        if (!UPDATE_LOCAL_AUGMENTED && !UPDATE_GLOBAL_AUGMENTED &&
            !UPDATE_FEASIBLE) {
            return status;
        }

        if (UPDATE_LOCAL_AUGMENTED) {
            PROFILE("update_local_augmented_incumbent") {
                status += IncumbentHolderConstant::
                    STATUS_LOCAL_AUGMENTED_INCUMBENT_UPDATE;
                m_local_augmented_incumbent_diff               = m_current_diff;
                m_is_dirty_local_augmented_incumbent_variables = true;
                m_is_dirty_local_augmented_incumbent_solution  = true;
                m_local_augmented_incumbent_score              = a_SCORE;
                m_local_augmented_incumbent_objective =
                    a_SCORE.local_augmented_objective;
            }
        }

        if (UPDATE_GLOBAL_AUGMENTED) {
            PROFILE("update_global_augmented_incumbent") {
                status += IncumbentHolderConstant::
                    STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE;
                m_global_augmented_incumbent_diff = m_current_diff;
                m_is_dirty_global_augmented_incumbent_variables = true;
                m_is_dirty_global_augmented_incumbent_solution  = true;
                m_global_augmented_incumbent_score              = a_SCORE;
                m_global_augmented_incumbent_objective =
                    a_SCORE.global_augmented_objective;
            }
        }

        if (UPDATE_FEASIBLE) {
            PROFILE("update_feasible_incumbent") {
                status +=
                    IncumbentHolderConstant::STATUS_FEASIBLE_INCUMBENT_UPDATE;
                m_feasible_incumbent_diff               = m_current_diff;
                m_is_dirty_feasible_incumbent_variables = true;
                m_is_dirty_feasible_incumbent_solution  = true;
                m_feasible_incumbent_score              = a_SCORE;
                m_feasible_incumbent_objective          = a_SCORE.objective;
            }
        }

        return status;
    }

    /*************************************************************************/
    inline void reset_local_augmented_incumbent(void) {
        if (m_is_dirty_global_augmented_incumbent_variables &&
            !m_base_variables.empty()) {
            this->global_augmented_incumbent_variables();
        }
        if (m_is_dirty_feasible_incumbent_variables &&
            !m_base_variables.empty()) {
            this->feasible_incumbent_variables();
        }

        m_local_augmented_incumbent_objective =
            IncumbentHolderConstant::DEFAULT_OBJECTIVE;
        m_is_dirty_local_augmented_incumbent_solution  = false;
        m_is_dirty_local_augmented_incumbent_variables = false;
        m_local_augmented_incumbent_variables.clear();
        m_local_augmented_incumbent_diff.clear();
        m_current_diff.clear();
        m_base_variables.clear();
    }

    /*************************************************************************/
    inline bool is_found_feasible_solution(void) const {
        return m_is_found_feasible_solution;
    }

    /*************************************************************************/
    inline const DenseSolution<T_Variable, T_Expression> &
    local_augmented_incumbent_solution(void) const {
        if (m_is_dirty_local_augmented_incumbent_solution) {
            this->materialize_solution(
                this->local_augmented_incumbent_variables(),
                &m_local_augmented_incumbent_solution,
                &m_is_dirty_local_augmented_incumbent_solution);
        }
        return m_local_augmented_incumbent_solution;
    }

    /*************************************************************************/
    inline const DenseSolution<T_Variable, T_Expression> &
    global_augmented_incumbent_solution(void) const {
        if (m_is_dirty_global_augmented_incumbent_solution) {
            this->materialize_solution(
                this->global_augmented_incumbent_variables(),
                &m_global_augmented_incumbent_solution,
                &m_is_dirty_global_augmented_incumbent_solution);
        }
        return m_global_augmented_incumbent_solution;
    }

    /*************************************************************************/
    inline const DenseSolution<T_Variable, T_Expression> &
    feasible_incumbent_solution(void) const {
        if (m_is_dirty_feasible_incumbent_solution) {
            this->materialize_solution(this->feasible_incumbent_variables(),
                                       &m_feasible_incumbent_solution,
                                       &m_is_dirty_feasible_incumbent_solution);
        }
        return m_feasible_incumbent_solution;
    }

    /*************************************************************************/
    inline SparseSolution<T_Variable, T_Expression>
    local_augmented_incumbent_sparse_solution(
        const bool a_IS_ENABLED_EXPORT_VARIABLES = true) const {
        return this->create_sparse_solution(
            this->local_augmented_incumbent_variables(),
            m_local_augmented_incumbent_score,
            m_local_augmented_incumbent_solution,
            a_IS_ENABLED_EXPORT_VARIABLES);
    }

    /*************************************************************************/
    inline SparseSolution<T_Variable, T_Expression>
    global_augmented_incumbent_sparse_solution(
        const bool a_IS_ENABLED_EXPORT_VARIABLES = true) const {
        return this->create_sparse_solution(
            this->global_augmented_incumbent_variables(),
            m_global_augmented_incumbent_score,
            m_global_augmented_incumbent_solution,
            a_IS_ENABLED_EXPORT_VARIABLES);
    }

    /*************************************************************************/
    inline SparseSolution<T_Variable, T_Expression>
    feasible_incumbent_sparse_solution(
        const bool a_IS_ENABLED_EXPORT_VARIABLES = true) const {
        return this->create_sparse_solution(
            this->feasible_incumbent_variables(), m_feasible_incumbent_score,
            m_feasible_incumbent_solution, a_IS_ENABLED_EXPORT_VARIABLES);
    }

    /*************************************************************************/
    inline const std::vector<T_Variable> &local_augmented_incumbent_variables(
        void) const {
        if (m_is_dirty_local_augmented_incumbent_variables) {
            m_local_augmented_incumbent_variables = m_base_variables;
            for (const auto &[index, value] :
                 m_local_augmented_incumbent_diff) {
                m_local_augmented_incumbent_variables[index] = value;
            }
            m_is_dirty_local_augmented_incumbent_variables = false;
        }
        return m_local_augmented_incumbent_variables;
    }

    /*************************************************************************/
    inline const std::vector<T_Variable> &global_augmented_incumbent_variables(
        void) const {
        if (m_is_dirty_global_augmented_incumbent_variables) {
            m_global_augmented_incumbent_variables = m_base_variables;
            for (const auto &[index, value] :
                 m_global_augmented_incumbent_diff) {
                m_global_augmented_incumbent_variables[index] = value;
            }
            m_is_dirty_global_augmented_incumbent_variables = false;
        }
        return m_global_augmented_incumbent_variables;
    }

    /*************************************************************************/
    inline const std::vector<T_Variable> &feasible_incumbent_variables(
        void) const {
        if (m_is_dirty_feasible_incumbent_variables) {
            m_feasible_incumbent_variables = m_base_variables;
            for (const auto &[index, value] : m_feasible_incumbent_diff) {
                m_feasible_incumbent_variables[index] = value;
            }
            m_is_dirty_feasible_incumbent_variables = false;
        }
        return m_feasible_incumbent_variables;
    }

    /*************************************************************************/
    inline void restore_local_augmented_incumbent_to_model(void) const {
        if (m_model_ptr == nullptr || m_base_variables.empty()) {
            return;
        }
        this->restore_variable_values(
            m_model_ptr, this->local_augmented_incumbent_variables());
        m_model_ptr->updater().update();
        m_model_ptr->updater()
            .update_dependent_variables_and_disabled_constraints();
    }

    /*************************************************************************/
    inline void update_dual_bound(const double a_DUAL_BOUND) {
        m_dual_bound = a_DUAL_BOUND;
    }

    /*************************************************************************/
    inline bool try_update_dual_bound(const double a_DUAL_BOUND) {
        if (m_model_ptr == nullptr || !std::isfinite(a_DUAL_BOUND)) {
            return false;
        }

        const auto  &MODEL = *m_model_ptr;
        const double SIGN  = MODEL.sign();

        double minimization_dual_bound = a_DUAL_BOUND * SIGN;
        if (MODEL.is_all_integer_objective_coefficients()) {
            const double OFFSET = MODEL.objective().constant_offset() * SIGN;
            minimization_dual_bound = utility::ceil_with_offset(
                minimization_dual_bound, OFFSET, constant::EPSILON);
        }

        double dual_bound = minimization_dual_bound * SIGN;
        if (dual_bound == 0.0) {
            dual_bound = 0.0;
        }

        if (minimization_dual_bound > m_dual_bound * SIGN) {
            m_dual_bound = dual_bound;
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline double dual_bound(void) const {
        return m_dual_bound;
    }

    /*************************************************************************/
    inline bool is_proven_optimal(void) const noexcept {
        if (m_model_ptr == nullptr || !m_is_found_feasible_solution) {
            return false;
        }
        const double DUAL_BOUND = m_dual_bound * m_model_ptr->sign();
        return m_feasible_incumbent_objective <= DUAL_BOUND + constant::EPSILON;
    }

    /*************************************************************************/
    inline bool is_reached_target(
        const double a_TARGET_OBJECTIVE) const noexcept {
        return m_is_found_feasible_solution &&
               m_feasible_incumbent_objective <= a_TARGET_OBJECTIVE;
    }

    /*************************************************************************/
    inline double local_augmented_incumbent_objective(void) const {
        /**
         * This method returns the local augmented incumbent objective as
         * minimization problem; it will be nagated for maximization
         * problem.
         */
        return m_local_augmented_incumbent_objective;
    }

    /*************************************************************************/
    inline double global_augmented_incumbent_objective(void) const {
        /**
         * This method returns the global augmented incumbent objective as
         * minimization problem; it will be nagated for maximization
         * problem.
         */
        return m_global_augmented_incumbent_objective;
    }

    /*************************************************************************/
    inline double feasible_incumbent_objective(void) const {
        /**
         * This method returns the local augmented incumbent objective as
         * minimization problem; it will be nagated for maximization
         * problem.
         */
        return m_feasible_incumbent_objective;
    }

    /*************************************************************************/
    inline const SolutionScore &local_augmented_incumbent_score(void) const {
        return m_local_augmented_incumbent_score;
    }

    /*************************************************************************/
    inline const SolutionScore &global_augmented_incumbent_score(void) const {
        return m_global_augmented_incumbent_score;
    }

    /*************************************************************************/
    inline const SolutionScore &feasible_incumbent_score(void) const {
        return m_feasible_incumbent_score;
    }

    /*************************************************************************/
    inline double objective_gap(void) const {
        return m_global_augmented_incumbent_score.objective -
               m_local_augmented_incumbent_score.objective;
    }
};
}  // namespace printemps::solution

#endif
/*****************************************************************************/
// END
/*****************************************************************************/