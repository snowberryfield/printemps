/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_PARTIAL_FEASIBLE_ENUMERATION_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_PARTIAL_FEASIBLE_ENUMERATION_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class PartialFeasibleEnumerationMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    std::vector<model_component::ConstraintGroup<T_Variable, T_Expression>>
        m_constraint_groups;

   public:
    /*************************************************************************/
    PartialFeasibleEnumerationMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    void setup_moves(void) {
        /**
         * Setup move objects.
         */
        int moves_size = 0;
        for (const auto &constraint_group : m_constraint_groups) {
            moves_size += constraint_group.solutions.size();
        }

        this->m_moves.clear();
        this->m_flags.clear();

        this->m_moves.resize(moves_size);
        this->m_flags.resize(moves_size);

        int index = 0;
        for (const auto &constraint_group : m_constraint_groups) {
            for (const auto &solution : constraint_group.solutions) {
                auto &move = this->m_moves[index++];

                move.as_general();
                move.general.associated_constraint_ptr = nullptr;
                move.type                = MoveType::PartialFeasibleEnumeration;
                move.general.alterations = solution;
                move.is_univariable_move = false;
                move.is_selection_move   = false;
                move.is_special_neighborhood_move = true;
                move.is_available                 = true;
                move.overlap_rate                 = 0.0;
                move.setup_related_constraint_ptrs();
            }
        }
        this->setup_to_move_indices();
    }
    /*************************************************************************/
    void setup(const std::vector<model_component::ConstraintGroup<
                   T_Variable, T_Expression>> &a_SMALL_CONSTRAINT_GROUPS) {
        this->initialize();
        m_constraint_groups.clear();
        m_constraint_groups.reserve(a_SMALL_CONSTRAINT_GROUPS.size());
        for (const auto &constraint_group : a_SMALL_CONSTRAINT_GROUPS) {
            bool has_selection_variable = false;
            for (const auto *variable_ptr : constraint_group.variable_ptrs) {
                if (variable_ptr->type() ==
                    model_component::VariableType::Selection) {
                    has_selection_variable = true;
                    break;
                }
            }
            if (!has_selection_variable) {
                m_constraint_groups.push_back(constraint_group);
            }
        }
        this->setup_moves();
    }

    /*************************************************************************/
    inline bool is_acceptable(
        const Move<T_Variable, T_Expression> &a_MOVE,
        const model_component::Variable<T_Variable, T_Expression>
            *a_VARIABLE_PTR = nullptr) const noexcept {
        if (!a_MOVE.is_available) {
            return false;
        }
        if (a_VARIABLE_PTR != nullptr) {
            for (const auto &alteration : a_MOVE.general.alterations) {
                if (alteration.first == a_VARIABLE_PTR) {
                    return alteration.first->value() != alteration.second;
                }
            }
        }
        for (const auto &alteration : a_MOVE.general.alterations) {
            if (alteration.first->value() != alteration.second) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline void remove_moves_on_fixed_variables(void) override {
        for (auto &group : m_constraint_groups) {
            group.solutions.erase(
                std::remove_if(group.solutions.begin(), group.solutions.end(),
                               [](const auto &a_SOLUTION) {
                                   for (const auto &alteration : a_SOLUTION) {
                                       if (alteration.first->is_fixed()) {
                                           return true;
                                       }
                                   }
                                   return false;
                               }),
                group.solutions.end());
        }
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
                   const auto                *a_VARIABLE_PTR) noexcept {
                return this->is_acceptable(a_MOVE, a_VARIABLE_PTR);
            });
    }
};
}  // namespace printemps::neighborhood
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
