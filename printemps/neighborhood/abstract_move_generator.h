/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_ABSTRACT_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_ABSTRACT_MOVE_GENERATOR_H__

#include "../utility/bit_array.h"

namespace printemps::neighborhood {
using utility::BitArray;
using utility::BitFlags;

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class AbstractMoveGenerator {
   protected:
    std::vector<Move<T_Variable, T_Expression>> m_moves;
    utility::BitArray                           m_flags;
    std::vector<int>                            m_to_move_index;
    std::vector<std::vector<int>>               m_to_move_indices;
    std::vector<std::uint32_t>                  m_collected_epochs;
    std::uint32_t                               m_current_epoch;
    bool                                        m_is_enabled;

   public:
    /*************************************************************************/
    AbstractMoveGenerator(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline virtual void initialize(void) {
        m_moves.clear();
        m_flags.clear();
        m_to_move_index.clear();
        m_to_move_indices.clear();
        m_collected_epochs.clear();
        m_current_epoch = 0;
        m_is_enabled    = false;
    }

    /*************************************************************************/
    inline virtual void collect_all_moves(
        [[maybe_unused]] std::vector<Move<T_Variable, T_Expression> *>
            *a_move_ptrs) {
        /// Default implementation does nothing.
    }

    /*************************************************************************/
    inline virtual void collect_moves(
        [[maybe_unused]] const std::vector<
            model_component::Variable<T_Variable, T_Expression> *>
            *a_OBJECTIVE_IMPROVABLE_VARIABLE_PTRS,
        [[maybe_unused]] const std::vector<
            model_component::Variable<T_Variable, T_Expression> *>
            *a_FEASIBILITY_IMPROVABLE_VARIABLE_PTRS,
        [[maybe_unused]] std::vector<Move<T_Variable, T_Expression> *>
                                   *a_move_ptrs,
        [[maybe_unused]] const bool a_IS_GLOBAL_SEARCH = false) {
        /// Default implementation does nothing.
    }

    /*************************************************************************/
    inline std::vector<Move<T_Variable, T_Expression>> &moves(void) {
        return m_moves;
    }

    /*************************************************************************/
    inline const std::vector<Move<T_Variable, T_Expression>> &moves(
        void) const {
        return m_moves;
    }

    /*************************************************************************/
    inline void set_moves(
        const std::vector<Move<T_Variable, T_Expression>> &a_MOVES) {
        /**
         * NOTE: This method is for test.
         */
        m_moves = a_MOVES;
    }

    /*************************************************************************/
    inline utility::BitArray &flags(void) {
        return m_flags;
    }

    /*************************************************************************/
    inline const utility::BitArray &flags(void) const {
        return m_flags;
    }

    /*************************************************************************/
    inline void set_flags(const utility::BitArray &a_FLAGS) {
        /**
         * NOTE: This method is for test.
         */
        m_flags = a_FLAGS;
    }

    /*************************************************************************/
    inline void set_flags(const std::vector<short> &a_FLAGS) {
        /**
         * NOTE: This method is for test.
         */
        m_flags = a_FLAGS;
    }

    /*************************************************************************/
    inline bool is_enabled(void) const {
        return m_is_enabled;
    }

    /*************************************************************************/
    inline void enable(void) {
        m_is_enabled = true;
    }

    /*************************************************************************/
    inline void disable(void) {
        m_is_enabled = false;
    }

    /*************************************************************************/
    inline void reset_availability(void) {
        for (auto &&move : m_moves) {
            move.is_available = true;
        }
    }

    /*************************************************************************/
    inline void setup_epochs(void) {
        m_collected_epochs.assign(this->m_moves.size(), 0);
        m_current_epoch = 0;
    }

    /*************************************************************************/
    inline void advance_epoch(void) noexcept {
        m_current_epoch++;
        if (m_current_epoch == 0) {
            std::fill(m_collected_epochs.begin(), m_collected_epochs.end(), 0);
            m_current_epoch = 1;
        }
    }

    /*************************************************************************/
    inline virtual void remove_moves_on_fixed_variables(void) {
        m_moves.erase(std::remove_if(m_moves.begin(), m_moves.end(),
                                     [](const auto &a_MOVE) {
                                         return a_MOVE.has_fixed_variable();
                                     }),
                      m_moves.end());
        m_flags.resize(m_moves.size());
        this->setup_epochs();
    }

    /*************************************************************************/
    inline void setup_to_move_index(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
                 &a_VARIABLES,
        const int a_TOTAL_NUMBER_OF_VARIABLES = 0,
        const int a_MOVES_PER_VARIABLE        = 1) {
        int total_variables = a_TOTAL_NUMBER_OF_VARIABLES;
        if (total_variables <= 0) {
            int max_global_index = -1;
            for (const auto *variable_ptr : a_VARIABLES) {
                if (variable_ptr != nullptr &&
                    variable_ptr->has_global_index()) {
                    max_global_index = std::max(max_global_index,
                                                variable_ptr->global_index());
                }
            }
            total_variables =
                (max_global_index >= 0) ? (max_global_index + 1) : 0;
        }
        m_to_move_index.assign(total_variables, -1);
        const int VARIABLES_SIZE = static_cast<int>(a_VARIABLES.size());
        for (int i = 0; i < VARIABLES_SIZE; i++) {
            auto *variable_ptr = a_VARIABLES[i];
            if (variable_ptr != nullptr && variable_ptr->has_global_index()) {
                m_to_move_index[variable_ptr->global_index()] =
                    i * a_MOVES_PER_VARIABLE;
            }
        }
        this->setup_epochs();
    }

    /*************************************************************************/
    inline int move_index(
        const model_component::Variable<T_Variable, T_Expression>
            *a_VARIABLE_PTR) const noexcept {
        const int INDEX = a_VARIABLE_PTR->global_index();
        if (INDEX >= 0 && INDEX < static_cast<int>(m_to_move_index.size())) {
            return m_to_move_index[INDEX];
        }
        return -1;
    }

    /*************************************************************************/
    inline bool has_move_index(
        const model_component::Variable<T_Variable, T_Expression>
            *a_VARIABLE_PTR) const noexcept {
        return this->move_index(a_VARIABLE_PTR) >= 0;
    }

    /*************************************************************************/
    inline const std::vector<int> &to_move_index(void) const noexcept {
        return m_to_move_index;
    }

    /*************************************************************************/
    inline void setup_to_move_indices(void) {
        int       max_global_index = -1;
        const int MOVES_SIZE       = static_cast<int>(this->m_moves.size());
        for (int i = 0; i < MOVES_SIZE; i++) {
            const auto &MOVE = this->m_moves[i];
            if (MOVE.is_bivariable_move) {
                for (const auto &alteration : MOVE.bivariable.alterations) {
                    if (alteration.first != nullptr &&
                        alteration.first->has_global_index()) {
                        max_global_index = std::max(
                            max_global_index, alteration.first->global_index());
                    }
                }
            } else if (MOVE.is_univariable_move) {
                if (MOVE.univariable.variable_ptr != nullptr &&
                    MOVE.univariable.variable_ptr->has_global_index()) {
                    max_global_index =
                        std::max(max_global_index,
                                 MOVE.univariable.variable_ptr->global_index());
                }
            } else {
                for (const auto &alteration : MOVE.general.alterations) {
                    if (alteration.first != nullptr &&
                        alteration.first->has_global_index()) {
                        max_global_index = std::max(
                            max_global_index, alteration.first->global_index());
                    }
                }
            }
        }
        m_to_move_indices.clear();
        if (max_global_index >= 0) {
            m_to_move_indices.resize(max_global_index + 1);
            for (int i = 0; i < MOVES_SIZE; i++) {
                const auto &MOVE = this->m_moves[i];
                if (MOVE.is_bivariable_move) {
                    for (const auto &alteration : MOVE.bivariable.alterations) {
                        if (alteration.first != nullptr &&
                            alteration.first->has_global_index()) {
                            m_to_move_indices[alteration.first->global_index()]
                                .push_back(i);
                        }
                    }
                } else if (MOVE.is_univariable_move) {
                    if (MOVE.univariable.variable_ptr != nullptr &&
                        MOVE.univariable.variable_ptr->has_global_index()) {
                        m_to_move_indices[MOVE.univariable.variable_ptr
                                              ->global_index()]
                            .push_back(i);
                    }
                } else {
                    for (const auto &alteration : MOVE.general.alterations) {
                        if (alteration.first != nullptr &&
                            alteration.first->has_global_index()) {
                            m_to_move_indices[alteration.first->global_index()]
                                .push_back(i);
                        }
                    }
                }
            }
        }
        this->setup_epochs();
    }

    /*************************************************************************/
    template <class T_IsAcceptable>
    inline void collect_moves_implementation(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            *a_OBJECTIVE_IMPROVABLE_VARIABLE_PTRS,
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            *a_FEASIBILITY_IMPROVABLE_VARIABLE_PTRS,
        std::vector<Move<T_Variable, T_Expression> *> *a_move_ptrs,
        const bool a_IS_GLOBAL_SEARCH, T_IsAcceptable &&a_is_acceptable) {
        const bool ACCEPT_OBJECTIVE =
            (a_OBJECTIVE_IMPROVABLE_VARIABLE_PTRS != nullptr) &&
            (!a_OBJECTIVE_IMPROVABLE_VARIABLE_PTRS->empty());
        const bool ACCEPT_FEASIBILITY =
            (a_FEASIBILITY_IMPROVABLE_VARIABLE_PTRS != nullptr) &&
            (!a_FEASIBILITY_IMPROVABLE_VARIABLE_PTRS->empty());

        if (!ACCEPT_OBJECTIVE && !ACCEPT_FEASIBILITY) {
            return;
        }

        const int MOVES_SIZE = static_cast<int>(this->m_moves.size());
        if (MOVES_SIZE == 0) {
            return;
        }

        auto is_move_improvable = [&](const auto &a_MOVE) noexcept {
            if (ACCEPT_OBJECTIVE &&
                a_MOVE.has_objective_improvable_variable()) {
                return true;
            }
            if (ACCEPT_FEASIBILITY &&
                a_MOVE.has_feasibility_improvable_variable()) {
                return true;
            }
            return false;
        };

        /**
         * Global search (dense scan): Scan all moves directly without sparse
         * push when global search is requested (e.g. at iteration 0).
         */
        if (a_IS_GLOBAL_SEARCH) {
            constexpr const model_component::Variable<T_Variable, T_Expression>
                *NULL_VARIABLE_PTR = nullptr;
            for (int i = 0; i < MOVES_SIZE; i++) {
                if (is_move_improvable(this->m_moves[i]) &&
                    a_is_acceptable(i, this->m_moves[i], NULL_VARIABLE_PTR)) {
                    a_move_ptrs->push_back(&this->m_moves[i]);
                }
            }
            return;
        }

        /**
         * Sparse push with epoch stamping.
         */
        this->advance_epoch();
        auto collect_moves_for_variable = [this, a_move_ptrs, &a_is_acceptable](
                                              const auto *a_VARIABLE_PTR) {
            for (const int MOVE_INDEX :
                 this->related_move_indices(a_VARIABLE_PTR)) {
                if (this->m_collected_epochs[MOVE_INDEX] !=
                    this->m_current_epoch) {
                    this->m_collected_epochs[MOVE_INDEX] =
                        this->m_current_epoch;
                    if (a_is_acceptable(MOVE_INDEX, this->m_moves[MOVE_INDEX],
                                        a_VARIABLE_PTR)) {
                        a_move_ptrs->push_back(&this->m_moves[MOVE_INDEX]);
                    }
                }
            }
        };

        if (ACCEPT_OBJECTIVE) {
            for (const auto *variable_ptr :
                 *a_OBJECTIVE_IMPROVABLE_VARIABLE_PTRS) {
                collect_moves_for_variable(variable_ptr);
            }
        }
        if (ACCEPT_FEASIBILITY) {
            for (const auto *variable_ptr :
                 *a_FEASIBILITY_IMPROVABLE_VARIABLE_PTRS) {
                collect_moves_for_variable(variable_ptr);
            }
        }
    }

    /*************************************************************************/
    inline const std::vector<int> &related_move_indices(
        const model_component::Variable<T_Variable, T_Expression>
            *a_VARIABLE_PTR) const noexcept {
        const int GLOBAL_INDEX = a_VARIABLE_PTR->global_index();
        if (GLOBAL_INDEX >= 0 &&
            GLOBAL_INDEX < static_cast<int>(m_to_move_indices.size())) {
            return m_to_move_indices[GLOBAL_INDEX];
        }
        static const std::vector<int> EMPTY_INDICES;
        return EMPTY_INDICES;
    }

    /*************************************************************************/
    inline const std::vector<std::vector<int>> &to_move_indices(
        void) const noexcept {
        return m_to_move_indices;
    }
};
/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline std::vector<model_component::Variable<T_Variable, T_Expression> *>
extract_mutable_variable_ptrs(
    const std::vector<model_component::Variable<T_Variable, T_Expression> *>
        &a_RAW_VARIABLE_PTRS) {
    std::vector<model_component::Variable<T_Variable, T_Expression> *> results;
    for (auto &&variable_ptr : a_RAW_VARIABLE_PTRS) {
        if (!variable_ptr->is_fixed()) {
            results.push_back(variable_ptr);
        }
    }
    return results;
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline std::vector<model_component::Constraint<T_Variable, T_Expression> *>
extract_effective_constraint_ptrs(
    const std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        &a_RAW_CONSTRAINT_PTRS) {
    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        results;
    for (const auto &constraint_ptr : a_RAW_CONSTRAINT_PTRS) {
        if (!constraint_ptr->is_enabled()) {
            continue;
        }

        bool        has_fixed_or_selection_variables = false;
        const auto &EXPRESSION = constraint_ptr->expression();
        for (const auto &sensitivity : EXPRESSION.sensitivities()) {
            if (sensitivity.first->is_fixed() ||
                sensitivity.first->type() ==
                    model_component::VariableType::Selection) {
                has_fixed_or_selection_variables = true;
                break;
            }
        }

        if (!has_fixed_or_selection_variables) {
            results.push_back(constraint_ptr);
        }
    }
    return results;
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline std::vector<
    model_component::ConstraintMultinomial<T_Variable, T_Expression>>
convert_to_binomial_constraints(
    const std::vector<model_component::Constraint<T_Variable, T_Expression> *>
              &a_CONSTRAINT_PTRS,
    const bool a_IS_ENABLED_EXCLUDE_OVERLAPPING) {
    std::vector<
        model_component::ConstraintMultinomial<T_Variable, T_Expression>>
        results_raw;
    for (const auto &constraint_ptr : a_CONSTRAINT_PTRS) {
        results_raw.push_back(constraint_ptr->to_binomial_constraint());
    }

    if (!a_IS_ENABLED_EXCLUDE_OVERLAPPING) {
        return results_raw;
    }

    const int BINOMIALS_RAW_SIZE = static_cast<int>(results_raw.size());
    std::unordered_map<model_component::Variable<T_Variable, T_Expression> *,
                       int>
        variable_count;

    variable_count.reserve(2 * BINOMIALS_RAW_SIZE);

    for (const auto &binomial : results_raw) {
        variable_count[binomial.variable_ptrs[0]]++;
        variable_count[binomial.variable_ptrs[1]]++;
    }

    std::vector<
        model_component::ConstraintMultinomial<T_Variable, T_Expression>>
        results_exlude_overlapping;
    results_exlude_overlapping.reserve(BINOMIALS_RAW_SIZE);
    for (const auto &binomial : results_raw) {
        if (variable_count[binomial.variable_ptrs[0]] > 1 ||
            variable_count[binomial.variable_ptrs[1]] > 1) {
            continue;
        }
        results_exlude_overlapping.push_back(binomial);
    }

    return results_exlude_overlapping;
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline std::vector<
    model_component::ConstraintMultinomial<T_Variable, T_Expression>>
convert_to_trinomial_constraints(
    const std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        &a_CONSTRAINT_PTRS) {
    std::vector<
        model_component::ConstraintMultinomial<T_Variable, T_Expression>>
        results;
    for (const auto &constraint_ptr : a_CONSTRAINT_PTRS) {
        results.push_back(constraint_ptr->to_trinomial_constraint());
    }

    return results;
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline void setup_bivariable_binomial_moves(
    const std::vector<
        model_component::ConstraintMultinomial<T_Variable, T_Expression>>
                                                &a_BINOMIALS,
    const MoveType                               a_MOVE_TYPE,
    std::vector<Move<T_Variable, T_Expression>> *a_moves_ptr,
    utility::BitArray *a_flags_ptr, const int a_FIRST_VALUE_0 = 0,
    const int a_FIRST_VALUE_1 = 0, const int a_SECOND_VALUE_0 = 0,
    const int a_SECOND_VALUE_1 = 0) {
    const int BINOMIALS_SIZE = static_cast<int>(a_BINOMIALS.size());
    a_moves_ptr->clear();
    a_flags_ptr->clear();
    a_moves_ptr->resize(2 * BINOMIALS_SIZE);
    a_flags_ptr->resize(2 * BINOMIALS_SIZE);

    for (int i = 0; i < BINOMIALS_SIZE; i++) {
        auto &move = (*a_moves_ptr)[2 * i];

        move.as_bivariable();
        move.type                             = a_MOVE_TYPE;
        move.bivariable.alterations[0].first  = a_BINOMIALS[i].variable_ptrs[0];
        move.bivariable.alterations[0].second = a_FIRST_VALUE_0;
        move.bivariable.alterations[1].first  = a_BINOMIALS[i].variable_ptrs[1];
        move.bivariable.alterations[1].second = a_FIRST_VALUE_1;
        move.bivariable.associated_constraint_ptr =
            a_BINOMIALS[i].constraint_ptr;
        move.is_univariable_move          = false;
        move.is_bivariable_move           = true;
        move.is_selection_move            = false;
        move.is_special_neighborhood_move = true;
        move.is_available                 = true;
        move.overlap_rate                 = 0.0;

        (*a_moves_ptr)[2 * i + 1] = move;
        (*a_moves_ptr)[2 * i + 1].bivariable.alterations[0].second =
            a_SECOND_VALUE_0;
        (*a_moves_ptr)[2 * i + 1].bivariable.alterations[1].second =
            a_SECOND_VALUE_1;
    }
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline void erase_fixed_binomials(
    std::vector<
        model_component::ConstraintMultinomial<T_Variable, T_Expression>>
        *a_binomials_ptr) {
    a_binomials_ptr->erase(
        std::remove_if(a_binomials_ptr->begin(), a_binomials_ptr->end(),
                       [](const auto &a_BINOMIAL) {
                           return a_BINOMIAL.variable_ptrs[0]->is_fixed() ||
                                  a_BINOMIAL.variable_ptrs[1]->is_fixed();
                       }),
        a_binomials_ptr->end());
}

}  // namespace printemps::neighborhood
#endif
/*****************************************************************************/
// END
/*****************************************************************************/