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
#include "../evaluation_cache/evaluation_cache.h"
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
    evaluation_cache::EvaluationCache<T_Variable, T_Expression>
        m_evaluation_cache;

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

    std::vector<AbstractMoveGenerator<T_Variable, T_Expression>*>
        m_move_generator_ptrs;
    std::vector<AbstractMoveGenerator<T_Variable, T_Expression>*>
        m_special_move_generator_ptrs;

    std::vector<Move<T_Variable, T_Expression>*> m_move_ptrs;

    const model::Model<T_Variable, T_Expression>* m_model_ptr;

    int m_number_of_updated_moves;

   public:
    /*************************************************************************/
    Neighborhood(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
        m_binary.initialize();
        m_integer.initialize();
        m_selection.initialize();
        m_evaluation_cache.initialize();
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
    inline void setup(model::Model<T_Variable, T_Expression>* a_model_ptr,
                      const option::Option&                   a_OPTION) {
        m_model_ptr           = a_model_ptr;
        auto& variable_type   = a_model_ptr->reference().variable_type;
        auto& constraint_type = a_model_ptr->reference().constraint_type;

        m_binary.setup(variable_type.binary_variable_ptrs, a_model_ptr);
        m_integer.setup(variable_type.integer_variable_ptrs, a_model_ptr,
                        static_cast<int>(m_binary.moves().size()));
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
                    .neighborhood_constraint_groups());
        }

        int total_max_moves = 0;
        for (const auto& move_generator_ptr : m_move_generator_ptrs) {
            if (move_generator_ptr->is_enabled()) {
                total_max_moves += move_generator_ptr->moves().size();
            }
        }
        m_move_ptrs.reserve(total_max_moves);

        m_evaluation_cache.setup(
            m_binary.mutable_variable_ptrs(), m_integer.mutable_variable_ptrs(),
            m_selection.mutable_variable_ptrs(), a_model_ptr, a_OPTION);

        std::vector<Move<T_Variable, T_Expression>*> bivariable_move_ptrs;
        for (auto&& move : m_selection.moves()) {
            bivariable_move_ptrs.push_back(&move);
        }

        for (auto* move_generator_ptr : m_special_move_generator_ptrs) {
            if (move_generator_ptr == &m_chain) {
                continue;
            }
            if (move_generator_ptr->is_enabled()) {
                for (auto&& move : move_generator_ptr->moves()) {
                    if (move.is_bivariable_move) {
                        bivariable_move_ptrs.push_back(&move);
                    }
                }
            }
        }
        const int CHAIN_MOVE_CAPACITY =
            a_OPTION.neighborhood.is_enabled_chain_move
                ? std::min(a_OPTION.neighborhood.chain_move_capacity.value(),
                           50000)
                : 0;
        m_evaluation_cache.setup_bivariable_moves(bivariable_move_ptrs,
                                                  CHAIN_MOVE_CAPACITY);
        m_chain.set_cache_ptr(&m_evaluation_cache);
    }

    /*************************************************************************/
    inline void refresh_all_moves(void) noexcept {
        m_integer.refresh_all_moves();
        m_selection.refresh_all_moves();
    }

    /*************************************************************************/
    inline void notify_move_applied(
        const Move<T_Variable, T_Expression>& a_MOVE) noexcept {
        if (a_MOVE.is_univariable_move) {
            auto* variable_ptr = a_MOVE.univariable.variable_ptr;
            if (variable_ptr != nullptr) {
                m_integer.refresh_moves(variable_ptr);
                m_selection.refresh_moves(variable_ptr);
            }
        } else if (a_MOVE.is_bivariable_move) {
            for (int i = 0; i < 2; i++) {
                auto* variable_ptr = a_MOVE.bivariable.alterations[i].first;
                if (variable_ptr != nullptr) {
                    m_integer.refresh_moves(variable_ptr);
                    m_selection.refresh_moves(variable_ptr);
                }
            }
        } else {
            for (const auto& ALTERATION : a_MOVE.general.alterations) {
                auto* variable_ptr = ALTERATION.first;
                if (variable_ptr != nullptr) {
                    m_integer.refresh_moves(variable_ptr);
                    m_selection.refresh_moves(variable_ptr);
                }
            }
        }
    }

    /*************************************************************************/
    inline void setup_cache_parameters(
        const bool a_IS_ENABLED, const int64_t a_MAXIMUM_EDGE_COUNT,
        const double a_SURVIVAL_RATE_THRESHOLD,
        const double a_SCREENING_RATE_THRESHOLD,
        const double a_DENSE_VARIABLE_RATE_THRESHOLD,
        const bool   a_IS_ENABLED_PARALLEL = false,
        const int    a_NUMBER_OF_THREADS   = 1) noexcept {
        m_evaluation_cache.setup_cache_parameters(
            a_IS_ENABLED, a_MAXIMUM_EDGE_COUNT, a_SURVIVAL_RATE_THRESHOLD,
            a_SCREENING_RATE_THRESHOLD, a_DENSE_VARIABLE_RATE_THRESHOLD,
            a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
    }

    /*************************************************************************/
    inline void reset_cache(void) noexcept {
        m_evaluation_cache.reset_cache();
    }

    /*************************************************************************/
    inline bool is_cache_enabled(void) const noexcept {
        return m_evaluation_cache.is_enabled();
    }

    /*************************************************************************/
    inline evaluation_cache::EvaluationCacheDisabledReason
    cache_disabled_reason(void) const noexcept {
        return m_evaluation_cache.disabled_reason();
    }

    /*************************************************************************/
    inline std::string cache_disabled_reason_detail(void) const noexcept {
        return m_evaluation_cache.disabled_reason_detail();
    }

    /*************************************************************************/
    inline std::string cache_disabled_reason_message(void) const {
        return m_evaluation_cache.disabled_reason_message();
    }

    /*************************************************************************/
    inline void invalidate_cache(const Move<T_Variable, T_Expression>& a_MOVE,
                                 const uint16_t a_NEXT_ITERATION) noexcept {
        m_evaluation_cache.invalidate_cache(a_MOVE, a_NEXT_ITERATION);
    }

    /*************************************************************************/
    inline void update_moves(const bool a_ACCEPT_ALL,                     //
                             const bool a_ACCEPT_OBJECTIVE_IMPROVABLE,    //
                             const bool a_ACCEPT_FEASIBILITY_IMPROVABLE,  //
                             const bool a_IS_GLOBAL_SEARCH = false) {
        m_move_ptrs.clear();
        int number_of_updated_moves = 0;

        if (a_ACCEPT_ALL) {
            for (auto* move_generator_ptr : m_move_generator_ptrs) {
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
            const auto* OBJECTIVE_IMPROVABLE_VARIABLES_PTR =
                a_ACCEPT_OBJECTIVE_IMPROVABLE
                    ? &m_model_ptr->objective_improvable_variable_ptrs()
                    : nullptr;
            const auto* FEASIBILITY_IMPROVABLE_VARIABLES_PTR =
                a_ACCEPT_FEASIBILITY_IMPROVABLE
                    ? &m_model_ptr->feasibility_improvable_variable_ptrs()
                    : nullptr;

            for (auto* move_generator_ptr : m_move_generator_ptrs) {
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
        for (auto&& move_generator_ptr : m_special_move_generator_ptrs) {
            move_generator_ptr->remove_moves_on_fixed_variables();
        }
        std::vector<Move<T_Variable, T_Expression>*> bivariable_move_ptrs;
        for (auto&& move : m_selection.moves()) {
            bivariable_move_ptrs.push_back(&move);
        }
        for (auto* move_generator_ptr : m_special_move_generator_ptrs) {
            if (move_generator_ptr == &m_chain) {
                continue;
            }
            if (move_generator_ptr->is_enabled()) {
                for (auto&& move : move_generator_ptr->moves()) {
                    if (move.is_bivariable_move) {
                        bivariable_move_ptrs.push_back(&move);
                    }
                }
            }
        }
        m_evaluation_cache.setup_bivariable_moves(
            bivariable_move_ptrs, m_evaluation_cache.dynamic_move_capacity());
    }

    /*************************************************************************/
    inline std::vector<Move<T_Variable, T_Expression>*>& move_ptrs(
        void) noexcept {
        return m_move_ptrs;
    }

    /*************************************************************************/
    inline const std::vector<Move<T_Variable, T_Expression>*>& move_ptrs(
        void) const noexcept {
        return m_move_ptrs;
    }

    /*************************************************************************/
    inline void shuffle_moves(std::mt19937* a_mt19937_ptr) noexcept {
        std::shuffle(m_move_ptrs.begin(), m_move_ptrs.end(), *a_mt19937_ptr);
    }

    /*************************************************************************/
    inline void reset_special_neighborhood_moves_availability(void) noexcept {
        for (auto&& move_generator_ptr : m_special_move_generator_ptrs) {
            move_generator_ptr->reset_availability();
        }
    }

    /*************************************************************************/
    inline bool is_enabled_special_neighborhood_move(void) const {
        for (auto&& move_generator_ptr : m_special_move_generator_ptrs) {
            if (move_generator_ptr->is_enabled()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline void disable_special_neighborhood_moves(void) {
        for (auto&& move_generator_ptr : m_special_move_generator_ptrs) {
            move_generator_ptr->disable();
        }
    }

    /*************************************************************************/
    inline void enable_special_neighborhood_moves(void) {
        for (auto&& move_generator_ptr : m_special_move_generator_ptrs) {
            if (move_generator_ptr->moves().size() > 0) {
                move_generator_ptr->enable();
                move_generator_ptr->reset_availability();
            }
        }
    }

    /*************************************************************************/
    inline void enable_default_moves(
        const option::NeighborhoodOption& a_OPTION) {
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
            & binary(void) noexcept {
        return m_binary;
    }

    /*************************************************************************/
    inline const BinaryMoveGenerator  //
        <T_Variable, T_Expression>    //
            & binary(void) const noexcept {
        return m_binary;
    }

    /*************************************************************************/
    inline IntegerMoveGenerator     //
        <T_Variable, T_Expression>  //
            & integer(void) noexcept {
        return m_integer;
    }

    /*************************************************************************/
    inline const IntegerMoveGenerator  //
        <T_Variable, T_Expression>     //
            & integer(void) const noexcept {
        return m_integer;
    }

    /*************************************************************************/
    inline SelectionMoveGenerator   //
        <T_Variable, T_Expression>  //
            & selection(void) noexcept {
        return m_selection;
    }

    /*************************************************************************/
    inline const SelectionMoveGenerator  //
        <T_Variable, T_Expression>       //
            & selection(void) const noexcept {
        return m_selection;
    }

    /*************************************************************************/
    inline ExclusiveORMoveGenerator  //
        <T_Variable, T_Expression>   //
            & exclusive_or(void) noexcept {
        return m_exclusive_or;
    }

    /*************************************************************************/
    inline const ExclusiveORMoveGenerator  //
        <T_Variable, T_Expression>         //
            & exclusive_or(void) const noexcept {
        return m_exclusive_or;
    }

    /*************************************************************************/
    inline ExclusiveNORMoveGenerator  //
        <T_Variable, T_Expression>    //
            & exclusive_nor(void) noexcept {
        return m_exclusive_nor;
    }

    /*************************************************************************/
    inline const ExclusiveNORMoveGenerator  //
        <T_Variable, T_Expression>          //
            & exclusive_nor(void) const noexcept {
        return m_exclusive_nor;
    }

    /*************************************************************************/
    inline InvertedIntegersMoveGenerator  //
        <T_Variable, T_Expression>        //
            & inverted_integers(void) noexcept {
        return m_inverted_integers;
    }

    /*************************************************************************/
    inline const InvertedIntegersMoveGenerator  //
        <T_Variable, T_Expression>              //
            & inverted_integers(void) const noexcept {
        return m_inverted_integers;
    }

    /*************************************************************************/
    inline BalancedIntegersMoveGenerator  //
        <T_Variable, T_Expression>        //
            & balanced_integers(void) noexcept {
        return m_balanced_integers;
    }

    /*************************************************************************/
    inline const BalancedIntegersMoveGenerator  //
        <T_Variable, T_Expression>              //
            & balanced_integers(void) const noexcept {
        return m_balanced_integers;
    }

    /*************************************************************************/
    inline ConstantSumIntegersMoveGenerator  //
        <T_Variable, T_Expression>           //
            & constant_sum_integers(void) noexcept {
        return m_constant_sum_integers;
    }

    /*************************************************************************/
    inline const ConstantSumIntegersMoveGenerator  //
        <T_Variable, T_Expression>                 //
            & constant_sum_integers(void) const noexcept {
        return m_constant_sum_integers;
    }

    /*************************************************************************/
    inline ConstantDifferenceIntegersMoveGenerator  //
        <T_Variable, T_Expression>                  //
            & constant_difference_integers(void) noexcept {
        return m_constant_difference_integers;
    }

    /*************************************************************************/
    inline const ConstantDifferenceIntegersMoveGenerator  //
        <T_Variable, T_Expression>                        //
            & constant_difference_integers(void) const noexcept {
        return m_constant_difference_integers;
    }

    /*************************************************************************/
    inline ConstantRatioIntegersMoveGenerator  //
        <T_Variable, T_Expression>             //
            & constant_ratio_integers(void) noexcept {
        return m_constant_ratio_integers;
    }

    /*************************************************************************/
    inline const ConstantRatioIntegersMoveGenerator  //
        <T_Variable, T_Expression>                   //
            & constant_ratio_integers(void) const noexcept {
        return m_constant_ratio_integers;
    }

    /*************************************************************************/
    inline AggregationMoveGenerator  //
        <T_Variable, T_Expression>   //
            & aggregation(void) noexcept {
        return m_aggregation;
    }

    /*************************************************************************/
    inline const AggregationMoveGenerator  //
        <T_Variable, T_Expression>         //
            & aggregation(void) const noexcept {
        return m_aggregation;
    }

    /*************************************************************************/
    inline PrecedenceMoveGenerator  //
        <T_Variable, T_Expression>  //
            & precedence(void) noexcept {
        return m_precedence;
    }

    /*************************************************************************/
    inline const PrecedenceMoveGenerator  //
        <T_Variable, T_Expression>        //
            & precedence(void) const noexcept {
        return m_precedence;
    }

    /*************************************************************************/
    inline VariableBoundMoveGenerator  //
        <T_Variable, T_Expression>     //
            & variable_bound(void) noexcept {
        return m_variable_bound;
    }

    /*************************************************************************/
    inline const VariableBoundMoveGenerator  //
        <T_Variable, T_Expression>&
        variable_bound(void) const noexcept {
        return m_variable_bound;
    }

    /*************************************************************************/
    inline SoftSelectionMoveGenerator  //
        <T_Variable, T_Expression>     //
            & soft_selection(void) noexcept {
        return m_soft_selection;
    }

    /*************************************************************************/
    inline const SoftSelectionMoveGenerator  //
        <T_Variable, T_Expression>           //
            & soft_selection(void) const noexcept {
        return m_soft_selection;
    }

    /*************************************************************************/
    inline TrinomialExclusiveNORMoveGenerator  //
        <T_Variable, T_Expression>             //
            & trinomial_exclusive_nor(void) noexcept {
        return m_trinomial_exclusive_nor;
    }

    /*************************************************************************/
    inline const TrinomialExclusiveNORMoveGenerator  //
        <T_Variable, T_Expression>                   //
            & trinomial_exclusive_nor(void) const noexcept {
        return m_trinomial_exclusive_nor;
    }

    /*************************************************************************/
    inline ChainMoveGenerator       //
        <T_Variable, T_Expression>  //
            & chain(void) noexcept {
        return m_chain;
    }

    /*************************************************************************/
    inline const ChainMoveGenerator  //
        <T_Variable, T_Expression>   //
            & chain(void) const noexcept {
        return m_chain;
    }

    /*************************************************************************/
    inline TwoFlipMoveGenerator     //
        <T_Variable, T_Expression>  //
            & two_flip(void) noexcept {
        return m_two_flip;
    }

    /*************************************************************************/
    inline const TwoFlipMoveGenerator  //
        <T_Variable, T_Expression>     //
            & two_flip(void) const noexcept {
        return m_two_flip;
    }

    /*************************************************************************/
    inline PartialFeasibleEnumerationMoveGenerator  //
        <T_Variable, T_Expression>                  //
            & partial_feasible_enumeration(void) noexcept {
        return m_partial_feasible_enumeration;
    }

    /*************************************************************************/
    inline const PartialFeasibleEnumerationMoveGenerator  //
        <T_Variable, T_Expression>                        //
            & partial_feasible_enumeration(void) const noexcept {
        return m_partial_feasible_enumeration;
    }

    /*************************************************************************/
    inline int number_of_updated_moves(void) const noexcept {
        return m_number_of_updated_moves;
    }

    /*************************************************************************/
    inline evaluation_cache::EvaluationCache<T_Variable, T_Expression>&
    evaluation_cache(void) noexcept {
        return m_evaluation_cache;
    }

    /*************************************************************************/
    inline const evaluation_cache::EvaluationCache<T_Variable, T_Expression>&
    evaluation_cache(void) const noexcept {
        return m_evaluation_cache;
    }
};
}  // namespace printemps::neighborhood
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
