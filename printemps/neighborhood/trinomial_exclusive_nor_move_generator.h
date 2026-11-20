/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_TRINOMIAL_EXCLUSIVE_NOR_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_TRINOMIAL_EXCLUSIVE_NOR_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class TrinomialExclusiveNORMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    std::vector<
        model_component::ConstraintMultinomial<T_Variable, T_Expression>>
        m_trinomials;

   public:
    /*************************************************************************/
    TrinomialExclusiveNORMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    void setup_moves(void) {
        const int TRINOMIALS_SIZE = m_trinomials.size();

        this->m_moves.clear();
        this->m_flags.clear();

        this->m_moves.resize(2 * TRINOMIALS_SIZE);
        this->m_flags.resize(2 * TRINOMIALS_SIZE);

        for (int i = 0; i < TRINOMIALS_SIZE; i++) {
            auto &move = this->m_moves[2 * i];

            move.as_general();
            move.general.associated_constraint_ptr =
                m_trinomials[i].constraint_ptr;
            move.type = MoveType::TrinomialExclusiveNOR;
            move.general.alterations.emplace_back(
                m_trinomials[i].variable_ptrs[0], 0);
            move.general.alterations.emplace_back(
                m_trinomials[i].variable_ptrs[1], 0);
            move.general.alterations.emplace_back(
                m_trinomials[i].variable_ptrs[2], 0);
            move.is_univariable_move          = false;
            move.is_selection_move            = false;
            move.is_special_neighborhood_move = true;
            move.is_available                 = true;
            move.overlap_rate                 = 0.0;
            move.setup_related_constraint_ptrs();

            this->m_moves[2 * i + 1] = move;

            this->m_moves[2 * i + 1].general.alterations[0].second = 1;
            this->m_moves[2 * i + 1].general.alterations[1].second = 1;
            this->m_moves[2 * i + 1].general.alterations[2].second = 1;
        }
        this->setup_to_move_indices();
    }
    /*************************************************************************/
    void setup(const std::vector<model_component::Constraint<
                   T_Variable, T_Expression> *> &a_RAW_CONSTRAINT_PTRS) {
        this->initialize();
        /**
         * Exclude constraints which contain fixed variables or selection
         * variables.
         */
        const auto CONSTRAINT_PTRS =
            extract_effective_constraint_ptrs(a_RAW_CONSTRAINT_PTRS);

        /**
         * Convert constraint objects to TrinomialConstraint objects.
         */
        m_trinomials = convert_to_trinomial_constraints(CONSTRAINT_PTRS);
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
        m_trinomials.erase(
            std::remove_if(
                m_trinomials.begin(), m_trinomials.end(),
                [](const auto &a_TRINOMIAL) {
                    return a_TRINOMIAL.variable_ptrs[0]->is_fixed() ||
                           a_TRINOMIAL.variable_ptrs[1]->is_fixed() ||
                           a_TRINOMIAL.variable_ptrs[2]->is_fixed();
                }),
            m_trinomials.end());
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
