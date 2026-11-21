/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_CONSTANT_RATIO_INTEGERS_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_CONSTANT_RATIO_INTEGERS_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class ConstantRatioIntegersMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    std::vector<
        model_component::ConstraintMultinomial<T_Variable, T_Expression>>
                        m_binomials;
    std::vector<double> m_coefficients;

   public:
    /*************************************************************************/
    ConstantRatioIntegersMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    void setup_moves(void) {
        const int BINOMIALS_SIZE = m_binomials.size();

        this->m_moves.clear();
        this->m_flags.clear();

        this->m_moves.resize(2 * BINOMIALS_SIZE);
        this->m_flags.resize(2 * BINOMIALS_SIZE);

        for (int i = 0; i < BINOMIALS_SIZE; i++) {
            auto &move = this->m_moves[2 * i];

            move.as_bivariable();
            move.type = MoveType::ConstantRatioIntegers;

            auto &sensitivities =
                m_binomials[i].constraint_ptr->expression().sensitivities();

            if (m_binomials[i].constraint_ptr->key_variable_ptr() ==
                m_binomials[i].variable_ptrs[0]) {
                move.bivariable.alterations[0].first =
                    m_binomials[i].variable_ptrs[1];
                move.bivariable.alterations[0].second = 0;
                move.bivariable.alterations[1].first =
                    m_binomials[i].variable_ptrs[0];
                move.bivariable.alterations[1].second = 0;
                m_coefficients[i] =
                    -sensitivities.at(m_binomials[i].variable_ptrs[1]) /
                    sensitivities.at(m_binomials[i].variable_ptrs[0]);
            } else {
                move.bivariable.alterations[0].first =
                    m_binomials[i].variable_ptrs[0];
                move.bivariable.alterations[0].second = 0;
                move.bivariable.alterations[1].first =
                    m_binomials[i].variable_ptrs[1];
                move.bivariable.alterations[1].second = 0;
                m_coefficients[i] =
                    -sensitivities.at(m_binomials[i].variable_ptrs[0]) /
                    sensitivities.at(m_binomials[i].variable_ptrs[1]);
            }

            move.bivariable.associated_constraint_ptr =
                m_binomials[i].constraint_ptr;
            move.is_univariable_move          = false;
            move.is_bivariable_move           = true;
            move.is_selection_move            = false;
            move.is_special_neighborhood_move = true;
            move.is_available                 = true;
            move.overlap_rate                 = 0.0;

            this->m_moves[2 * i + 1] = move;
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
         * Convert constraint objects to BinomialConstraint objects.
         */
        m_binomials = convert_to_binomial_constraints(CONSTRAINT_PTRS, false);
        m_coefficients.resize(m_binomials.size());
        this->setup_moves();
    }

    /*************************************************************************/
    inline void refresh_move(const int a_MOVE_INDEX) noexcept {
        const int BINOMIAL_INDEX = a_MOVE_INDEX / 2;
        const int DIRECTION      = (a_MOVE_INDEX % 2 == 0) ? 1 : -1;
        auto     &move           = this->m_moves[a_MOVE_INDEX];
        move.bivariable.alterations[0].second =
            move.bivariable.alterations[0].first->value() + DIRECTION;
        move.bivariable.alterations[1].second =
            move.bivariable.alterations[0].second *
            m_coefficients[BINOMIAL_INDEX];
    }

    /*************************************************************************/
    inline bool is_acceptable(
        const Move<T_Variable, T_Expression> &a_MOVE) const noexcept {
        if (!a_MOVE.is_available) {
            return false;
        }
        if (!a_MOVE.bivariable.associated_constraint_ptr->is_feasible()) {
            return false;
        }
        if (a_MOVE.has_bound_violation()) {
            return false;
        }
        return true;
    }

    /*************************************************************************/
    inline void remove_moves_on_fixed_variables(void) override {
        m_binomials.erase(
            std::remove_if(m_binomials.begin(), m_binomials.end(),
                           [](const auto &a_BINOMIAL) {
                               return a_BINOMIAL.variable_ptrs[0]->is_fixed() ||
                                      a_BINOMIAL.variable_ptrs[1]->is_fixed();
                           }),
            m_binomials.end());
        m_coefficients.resize(m_binomials.size());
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
            *a_objective_improvable_variable_ptrs,
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            *a_feasibility_improvable_variable_ptrs,
        std::vector<Move<T_Variable, T_Expression> *> *a_move_ptrs,
        const bool a_IS_GLOBAL_SEARCH = false) override {
        this->collect_moves_implementation(
            a_objective_improvable_variable_ptrs,
            a_feasibility_improvable_variable_ptrs, a_move_ptrs,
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