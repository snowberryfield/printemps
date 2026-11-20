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

    std::vector<T_Variable> m_local_augmented_incumbent_variables;
    std::vector<T_Variable> m_global_augmented_incumbent_variables;
    std::vector<T_Variable> m_feasible_incumbent_variables;

    std::vector<T_Expression> m_local_augmented_incumbent_constraint_values;
    std::vector<T_Expression> m_local_augmented_incumbent_violation_values;

    mutable bool m_is_dirty_local_augmented_incumbent_solution;
    mutable bool m_is_dirty_global_augmented_incumbent_solution;
    mutable bool m_is_dirty_feasible_incumbent_solution;

    /*************************************************************************/
    inline void capture_variable_values(
        model::Model<T_Variable, T_Expression> *a_model_ptr,
        std::vector<T_Variable>                *a_values_ptr) const {
        const auto &DEPENDENT_INTEGER_PTRS =
            a_model_ptr->reference()
                .variable_type.dependent_integer_variable_ptrs;
        const auto &DEPENDENT_BINARY_PTRS =
            a_model_ptr->reference()
                .variable_type.dependent_binary_variable_ptrs;
        if (!DEPENDENT_INTEGER_PTRS.empty() || !DEPENDENT_BINARY_PTRS.empty()) {
            for (auto &&proxy : a_model_ptr->expression_proxies()) {
                for (auto &&expression : proxy.flat_indexed_expressions()) {
                    expression.update();
                }
            }
            for (auto &&variable_ptr : DEPENDENT_INTEGER_PTRS) {
                variable_ptr->update();
            }
            for (auto &&variable_ptr : DEPENDENT_BINARY_PTRS) {
                variable_ptr->update();
            }
        }

        const auto &VARIABLE_PTRS =
            a_model_ptr->reference().variable.variable_ptrs;
        const int NUMBER_OF_VARIABLES = VARIABLE_PTRS.size();
        if (static_cast<int>(a_values_ptr->size()) != NUMBER_OF_VARIABLES) {
            a_values_ptr->resize(NUMBER_OF_VARIABLES);
        }
        for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
            (*a_values_ptr)[i] = VARIABLE_PTRS[i]->value();
        }
    }

    /*************************************************************************/
    inline void capture_enabled_constraint_values(
        model::Model<T_Variable, T_Expression> *a_model_ptr,
        std::vector<T_Expression>              *a_constraint_values_ptr,
        std::vector<T_Expression>              *a_violation_values_ptr) const {
        const auto &ENABLED_CONSTRAINT_PTRS =
            a_model_ptr->reference().constraint.enabled_constraint_ptrs;
        const int NUMBER_OF_ENABLED_CONSTRAINTS =
            ENABLED_CONSTRAINT_PTRS.size();
        if (static_cast<int>(a_constraint_values_ptr->size()) !=
            NUMBER_OF_ENABLED_CONSTRAINTS) {
            a_constraint_values_ptr->resize(NUMBER_OF_ENABLED_CONSTRAINTS);
            a_violation_values_ptr->resize(NUMBER_OF_ENABLED_CONSTRAINTS);
        }
        for (int i = 0; i < NUMBER_OF_ENABLED_CONSTRAINTS; i++) {
            (*a_constraint_values_ptr)[i] =
                ENABLED_CONSTRAINT_PTRS[i]->constraint_value();
            (*a_violation_values_ptr)[i] =
                ENABLED_CONSTRAINT_PTRS[i]->violation_value();
        }
    }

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

        std::vector<T_Variable> current_values;
        this->capture_variable_values(m_model_ptr, &current_values);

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
        const std::vector<T_Variable>                  &a_INCUMBENT_VALUES,
        const SolutionScore                            &a_SCORE,
        const DenseSolution<T_Variable, T_Expression>  &a_FALLBACK_SOLUTION,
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
    void initialize(void) {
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
        m_local_augmented_incumbent_variables.clear();
        m_global_augmented_incumbent_variables.clear();
        m_feasible_incumbent_variables.clear();

        m_local_augmented_incumbent_constraint_values.clear();
        m_local_augmented_incumbent_violation_values.clear();

        m_is_dirty_local_augmented_incumbent_solution  = false;
        m_is_dirty_global_augmented_incumbent_solution = false;
        m_is_dirty_feasible_incumbent_solution         = false;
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
            m_local_augmented_incumbent_constraint_values.clear();
            m_local_augmented_incumbent_violation_values.clear();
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
        model::Model<T_Variable, T_Expression> *a_model_ptr,
        const SolutionScore                    &a_SCORE) {
        m_model_ptr = a_model_ptr;

        int status = IncumbentHolderConstant::STATUS_NOT_UPDATED;

        if (a_SCORE.is_feasible) {
            m_is_found_feasible_solution = true;
        }

        const bool UPDATE_LOCAL_AUGMENTED =
            m_local_augmented_incumbent_variables.empty() ||
            (a_SCORE.local_augmented_objective + constant::EPSILON <
             m_local_augmented_incumbent_objective);

        const bool UPDATE_GLOBAL_AUGMENTED =
            m_global_augmented_incumbent_variables.empty() ||
            (a_SCORE.global_augmented_objective + constant::EPSILON <
             m_global_augmented_incumbent_objective);

        const bool UPDATE_FEASIBLE =
            a_SCORE.is_feasible &&
            (m_feasible_incumbent_variables.empty() ||
             (a_SCORE.objective + constant::EPSILON <
              m_feasible_incumbent_objective));

        if (!UPDATE_LOCAL_AUGMENTED && !UPDATE_GLOBAL_AUGMENTED &&
            !UPDATE_FEASIBLE) {
            return status;
        }

        const std::vector<T_Variable> *captured_values_ptr = nullptr;

        if (UPDATE_LOCAL_AUGMENTED) {
            status += IncumbentHolderConstant::
                STATUS_LOCAL_AUGMENTED_INCUMBENT_UPDATE;
            this->capture_variable_values(
                a_model_ptr, &m_local_augmented_incumbent_variables);
            this->capture_enabled_constraint_values(
                a_model_ptr, &m_local_augmented_incumbent_constraint_values,
                &m_local_augmented_incumbent_violation_values);
            captured_values_ptr = &m_local_augmented_incumbent_variables;
            m_is_dirty_local_augmented_incumbent_solution = true;
            m_local_augmented_incumbent_score             = a_SCORE;
            m_local_augmented_incumbent_objective =
                a_SCORE.local_augmented_objective;
        }

        if (UPDATE_GLOBAL_AUGMENTED) {
            status += IncumbentHolderConstant::
                STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE;
            if (captured_values_ptr != nullptr) {
                m_global_augmented_incumbent_variables = *captured_values_ptr;
            } else {
                this->capture_variable_values(
                    a_model_ptr, &m_global_augmented_incumbent_variables);
                captured_values_ptr = &m_global_augmented_incumbent_variables;
            }
            m_is_dirty_global_augmented_incumbent_solution = true;
            m_global_augmented_incumbent_score             = a_SCORE;
            m_global_augmented_incumbent_objective =
                a_SCORE.global_augmented_objective;
        }

        if (UPDATE_FEASIBLE) {
            status +=
                IncumbentHolderConstant::STATUS_FEASIBLE_INCUMBENT_UPDATE;
            if (captured_values_ptr != nullptr) {
                m_feasible_incumbent_variables = *captured_values_ptr;
            } else {
                this->capture_variable_values(
                    a_model_ptr, &m_feasible_incumbent_variables);
            }
            m_is_dirty_feasible_incumbent_solution = true;
            m_feasible_incumbent_score             = a_SCORE;
            m_feasible_incumbent_objective         = a_SCORE.objective;
        }

        return status;
    }

    /*************************************************************************/
    inline void reset_local_augmented_incumbent(void) {
        m_local_augmented_incumbent_objective =
            IncumbentHolderConstant::DEFAULT_OBJECTIVE;
        m_is_dirty_local_augmented_incumbent_solution = false;
        m_local_augmented_incumbent_variables.clear();
        m_local_augmented_incumbent_constraint_values.clear();
        m_local_augmented_incumbent_violation_values.clear();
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
                m_local_augmented_incumbent_variables,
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
                m_global_augmented_incumbent_variables,
                &m_global_augmented_incumbent_solution,
                &m_is_dirty_global_augmented_incumbent_solution);
        }
        return m_global_augmented_incumbent_solution;
    }

    /*************************************************************************/
    inline const DenseSolution<T_Variable, T_Expression> &
    feasible_incumbent_solution(void) const {
        if (m_is_dirty_feasible_incumbent_solution) {
            this->materialize_solution(m_feasible_incumbent_variables,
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
            m_local_augmented_incumbent_variables,
            m_local_augmented_incumbent_score,
            m_local_augmented_incumbent_solution,
            a_IS_ENABLED_EXPORT_VARIABLES);
    }

    /*************************************************************************/
    inline SparseSolution<T_Variable, T_Expression>
    global_augmented_incumbent_sparse_solution(
        const bool a_IS_ENABLED_EXPORT_VARIABLES = true) const {
        return this->create_sparse_solution(
            m_global_augmented_incumbent_variables,
            m_global_augmented_incumbent_score,
            m_global_augmented_incumbent_solution,
            a_IS_ENABLED_EXPORT_VARIABLES);
    }

    /*************************************************************************/
    inline SparseSolution<T_Variable, T_Expression>
    feasible_incumbent_sparse_solution(
        const bool a_IS_ENABLED_EXPORT_VARIABLES = true) const {
        return this->create_sparse_solution(
            m_feasible_incumbent_variables, m_feasible_incumbent_score,
            m_feasible_incumbent_solution, a_IS_ENABLED_EXPORT_VARIABLES);
    }

    /*************************************************************************/
    inline const std::vector<T_Variable> &
    local_augmented_incumbent_variables(void) const {
        return m_local_augmented_incumbent_variables;
    }

    /*************************************************************************/
    inline const std::vector<T_Variable> &
    global_augmented_incumbent_variables(void) const {
        return m_global_augmented_incumbent_variables;
    }

    /*************************************************************************/
    inline const std::vector<T_Variable> &feasible_incumbent_variables(
        void) const {
        return m_feasible_incumbent_variables;
    }

    /*************************************************************************/
    inline const std::vector<T_Expression> &
    local_augmented_incumbent_constraint_values(void) const {
        return m_local_augmented_incumbent_constraint_values;
    }

    /*************************************************************************/
    inline const std::vector<T_Expression> &
    local_augmented_incumbent_violation_values(void) const {
        return m_local_augmented_incumbent_violation_values;
    }

    /*************************************************************************/
    inline void restore_local_augmented_incumbent_to_model(void) const {
        if (m_model_ptr == nullptr ||
            m_local_augmented_incumbent_variables.empty()) {
            return;
        }
        this->restore_variable_values(m_model_ptr,
                                      m_local_augmented_incumbent_variables);
        m_model_ptr->updater().update();
        m_model_ptr->updater()
            .update_dependent_variables_and_disabled_constraints();
    }

    /*************************************************************************/
    inline void update_dual_bound(const double a_DUAL_BOUND) {
        m_dual_bound = a_DUAL_BOUND;
    }

    /*************************************************************************/
    inline double dual_bound(void) const {
        return m_dual_bound;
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