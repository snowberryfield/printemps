/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_TWO_FLIP_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_TWO_FLIP_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class TwoFlipMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    using VariablePtr = model_component::Variable<T_Variable, T_Expression> *;
    std::vector<std::pair<VariablePtr, VariablePtr>>
        m_flippable_variable_ptr_pairs;

   public:
    /*************************************************************************/
    TwoFlipMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    inline void setup_moves(void) {
        /**
         * Setup move objects.
         */
        const int PAIRS_SIZE = m_flippable_variable_ptr_pairs.size();

        this->m_moves.clear();
        this->m_flags.clear();

        this->m_moves.resize(2 * PAIRS_SIZE);
        this->m_flags.resize(2 * PAIRS_SIZE);

        for (int i = 0; i < PAIRS_SIZE; i++) {
            auto &move = this->m_moves[2 * i];

            move.as_bivariable();
            move.type = MoveType::TwoFlip;
            move.bivariable.alterations[0].first =
                m_flippable_variable_ptr_pairs[i].first;
            move.bivariable.alterations[0].second = 1;
            move.bivariable.alterations[1].first =
                m_flippable_variable_ptr_pairs[i].second;
            move.bivariable.alterations[1].second     = 0;
            move.bivariable.associated_constraint_ptr = nullptr;
            move.is_univariable_move                  = false;
            move.is_bivariable_move                   = true;
            move.is_selection_move                    = false;
            move.is_special_neighborhood_move         = true;
            move.is_available                         = true;
            move.overlap_rate                         = 0.0;
            move.setup_hash();

            this->m_moves[2 * i + 1] = move;

            this->m_moves[2 * i + 1].bivariable.alterations[0].second = 0;
            this->m_moves[2 * i + 1].bivariable.alterations[1].second = 1;
        }
        this->setup_to_move_indices();
    }
    /*************************************************************************/
    inline void setup(
        const std::vector<
            std::pair<model_component::Variable<T_Variable, T_Expression> *,
                      model_component::Variable<T_Variable, T_Expression> *>>
            &a_FLIPPABLE_VARIABLE_PTR_PAIRS) {
        this->initialize();
        m_flippable_variable_ptr_pairs = a_FLIPPABLE_VARIABLE_PTR_PAIRS;
        this->setup_moves();
    }

    /*************************************************************************/
    inline bool is_acceptable(
        const Move<T_Variable, T_Expression> &a_MOVE) const noexcept {
        if (!a_MOVE.is_available) {
            return false;
        }
        if (a_MOVE.is_bivariable_move) {
            return a_MOVE.bivariable.alterations[0].first->value() !=
                       a_MOVE.bivariable.alterations[0].second &&
                   a_MOVE.bivariable.alterations[1].first->value() !=
                       a_MOVE.bivariable.alterations[1].second;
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
        m_flippable_variable_ptr_pairs.erase(
            std::remove_if(m_flippable_variable_ptr_pairs.begin(),
                           m_flippable_variable_ptr_pairs.end(),
                           [](const auto &a_PAIR) {
                               return a_PAIR.first->is_fixed() ||
                                      a_PAIR.second->is_fixed();
                           }),
            m_flippable_variable_ptr_pairs.end());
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
            *a_OBJECTIVE_IMPROVABLE_VARIABLE_PTRS,
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            *a_FEASIBILITY_IMPROVABLE_VARIABLE_PTRS,
        std::vector<Move<T_Variable, T_Expression> *> *a_move_ptrs,
        const bool a_IS_GLOBAL_SEARCH = false) override {
        this->collect_moves_implementation(
            a_OBJECTIVE_IMPROVABLE_VARIABLE_PTRS,
            a_FEASIBILITY_IMPROVABLE_VARIABLE_PTRS, a_move_ptrs,
            a_IS_GLOBAL_SEARCH,
            [this]([[maybe_unused]] const int a_MOVE_INDEX, const auto &a_MOVE,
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
