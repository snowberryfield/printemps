/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_CONSTANT_DIFFERENCE_INTEGERS_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_CONSTANT_DIFFERENCE_INTEGERS_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class ConstantDifferenceIntegersMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    std::vector<
        model_component::ConstraintMultinomial<T_Variable, T_Expression>>
        m_binomials;

   public:
    /*************************************************************************/
    ConstantDifferenceIntegersMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    inline void setup_moves(void) {
        setup_bivariable_binomial_moves(m_binomials,
                                        MoveType::ConstantDifferenceIntegers,
                                        &this->m_moves, &this->m_flags);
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
        const auto CONSTRAINT_PTRS =
            extract_effective_constraint_ptrs(a_RAW_CONSTRAINT_PTRS);

        /**
         * Convert constraint objects to BinomialConstraint objects.
         */
        m_binomials = convert_to_binomial_constraints(CONSTRAINT_PTRS, false);
        this->setup_moves();
    }

    /*************************************************************************/
    inline void refresh_move(const int a_MOVE_INDEX) noexcept {
        const int   BINOMIAL_INDEX = a_MOVE_INDEX / 2;
        const int   DIRECTION      = (a_MOVE_INDEX % 2 == 0) ? 1 : -1;
        auto       &move           = this->m_moves[a_MOVE_INDEX];
        const auto &BINOMIAL       = m_binomials[BINOMIAL_INDEX];
        move.bivariable.alterations[0].second =
            BINOMIAL.variable_ptrs[0]->value() + DIRECTION;
        move.bivariable.alterations[1].second =
            BINOMIAL.constant_value + move.bivariable.alterations[0].second;
    }

    /*************************************************************************/
    inline bool is_acceptable(
        const Move<T_Variable, T_Expression> &a_MOVE) const noexcept {
        return a_MOVE.is_acceptable_bivariable_move();
    }

    /*************************************************************************/
    inline void remove_moves_on_fixed_variables(void) override {
        erase_fixed_binomials(&m_binomials);
        this->setup_moves();
    }

    /*************************************************************************/
    inline void collect_all_moves(
        std::vector<Move<T_Variable, T_Expression> *> *a_move_ptrs) override {
        const int MOVES_SIZE = static_cast<int>(this->m_moves.size());
        for (int i = 0; i < MOVES_SIZE; i++) {
            this->refresh_move(i);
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
            [this](const int a_MOVE_INDEX, auto &a_MOVE,
                   [[maybe_unused]] const auto *a_VARIABLE_PTR) noexcept {
                this->refresh_move(a_MOVE_INDEX);
                return this->is_acceptable(a_MOVE);
            });
    }
};
}  // namespace printemps::neighborhood
#endif
/*****************************************************************************/
// END
/*****************************************************************************/