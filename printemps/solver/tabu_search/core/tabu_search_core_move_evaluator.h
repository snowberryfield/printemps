/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CORE_TABU_SEARCH_CORE_MOVE_EVALUATOR_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CORE_TABU_SEARCH_CORE_MOVE_EVALUATOR_H__

namespace printemps::solver::tabu_search::core {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class TabuSearchCoreMoveEvaluator {
   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;
    Memory<T_Variable, T_Expression>       *m_memory_ptr;
    double         m_current_frequency_penalty_coefficient;
    option::Option m_option;

   public:
    /*************************************************************************/
    TabuSearchCoreMoveEvaluator(void) {
        this->initialize();
    }

    /*************************************************************************/
    TabuSearchCoreMoveEvaluator(
        model::Model<T_Variable, T_Expression> *a_model_ptr,
        Memory<T_Variable, T_Expression>       *a_memory_ptr,
        const option::Option                   &a_option) {
        this->setup(a_model_ptr, a_memory_ptr, a_option);
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr,
                      Memory<T_Variable, T_Expression>       *a_memory_ptr,
                      const option::Option                   &a_option) {
        this->initialize();
        m_model_ptr  = a_model_ptr;
        m_memory_ptr = a_memory_ptr;
        m_option     = a_option;
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr                             = nullptr;
        m_memory_ptr                            = nullptr;
        m_current_frequency_penalty_coefficient = 0.0;
        m_option.initialize();
    }

    /*************************************************************************/
    inline void update_iteration_coefficient(const int a_ITERATION) noexcept {
        if (a_ITERATION == 0) {
            m_current_frequency_penalty_coefficient = 0.0;
        } else {
            m_current_frequency_penalty_coefficient =
                m_memory_ptr->total_update_count_reciprocal() *
                m_option.tabu_search.frequency_penalty_coefficient;
        }
    }

    /*************************************************************************/
    inline bool compute_permissibility(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE,  //
        const int a_DURATION) const noexcept {
        if (a_MOVE.is_univariable_move) {
            return a_DURATION >= a_MOVE.univariable.variable_ptr
                                     ->local_last_update_iteration();
        }

        if (a_MOVE.is_bivariable_move) {
            auto *variable_ptr_first  = a_MOVE.bivariable.alterations[0].first;
            auto *variable_ptr_second = a_MOVE.bivariable.alterations[1].first;
            if (m_option.tabu_search.tabu_mode == option::tabu_mode::All &&
                a_MOVE.type != neighborhood::MoveType::Selection) {
                return (variable_ptr_first != nullptr &&
                        a_DURATION >= variable_ptr_first
                                          ->local_last_update_iteration()) ||
                       (variable_ptr_second != nullptr &&
                        a_DURATION >=
                            variable_ptr_second->local_last_update_iteration());
            } else {
                return (variable_ptr_first == nullptr ||
                        a_DURATION >= variable_ptr_first
                                          ->local_last_update_iteration()) &&
                       (variable_ptr_second == nullptr ||
                        a_DURATION >=
                            variable_ptr_second->local_last_update_iteration());
            }
        }

        if (m_option.tabu_search.tabu_mode == option::tabu_mode::All &&
            a_MOVE.type != neighborhood::MoveType::Selection) {
            /**
             * "All" tabu mode
             * The move is regarded as "tabu" if all of the variable to
             * be altered are included in the tabu list.
             */
            for (const auto &alteration : a_MOVE.general.alterations) {
                if (a_DURATION >=
                    alteration.first->local_last_update_iteration()) {
                    return true;
                }
            }
            return false;
        } else {
            /**
             * "Any" tabu mode
             * The move is regarded as "tabu" if it includes any alteration
             * about a variable in the tabu list.
             */
            for (const auto &alteration : a_MOVE.general.alterations) {
                if (a_DURATION <
                    alteration.first->local_last_update_iteration()) {
                    return false;
                }
            }
            return true;
        }
        /**
         * If the process is normal, this return statement is not reached.
         */
        return true;
    }

