/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_NEIGHBORHOOD_H__
#define PRINTEMPS_NEIGHBORHOOD_NEIGHBORHOOD_H__

#include "move_type.h"
#include "move.h"

#include "binary_move_generator.h"
#include "integer_move_generator.h"
#include "selection_move_generator.h"
#include "exclusive_or_move_generator.h"
#include "exclusive_nor_move_generator.h"
#include "inverted_integers_move_generator.h"
#include "balanced_integers_move_generator.h"
#include "constant_sum_integers_move_generator.h"
#include "constant_difference_integers_move_generator.h"
#include "constant_ratio_integers_move_generator.h"
#include "aggregation_move_generator.h"
#include "precedence_move_generator.h"
#include "variable_bound_move_generator.h"
#include "soft_selection_move_generator.h"
#include "trinomial_exclusive_nor_move_generator.h"
#include "chain_move_generator.h"
#include "two_flip_move_generator.h"
#include "partial_feasible_enumeration_move_generator.h"

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Neighborhood {
   private:
    BinaryMoveGenerator<T_Variable, T_Expression>    m_binary;
    IntegerMoveGenerator<T_Variable, T_Expression>   m_integer;
    SelectionMoveGenerator<T_Variable, T_Expression> m_selection;

    ExclusiveORMoveGenerator<T_Variable, T_Expression>      m_exclusive_or;
    ExclusiveNORMoveGenerator<T_Variable, T_Expression>     m_exclusive_nor;
    InvertedIntegersMoveGenerator<T_Variable, T_Expression> m_inverted_integers;
    BalancedIntegersMoveGenerator<T_Variable, T_Expression> m_balanced_integers;
    ConstantSumIntegersMoveGenerator<T_Variable, T_Expression>
        m_constant_sum_integers;
    ConstantDifferenceIntegersMoveGenerator<T_Variable, T_Expression>
        m_constant_difference_integers;
    ConstantRatioIntegersMoveGenerator<T_Variable, T_Expression>
        m_constant_ratio_integers;

    AggregationMoveGenerator<T_Variable, T_Expression>   m_aggregation;
    PrecedenceMoveGenerator<T_Variable, T_Expression>    m_precedence;
    VariableBoundMoveGenerator<T_Variable, T_Expression> m_variable_bound;
    SoftSelectionMoveGenerator<T_Variable, T_Expression> m_soft_selection;
    TrinomialExclusiveNORMoveGenerator<T_Variable, T_Expression>
                                                   m_trinomial_exclusive_nor;
    ChainMoveGenerator<T_Variable, T_Expression>   m_chain;
    TwoFlipMoveGenerator<T_Variable, T_Expression> m_two_flip;
    PartialFeasibleEnumerationMoveGenerator<T_Variable, T_Expression>
        m_partial_feasible_enumeration;

    std::vector<AbstractMoveGenerator<T_Variable, T_Expression> *>
        m_move_generator_ptrs;
    std::vector<AbstractMoveGenerator<T_Variable, T_Expression> *>
        m_special_move_generator_ptrs;

    std::vector<Move<T_Variable, T_Expression> *> m_move_ptrs;

    const model::Model<T_Variable, T_Expression> *m_model_ptr;

    int m_number_of_updated_moves;

   public:
    /*************************************************************************/
    Neighborhood(void) {
        this->initialize();
    }

    /*************************************************************************/
    void initialize(void) {
        m_model_ptr = nullptr;
        m_binary.initialize();
        m_integer.initialize();
        m_selection.initialize();
        m_precedence.initialize();
        m_exclusive_or.initialize();
        m_exclusive_nor.initialize();
        m_inverted_integers.initialize();
        m_balanced_integers.initialize();
        m_constant_sum_integers.initialize();
        m_constant_difference_integers.initialize();
        m_constant_ratio_integers.initialize();
        m_aggregation.initialize();
        m_variable_bound.initialize();
        m_soft_selection.initialize();
        m_trinomial_exclusive_nor.initialize();
        m_chain.initialize();
        m_two_flip.initialize();
        m_partial_feasible_enumeration.initialize();

        m_move_generator_ptrs = {&m_binary,                        //
                                 &m_integer,                       //
                                 &m_selection,                     //
                                 &m_two_flip,                      //
                                 &m_exclusive_or,                  //
                                 &m_exclusive_nor,                 //
                                 &m_trinomial_exclusive_nor,       //
                                 &m_soft_selection,                //
                                 &m_partial_feasible_enumeration,  //
                                 &m_inverted_integers,             //
                                 &m_balanced_integers,             //
                                 &m_constant_difference_integers,  //
                                 &m_constant_ratio_integers,       //
                                 &m_constant_sum_integers,         //
                                 &m_precedence,                    //
                                 &m_aggregation,                   //
                                 &m_variable_bound,                //
                                 &m_chain};

        m_special_move_generator_ptrs = {&m_two_flip,                      //
                                         &m_exclusive_or,                  //
                                         &m_exclusive_nor,                 //
                                         &m_trinomial_exclusive_nor,       //
                                         &m_soft_selection,                //
                                         &m_partial_feasible_enumeration,  //
                                         &m_inverted_integers,             //
                                         &m_balanced_integers,             //
                                         &m_constant_difference_integers,  //
                                         &m_constant_ratio_integers,       //
                                         &m_constant_sum_integers,         //
                                         &m_precedence,                    //
                                         &m_aggregation,                   //
                                         &m_variable_bound,                //
                                         &m_chain};

        m_move_ptrs.clear();

        m_number_of_updated_moves = 0;
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr,
                      const option::Option                   &a_OPTION) {
        m_model_ptr           = a_model_ptr;
        auto &variable_type   = a_model_ptr->reference().variable_type;
        auto &constraint_type = a_model_ptr->reference().constraint_type;

        m_binary.setup(variable_type.binary_variable_ptrs, a_model_ptr);
        m_integer.setup(variable_type.integer_variable_ptrs, a_model_ptr);
        m_selection.setup(variable_type.selection_variable_ptrs, a_model_ptr);

        if (a_OPTION.neighborhood.is_enabled_exclusive_or_move) {
            m_exclusive_or.setup(constraint_type.exclusive_or_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_exclusive_nor_move) {
            m_exclusive_nor.setup(constraint_type.exclusive_nor_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_inverted_integers_move) {
            m_inverted_integers.setup(constraint_type.inverted_integers_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_balanced_integers_move) {
            m_balanced_integers.setup(constraint_type.balanced_integers_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_constant_sum_integers_move) {
            m_constant_sum_integers.setup(
                constraint_type.constant_sum_integers_ptrs);
        }

        if (a_OPTION.neighborhood
                .is_enabled_constant_difference_integers_move) {
            m_constant_difference_integers.setup(
                constraint_type.constant_difference_integers_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_constant_ratio_integers_move) {
            m_constant_ratio_integers.setup(
                constraint_type.constant_ratio_integers_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_aggregation_move) {
            m_aggregation.setup(constraint_type.aggregation_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_precedence_move) {
            m_precedence.setup(constraint_type.precedence_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_variable_bound_move) {
            m_variable_bound.setup(constraint_type.variable_bound_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_trinomial_exclusive_nor_move) {
            m_trinomial_exclusive_nor.setup(
                constraint_type.trinomial_exclusive_nor_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_soft_selection_move) {
            m_soft_selection.setup(constraint_type.soft_selection_ptrs);
        }

        if (a_OPTION.neighborhood.is_enabled_chain_move) {
            m_chain.setup(a_model_ptr);
        }

        if (a_OPTION.neighborhood.is_enabled_two_flip_move &&
            a_model_ptr->flippable_variable_ptr_pairs().size() > 0) {
            m_two_flip.setup(a_model_ptr->flippable_variable_ptr_pairs());
        }

        if (a_OPTION.neighborhood
                .is_enabled_partial_feasible_enumeration_move) {
            m_partial_feasible_enumeration.setup(
                a_model_ptr->partial_feasible_enumerator()
                    .small_constraint_groups());
        }

        int total_max_moves = 0;
        for (const auto &move_generator_ptr : m_move_generator_ptrs) {
            if (move_generator_ptr->is_enabled()) {
                total_max_moves += move_generator_ptr->moves().size();
            }
        }
        m_move_ptrs.reserve(total_max_moves);
    }

    /*************************************************************************/
    inline void notify_move_applied(
        const Move<T_Variable, T_Expression> &a_MOVE) noexcept {
        if (a_MOVE.is_univariable_move) {
            auto *VARIABLE_PTR = a_MOVE.univariable.variable_ptr;
            if (VARIABLE_PTR != nullptr) {
                m_integer.refresh_moves(VARIABLE_PTR);
                m_selection.refresh_moves(VARIABLE_PTR);
            }
        } else {
            for (const auto &ALTERATION : a_MOVE.general.alterations) {
                auto *VARIABLE_PTR = ALTERATION.first;
                if (VARIABLE_PTR != nullptr) {
                    m_integer.refresh_moves(VARIABLE_PTR);
                    m_selection.refresh_moves(VARIABLE_PTR);
                }
            }
        }
    }

    /*************************************************************************/
    inline void update_moves(const bool a_ACCEPT_ALL,                     //
                             const bool a_ACCEPT_OBJECTIVE_IMPROVABLE,    //
                             const bool a_ACCEPT_FEASIBILITY_IMPROVABLE,  //
                             [[maybe_unused]] const bool a_IS_ENABLED_PARALLEL,
                             [[maybe_unused]] const int  a_NUMBER_OF_THREADS,
                             const bool                  a_IS_GLOBAL_SEARCH = false) {
        m_move_ptrs.clear();
        int number_of_updated_moves = 0;

        if (a_ACCEPT_ALL) {
            for (auto *move_generator_ptr : m_move_generator_ptrs) {
                if (move_generator_ptr->is_enabled()) {
                    move_generator_ptr->collect_all_moves(&m_move_ptrs);
                    number_of_updated_moves +=
                        move_generator_ptr->moves().size();
                }
            }
            m_number_of_updated_moves = number_of_updated_moves;
            return;
        }

        if (m_model_ptr != nullptr) {
            const auto *OBJECTIVE_IMPROVABLE_VARIABLES_PTR =
                a_ACCEPT_OBJECTIVE_IMPROVABLE
                    ? &m_model_ptr->objective_improvable_variable_ptrs()
                    : nullptr;
            const auto *FEASIBILITY_IMPROVABLE_VARIABLES_PTR =
                a_ACCEPT_FEASIBILITY_IMPROVABLE
                    ? &m_model_ptr->feasibility_improvable_variable_ptrs()
                    : nullptr;

            for (auto *move_generator_ptr : m_move_generator_ptrs) {
                if (move_generator_ptr->is_enabled()) {
                    move_generator_ptr->collect_moves(
                        OBJECTIVE_IMPROVABLE_VARIABLES_PTR,
                        FEASIBILITY_IMPROVABLE_VARIABLES_PTR, &m_move_ptrs,
                        a_IS_GLOBAL_SEARCH);
                    number_of_updated_moves +=
                        move_generator_ptr->moves().size();
                }
            }
        }
        m_number_of_updated_moves = number_of_updated_moves;
    }

    /*************************************************************************/
    inline void remove_moves_on_fixed_variables(void) {
        for (auto &&move_generator_ptr : m_special_move_generator_ptrs) {
            move_generator_ptr->remove_moves_on_fixed_variables();
        }
    }

    /*************************************************************************/
    inline std::vector<Move<T_Variable, T_Expression> *> &move_ptrs(
        void) noexcept {
        return m_move_ptrs;
    }

    /*************************************************************************/
    inline const std::vector<Move<T_Variable, T_Expression> *> &move_ptrs(
        void) const noexcept {
        return m_move_ptrs;
    }

    /*************************************************************************/
    inline void shuffle_moves(std::mt19937 *a_mt19937_ptr) noexcept {
        std::shuffle(m_move_ptrs.begin(), m_move_ptrs.end(), *a_mt19937_ptr);
    }

    /*************************************************************************/
    inline void reset_special_neighborhood_moves_availability(void) noexcept {
        for (auto &&move_generator_ptr : m_special_move_generator_ptrs) {
            move_generator_ptr->reset_availability();
        }
    }

    /*************************************************************************/
    inline bool is_enabled_special_neighborhood_move(void) const {
        for (auto &&move_generator_ptr : m_special_move_generator_ptrs) {
            if (move_generator_ptr->is_enabled()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline void disable_special_neighborhood_moves(void) {
        for (auto &&move_generator_ptr : m_special_move_generator_ptrs) {
            move_generator_ptr->disable();
        }
    }

    /*************************************************************************/
    inline void enable_special_neighborhood_moves(void) {
        for (auto &&move_generator_ptr : m_special_move_generator_ptrs) {
            if (move_generator_ptr->moves().size() > 0) {
                move_generator_ptr->enable();
                move_generator_ptr->reset_availability();
            }
        }
    }

    /*************************************************************************/
    inline void enable_default_moves(
        const option::NeighborhoodOption &a_OPTION) {
        if (a_OPTION.is_enabled_binary_move && m_binary.moves().size() > 0) {
            m_binary.enable();
        }

        if (a_OPTION.is_enabled_integer_move && m_integer.moves().size() > 0) {
            m_integer.enable();
        }

        if (a_OPTION.selection_mode != option::selection_mode::Off &&
            m_selection.moves().size() > 0) {
            m_selection.enable();
        }
    }

    /*************************************************************************/
    inline BinaryMoveGenerator      //
        <T_Variable, T_Expression>  //
            &binary(void) noexcept {
        return m_binary;
    }

    /*************************************************************************/
    inline const BinaryMoveGenerator  //
        <T_Variable, T_Expression>    //
            &binary(void) const noexcept {
        return m_binary;
    }

    /*************************************************************************/
    inline IntegerMoveGenerator     //
        <T_Variable, T_Expression>  //
            &integer(void) noexcept {
        return m_integer;
    }

    /*************************************************************************/
    inline const IntegerMoveGenerator  //
        <T_Variable, T_Expression>     //
            &integer(void) const noexcept {
        return m_integer;
    }

    /*************************************************************************/
    inline SelectionMoveGenerator   //
        <T_Variable, T_Expression>  //
            &selection(void) noexcept {
        return m_selection;
    }

    /*************************************************************************/
    inline const SelectionMoveGenerator  //
        <T_Variable, T_Expression>       //
            &selection(void) const noexcept {
        return m_selection;
    }

    /*************************************************************************/
    inline ExclusiveORMoveGenerator  //
        <T_Variable, T_Expression>   //
            &exclusive_or(void) noexcept {
        return m_exclusive_or;
    }

    /*************************************************************************/
    inline const ExclusiveORMoveGenerator  //
        <T_Variable, T_Expression>         //
            &exclusive_or(void) const noexcept {
        return m_exclusive_or;
    }

    /*************************************************************************/
    inline ExclusiveNORMoveGenerator  //
        <T_Variable, T_Expression>    //
            &exclusive_nor(void) noexcept {
        return m_exclusive_nor;
    }

    /*************************************************************************/
    inline const ExclusiveNORMoveGenerator  //
        <T_Variable, T_Expression>          //
            &exclusive_nor(void) const noexcept {
        return m_exclusive_nor;
    }

    /*************************************************************************/
    inline InvertedIntegersMoveGenerator  //
        <T_Variable, T_Expression>        //
            &inverted_integers(void) noexcept {
        return m_inverted_integers;
    }

    /*************************************************************************/
    inline const InvertedIntegersMoveGenerator  //
        <T_Variable, T_Expression>              //
            &inverted_integers(void) const noexcept {
        return m_inverted_integers;
    }

    /*************************************************************************/
    inline BalancedIntegersMoveGenerator  //
        <T_Variable, T_Expression>        //
            &balanced_integers(void) noexcept {
        return m_balanced_integers;
    }

    /*************************************************************************/
    inline const BalancedIntegersMoveGenerator  //
        <T_Variable, T_Expression>              //
            &balanced_integers(void) const noexcept {
        return m_balanced_integers;
    }

    /*************************************************************************/
    inline ConstantSumIntegersMoveGenerator  //
        <T_Variable, T_Expression>           //
            &constant_sum_integers(void) noexcept {
        return m_constant_sum_integers;
    }

    /*************************************************************************/
    inline const ConstantSumIntegersMoveGenerator  //
        <T_Variable, T_Expression>                 //
            &constant_sum_integers(void) const noexcept {
        return m_constant_sum_integers;
    }

    /*************************************************************************/
    inline ConstantDifferenceIntegersMoveGenerator  //
        <T_Variable, T_Expression>                  //
            &constant_difference_integers(void) noexcept {
        return m_constant_difference_integers;
    }

    /*************************************************************************/
    inline const ConstantDifferenceIntegersMoveGenerator  //
        <T_Variable, T_Expression>                        //
            &constant_difference_integers(void) const noexcept {
        return m_constant_difference_integers;
    }

    /*************************************************************************/
    inline ConstantRatioIntegersMoveGenerator  //
        <T_Variable, T_Expression>             //
            &constant_ratio_integers(void) noexcept {
        return m_constant_ratio_integers;
    }

    /*************************************************************************/
    inline const ConstantRatioIntegersMoveGenerator  //
        <T_Variable, T_Expression>                   //
            &constant_ratio_integers(void) const noexcept {
        return m_constant_ratio_integers;
    }

    /*************************************************************************/
    inline AggregationMoveGenerator  //
        <T_Variable, T_Expression>   //
            &aggregation(void) noexcept {
        return m_aggregation;
    }

    /*************************************************************************/
    inline const AggregationMoveGenerator  //
        <T_Variable, T_Expression>         //
            &aggregation(void) const noexcept {
        return m_aggregation;
    }

    /*************************************************************************/
    inline PrecedenceMoveGenerator  //
        <T_Variable, T_Expression>  //
            &precedence(void) noexcept {
        return m_precedence;
    }

    /*************************************************************************/
    inline const PrecedenceMoveGenerator  //
        <T_Variable, T_Expression>        //
            &precedence(void) const noexcept {
        return m_precedence;
    }

    /*************************************************************************/
    inline VariableBoundMoveGenerator  //
        <T_Variable, T_Expression>     //
            &variable_bound(void) noexcept {
        return m_variable_bound;
    }

    /*************************************************************************/
    inline const VariableBoundMoveGenerator  //
        <T_Variable, T_Expression> &
        variable_bound(void) const noexcept {
        return m_variable_bound;
    }

    /*************************************************************************/
    inline SoftSelectionMoveGenerator  //
        <T_Variable, T_Expression>     //
            &soft_selection(void) noexcept {
        return m_soft_selection;
    }

    /*************************************************************************/
    inline const SoftSelectionMoveGenerator  //
        <T_Variable, T_Expression>           //
            &soft_selection(void) const noexcept {
        return m_soft_selection;
    }

    /*************************************************************************/
    inline TrinomialExclusiveNORMoveGenerator  //
        <T_Variable, T_Expression>             //
            &trinomial_exclusive_nor(void) noexcept {
        return m_trinomial_exclusive_nor;
    }

    /*************************************************************************/
    inline const TrinomialExclusiveNORMoveGenerator  //
        <T_Variable, T_Expression>                   //
            &trinomial_exclusive_nor(void) const noexcept {
        return m_trinomial_exclusive_nor;
    }

    /*************************************************************************/
    inline ChainMoveGenerator       //
        <T_Variable, T_Expression>  //
            &chain(void) noexcept {
        return m_chain;
    }

    /*************************************************************************/
    inline const ChainMoveGenerator  //
        <T_Variable, T_Expression>   //
            &chain(void) const noexcept {
        return m_chain;
    }

    /*************************************************************************/
    inline TwoFlipMoveGenerator     //
        <T_Variable, T_Expression>  //
            &two_flip(void) noexcept {
        return m_two_flip;
    }

    /*************************************************************************/
    inline const TwoFlipMoveGenerator  //
        <T_Variable, T_Expression>     //
            &two_flip(void) const noexcept {
        return m_two_flip;
    }

    /*************************************************************************/
    inline PartialFeasibleEnumerationMoveGenerator  //
        <T_Variable, T_Expression>                  //
            &partial_feasible_enumeration(void) noexcept {
        return m_partial_feasible_enumeration;
    }

    /*************************************************************************/
    inline const PartialFeasibleEnumerationMoveGenerator  //
        <T_Variable, T_Expression>                        //
            &partial_feasible_enumeration(void) const noexcept {
        return m_partial_feasible_enumeration;
    }

    /*************************************************************************/
    inline int number_of_updated_moves(void) const noexcept {
        return m_number_of_updated_moves;
    }
};
}  // namespace printemps::neighborhood
#endif
/*****************************************************************************/
// END
/*****************************************************************************/