/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_VARIABLE_BOUND_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_VARIABLE_BOUND_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class VariableBoundMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    std::vector<
        model_component::ConstraintMultinomial<T_Variable, T_Expression>>
        m_binomials;

   public:
    /*************************************************************************/
    VariableBoundMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    inline void setup_moves(void) {
        const int BINOMIALS_SIZE = m_binomials.size();

        this->m_moves.clear();
        this->m_flags.clear();

        this->m_moves.resize(4 * BINOMIALS_SIZE);
        this->m_flags.resize(4 * BINOMIALS_SIZE);

        for (int i = 0; i < BINOMIALS_SIZE; i++) {
            auto &move = this->m_moves[4 * i];

            move.as_bivariable();
            move.type = MoveType::VariableBound;
            move.bivariable.alterations[0].first =
                m_binomials[i].variable_ptrs[0];
            move.bivariable.alterations[0].second = 0;
            move.bivariable.alterations[1].first =
                m_binomials[i].variable_ptrs[1];
            move.bivariable.alterations[1].second = 0;
            move.bivariable.associated_constraint_ptr =
                m_binomials[i].constraint_ptr;
            move.is_univariable_move          = false;
            move.is_bivariable_move           = true;
            move.is_selection_move            = false;
            move.is_special_neighborhood_move = true;
            move.is_available                 = true;
            move.overlap_rate                 = 0.0;

            this->m_moves[4 * i + 1] = move;
            this->m_moves[4 * i + 2] = move;
            this->m_moves[4 * i + 3] = move;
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
        const auto CONSTRAINT_PTRS =
            extract_effective_constraint_ptrs(a_RAW_CONSTRAINT_PTRS);

        /**
         * Convert constraint objects to BinomialConstraint objects.
         */
        m_binomials = convert_to_binomial_constraints(CONSTRAINT_PTRS, true);
        this->setup_moves();
    }

    /*************************************************************************/
    inline void refresh_move(const int a_MOVE_INDEX) noexcept {
        const int   BINOMIAL_INDEX = a_MOVE_INDEX / 4;
        const int   MOD            = a_MOVE_INDEX % 4;
        auto       &move           = this->m_moves[a_MOVE_INDEX];
        const auto &BINOMIAL       = m_binomials[BINOMIAL_INDEX];

        if (MOD == 0) {
            const double TARGET_TEMPORARY =
                (-BINOMIAL.constant_value -
                 BINOMIAL.coefficients[0] *
                     (BINOMIAL.variable_ptrs[0]->value() + 1)) /
                BINOMIAL.coefficients[1];
            T_Variable target = 0;
            if ((BINOMIAL.coefficients[1] > 0 &&
                 BINOMIAL.sense == model_component::ConstraintSense::Less) ||
                (BINOMIAL.coefficients[1] < 0 &&
                 BINOMIAL.sense == model_component::ConstraintSense::Greater)) {
                target = static_cast<T_Variable>(std::floor(TARGET_TEMPORARY));
            } else {
                target = static_cast<T_Variable>(std::ceil(TARGET_TEMPORARY));
            }
            move.bivariable.alterations[0].second =
                BINOMIAL.variable_ptrs[0]->value() + 1;
            move.bivariable.alterations[1].second = target;
        } else if (MOD == 1) {
            const double TARGET_TEMPORARY =
                (-BINOMIAL.constant_value -
                 BINOMIAL.coefficients[0] *
                     (BINOMIAL.variable_ptrs[0]->value() - 1)) /
                BINOMIAL.coefficients[1];
            T_Variable target = 0;
            if ((BINOMIAL.coefficients[1] > 0 &&
                 BINOMIAL.sense == model_component::ConstraintSense::Less) ||
                (BINOMIAL.coefficients[1] < 0 &&
                 BINOMIAL.sense == model_component::ConstraintSense::Greater)) {
                target = static_cast<T_Variable>(std::floor(TARGET_TEMPORARY));
            } else {
                target = static_cast<T_Variable>(std::ceil(TARGET_TEMPORARY));
            }
            move.bivariable.alterations[0].second =
                BINOMIAL.variable_ptrs[0]->value() - 1;
            move.bivariable.alterations[1].second = target;
        } else if (MOD == 2) {
            const double TARGET_TEMPORARY =
                (-BINOMIAL.constant_value -
                 BINOMIAL.coefficients[1] *
                     (BINOMIAL.variable_ptrs[1]->value() + 1)) /
                BINOMIAL.coefficients[0];
            T_Variable target = 0;
            if ((BINOMIAL.coefficients[0] > 0 &&
                 BINOMIAL.sense == model_component::ConstraintSense::Less) ||
                (BINOMIAL.coefficients[0] < 0 &&
                 BINOMIAL.sense == model_component::ConstraintSense::Greater)) {
                target = static_cast<T_Variable>(std::floor(TARGET_TEMPORARY));
            } else {
                target = static_cast<T_Variable>(std::ceil(TARGET_TEMPORARY));
            }
            move.bivariable.alterations[0].second = target;
            move.bivariable.alterations[1].second =
                BINOMIAL.variable_ptrs[1]->value() + 1;
        } else {
            const double TARGET_TEMPORARY =
                (-BINOMIAL.constant_value -
                 BINOMIAL.coefficients[1] *
                     (BINOMIAL.variable_ptrs[1]->value() - 1)) /
                BINOMIAL.coefficients[0];
            T_Variable target = 0;
            if ((BINOMIAL.coefficients[0] > 0 &&
                 BINOMIAL.sense == model_component::ConstraintSense::Less) ||
                (BINOMIAL.coefficients[0] < 0 &&
                 BINOMIAL.sense == model_component::ConstraintSense::Greater)) {
                target = static_cast<T_Variable>(std::floor(TARGET_TEMPORARY));
            } else {
                target = static_cast<T_Variable>(std::ceil(TARGET_TEMPORARY));
            }
            move.bivariable.alterations[0].second = target;
            move.bivariable.alterations[1].second =
                BINOMIAL.variable_ptrs[1]->value() - 1;
        }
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