    /*************************************************************************/
    inline long compute_total_update_count(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE)
        const noexcept {
        if (a_MOVE.is_univariable_move) {
            return (a_MOVE.univariable.variable_ptr != nullptr &&
                    m_memory_ptr != nullptr)
                       ? m_memory_ptr->update_count(
                             a_MOVE.univariable.variable_ptr)
                       : 0;
        }

        if (a_MOVE.is_bivariable_move) {
            long total = 0;
            if (m_memory_ptr != nullptr) {
                if (a_MOVE.bivariable.alterations[0].first != nullptr) {
                    total += m_memory_ptr->update_count(
                        a_MOVE.bivariable.alterations[0].first);
                }
                if (a_MOVE.bivariable.alterations[1].first != nullptr) {
                    total += m_memory_ptr->update_count(
                        a_MOVE.bivariable.alterations[1].first);
                }
            }
            return total;
        }

        long total_update_count = 0;
        if (m_memory_ptr != nullptr) {
            for (const auto &alteration : a_MOVE.general.alterations) {
                total_update_count +=
                    m_memory_ptr->update_count(alteration.first);
            }
        }

        return total_update_count;
    }

    /*************************************************************************/
    inline long compute_minimum_update_count(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE)
        const noexcept {
        if (a_MOVE.is_univariable_move) {
            return (a_MOVE.univariable.variable_ptr != nullptr &&
                    m_memory_ptr != nullptr)
                       ? m_memory_ptr->update_count(
                             a_MOVE.univariable.variable_ptr)
                       : 0;
        }

        if (a_MOVE.is_bivariable_move) {
            long min_count = std::numeric_limits<long>::max();
            if (m_memory_ptr != nullptr) {
                if (a_MOVE.bivariable.alterations[0].first != nullptr) {
                    min_count =
                        std::min(min_count,
                                 static_cast<long>(m_memory_ptr->update_count(
                                     a_MOVE.bivariable.alterations[0].first)));
                }
                if (a_MOVE.bivariable.alterations[1].first != nullptr) {
                    min_count =
                        std::min(min_count,
                                 static_cast<long>(m_memory_ptr->update_count(
                                     a_MOVE.bivariable.alterations[1].first)));
                }
            } else {
                min_count = 0;
            }
            return min_count;
        }

        long minimum_update_count = std::numeric_limits<long>::max();
        if (m_memory_ptr != nullptr) {
            for (const auto &alteration : a_MOVE.general.alterations) {
                minimum_update_count =
                    std::min(minimum_update_count,
                             static_cast<long>(
                                 m_memory_ptr->update_count(alteration.first)));
            }
        } else {
            minimum_update_count = 0;
        }

        return minimum_update_count;
    }

    /*************************************************************************/
    inline double compute_frequency_penalty(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE,
        const int a_ITERATION) const noexcept {
        if (a_ITERATION == 0 ||
            m_current_frequency_penalty_coefficient == 0.0) {
            return 0.0;
        }

        if (a_MOVE.is_univariable_move) {
            return ((a_MOVE.univariable.variable_ptr != nullptr &&
                     m_memory_ptr != nullptr)
                        ? m_memory_ptr->update_count(
                              a_MOVE.univariable.variable_ptr)
                        : 0) *
                   m_current_frequency_penalty_coefficient;
        }

        if (a_MOVE.is_bivariable_move) {
            return this->compute_total_update_count(a_MOVE) *
                   m_current_frequency_penalty_coefficient;
        }

        int total_update_count = 0;
        if (m_memory_ptr != nullptr) {
            for (const auto &alteration : a_MOVE.general.alterations) {
                total_update_count +=
                    m_memory_ptr->update_count(alteration.first);
            }
        }

        return total_update_count * m_current_frequency_penalty_coefficient;
    }

