/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_SOFT_SELECTION_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_SOFT_SELECTION_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class SoftSelectionMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        m_constraint_ptrs;

   public:
    /*************************************************************************/
    SoftSelectionMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    inline void setup_moves(void) {
        this->m_moves.clear();
        this->m_flags.clear();

        for (auto &&constraint_ptr : m_constraint_ptrs) {
            const auto &SENSITIVITIES =
                constraint_ptr->expression().sensitivities();
            const auto KEY_VARIABLE_PTR = constraint_ptr->key_variable_ptr();

            std::vector<Move<T_Variable, T_Expression>> moves;
            moves.reserve(2 * SENSITIVITIES.size());
            for (auto &&sensitivity : SENSITIVITIES) {
                const auto VARIABLE_PTR = sensitivity.first;

                if (VARIABLE_PTR == KEY_VARIABLE_PTR) {
                    continue;
                }

                Move<T_Variable, T_Expression> move_first;
                move_first.as_general();

                move_first.general.associated_constraint_ptr = constraint_ptr;
                move_first.type                = MoveType::SoftSelection;
                move_first.is_univariable_move = false;
                move_first.is_selection_move   = false;
                move_first.is_special_neighborhood_move = true;
                move_first.is_available                 = true;
                move_first.overlap_rate                 = 0.0;

                Move<T_Variable, T_Expression> move_second = move_first;

                move_first.general.alterations.emplace_back(VARIABLE_PTR, 0);
                move_first.general.alterations.emplace_back(KEY_VARIABLE_PTR,
                                                            0);

                move_second.general.alterations.emplace_back(VARIABLE_PTR, 1);
                move_second.general.alterations.emplace_back(KEY_VARIABLE_PTR,
                                                             1);

                move_first.setup_related_constraint_ptrs();
                move_second.setup_related_constraint_ptrs();
                moves.push_back(move_first);
                moves.push_back(move_second);
            }
            this->m_moves.insert(this->m_moves.end(), moves.begin(),
                                 moves.end());
        }
        this->m_flags.resize(this->m_moves.size());

        /**
         * Limit the number of moves to be evaluated because soft selection
         * moves tend to be huge in number.
         */
        const std::size_t MAX_MOVES = 100000;
        if (this->m_moves.size() > MAX_MOVES) {
            std::stable_sort(
                this->m_moves.begin(), this->m_moves.end(),
                [](const Move<T_Variable, T_Expression> &a_FIRST,
                   const Move<T_Variable, T_Expression> &a_SECOND) {
                    return a_FIRST.general.related_constraint_ptrs.size() <
                           a_SECOND.general.related_constraint_ptrs.size();
                });

            this->m_moves.resize(MAX_MOVES);
            this->m_flags.resize(MAX_MOVES);
        }
        this->setup_to_move_indices();
    }
    /*************************************************************************/
    inline void setup(const std::vector<model_component::Constraint<
                          T_Variable, T_Expression> *> &a_RAW_CONSTRAINT_PTRS) {
        this->initialize();
        /**
         * Exclude constraints which contain fixed variables or selection
         * variables.
         */
        m_constraint_ptrs =
            extract_effective_constraint_ptrs(a_RAW_CONSTRAINT_PTRS);
        this->setup_moves();
    }

    /*************************************************************************/
    inline bool is_acceptable(
        const Move<T_Variable, T_Expression> &a_MOVE) const noexcept {
        if (!a_MOVE.is_available) {
            return false;
        }
        if (!a_MOVE.general.associated_constraint_ptr->is_feasible()) {
            return false;
        }
        for (const auto &alteration : a_MOVE.general.alterations) {
            if (alteration.first->value() == alteration.second) {
                return false;
            }
        }
        return true;
    }

    /*************************************************************************/
    inline void remove_moves_on_fixed_variables(void) override {
        m_constraint_ptrs.erase(
            std::remove_if(
                m_constraint_ptrs.begin(), m_constraint_ptrs.end(),
                [](const auto *a_CONSTRAINT_PTR) {
                    for (const auto &pair :
                         a_CONSTRAINT_PTR->expression().sensitivities()) {
                        if (pair.first->is_fixed()) {
                            return true;
                        }
                    }
                    return false;
                }),
            m_constraint_ptrs.end());
        this->setup_moves();
    }

    /*************************************************************************/
    inline void collect_all_moves(
        std::vector<Move<T_Variable, T_Expression> *> *a_move_ptrs) override {
        const int MOVES_SIZE = static_cast<int>(this->m_moves.size());
        for (int i = 0; i < MOVES_SIZE; i++) {
            if (this->is_acceptable(this->m_moves[i])) {
                a_move_ptrs->push_back(&this->m_moves[i]);
            }
        }
    }

    /*************************************************************************/
    inline void collect_moves(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            *a_objective_improvable_variable_ptrs,
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            *a_feasibility_improvable_variable_ptrs,
        std::vector<Move<T_Variable, T_Expression> *> *a_move_ptrs,
        const bool a_IS_GLOBAL_SEARCH = false) override {
        this->collect_moves_implementation(
            a_objective_improvable_variable_ptrs,
            a_feasibility_improvable_variable_ptrs, a_move_ptrs,
            a_IS_GLOBAL_SEARCH,
            [this]([[maybe_unused]] const int a_MOVE_INDEX,
                   const auto                &a_MOVE,
                   [[maybe_unused]] const auto *a_VARIABLE_PTR) noexcept {
                return this->is_acceptable(a_MOVE);
            });
    }
};
}  // namespace printemps::neighborhood
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