    /*************************************************************************/
    inline double compute_lagrangian_penalty(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE)
        const noexcept {
        if (a_MOVE.is_binary_move) {
            const auto *var_ptr = a_MOVE.univariable.variable_ptr;
            return (var_ptr != nullptr)
                       ? var_ptr->lagrangian_coefficient() *
                             (1 - var_ptr->value()) *
                             m_option.tabu_search.lagrangian_penalty_coefficient
                       : 0.0;
        }
        if (a_MOVE.is_univariable_move) {
            const auto *var_ptr = a_MOVE.univariable.variable_ptr;
            return (var_ptr != nullptr)
                       ? var_ptr->lagrangian_coefficient() *
                             a_MOVE.univariable.target_value *
                             m_option.tabu_search.lagrangian_penalty_coefficient
                       : 0.0;
        }
        if (a_MOVE.is_bivariable_move) {
            double lagrangian_penalty = 0.0;
            for (const auto &alteration : a_MOVE.bivariable.alterations) {
                if (alteration.first != nullptr) {
                    lagrangian_penalty +=
                        alteration.first->lagrangian_coefficient() *
                        alteration.second;
                }
            }
            return lagrangian_penalty *
                   m_option.tabu_search.lagrangian_penalty_coefficient;
        }

        double lagrangian_penalty = 0.0;
        for (const auto &alteration : a_MOVE.general.alterations) {
            lagrangian_penalty +=
                alteration.first->lagrangian_coefficient() * alteration.second;
        }
        return lagrangian_penalty *
               m_option.tabu_search.lagrangian_penalty_coefficient;
    }

    /*************************************************************************/
    inline TabuSearchCoreMoveScore evaluate_single(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE,
        const int a_DURATION) const noexcept {
        const auto *VARIABLE_PTR = a_MOVE.univariable.variable_ptr;
        return {a_DURATION >= VARIABLE_PTR->local_last_update_iteration(),
                (m_current_frequency_penalty_coefficient == 0.0 ||
                 m_memory_ptr == nullptr)
                    ? 0.0
                    : m_memory_ptr->update_count(VARIABLE_PTR) *
                          m_current_frequency_penalty_coefficient,
                m_option.lagrange_dual.is_enabled
                    ? VARIABLE_PTR->lagrangian_coefficient() *
                          a_MOVE.univariable.target_value *
                          m_option.tabu_search.lagrangian_penalty_coefficient
                    : 0.0};
    }

    /*************************************************************************/
    inline TabuSearchCoreMoveScore evaluate_binary(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE,
        const int a_DURATION) const noexcept {
        const auto *VARIABLE_PTR = a_MOVE.univariable.variable_ptr;
        return {a_DURATION >= VARIABLE_PTR->local_last_update_iteration(),
                (m_current_frequency_penalty_coefficient == 0.0 ||
                 m_memory_ptr == nullptr)
                    ? 0.0
                    : m_memory_ptr->update_count(VARIABLE_PTR) *
                          m_current_frequency_penalty_coefficient,
                m_option.lagrange_dual.is_enabled
                    ? VARIABLE_PTR->lagrangian_coefficient() *
                          (1 - VARIABLE_PTR->value()) *
                          m_option.tabu_search.lagrangian_penalty_coefficient
                    : 0.0};
    }

    /*************************************************************************/
    inline TabuSearchCoreMoveScore evaluate(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE,
        const int a_DURATION) const noexcept {
        if (a_MOVE.is_binary_move) {
            return this->evaluate_binary(a_MOVE, a_DURATION);
        }
        if (a_MOVE.is_univariable_move) {
            return this->evaluate_single(a_MOVE, a_DURATION);
        }

        const bool is_permissible =
            this->compute_permissibility(a_MOVE, a_DURATION);

        const double frequency_penalty =
            (m_current_frequency_penalty_coefficient == 0.0)
                ? 0.0
                : this->compute_total_update_count(a_MOVE) *
                      m_current_frequency_penalty_coefficient;

        const double lagrangian_penalty =
            m_option.lagrange_dual.is_enabled
                ? this->compute_lagrangian_penalty(a_MOVE)
                : 0.0;

        return {is_permissible, frequency_penalty, lagrangian_penalty};
    }

    /*************************************************************************/
    inline TabuSearchCoreMoveScore evaluate(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE,       //
        const int                                           a_ITERATION,  //
        const int a_DURATION) noexcept {
        this->update_iteration_coefficient(a_ITERATION);
        return this->evaluate(a_MOVE, a_DURATION);
    }
};
}  // namespace printemps::solver::tabu_search::core
#endif
/*****************************************************************************/
// END
/*****************************************************************************/