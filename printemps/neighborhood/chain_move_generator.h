/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_CHAIN_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_CHAIN_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"
#include "../evaluation_cache/evaluation_cache.h"

namespace printemps::model {
template <class T_Variable, class T_Expression>
class Model;
}  // namespace printemps::model

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class ChainMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    struct BinaryChainMoveEntry {
        const model_component::Variable<T_Variable, T_Expression>
            *other_variable_ptr;
        int  move_index;
    };

    struct MultiChainMoveEntry {
        const model_component::Variable<T_Variable, T_Expression>
                  *other_variable_ptr;
        int        move_index;
        T_Variable other_target_value;
    };

    model::Model<T_Variable, T_Expression> *m_model_ptr;
    std::vector<const model_component::Variable<T_Variable, T_Expression> *>
                                      m_pivot_variable_ptrs;
    std::vector<int>                  m_variable_bucket_ids;
    std::vector<int>                  m_bucket_offsets;
    std::vector<int>                  m_work_offsets;
    std::vector<BinaryChainMoveEntry> m_bucket_entries;
    std::vector<int>                  m_multi_bucket_offsets;
    std::vector<int>                  m_work_multi_offsets;
    std::vector<MultiChainMoveEntry>  m_multi_bucket_entries;
    std::vector<int>                  m_fallback_move_indices;
    int                               m_indexed_moves_size;
    bool                              m_is_index_dirty;
    bool                              m_is_modified;
    evaluation_cache::EvaluationCache<T_Variable, T_Expression> *m_cache_ptr;

    /*************************************************************************/
    inline static bool is_indexed_binary_variable(
        const model_component::Variable<T_Variable, T_Expression>
            *a_VARIABLE_PTR) noexcept {
        return a_VARIABLE_PTR->has_global_index() &&
               a_VARIABLE_PTR->lower_bound() >= 0 &&
               a_VARIABLE_PTR->upper_bound() <= 1;
    }

    /*************************************************************************/
    inline static bool is_canonical_two_variable_chain_move(
        const Move<T_Variable, T_Expression> &a_MOVE) noexcept {
        if (a_MOVE.is_bivariable_move) {
            return ((a_MOVE.bivariable.alterations[0].second == 1 &&
                     a_MOVE.bivariable.alterations[1].second == 0) ||
                    (a_MOVE.bivariable.alterations[0].second == 0 &&
                     a_MOVE.bivariable.alterations[1].second == 1)) &&
                   is_indexed_binary_variable(
                       a_MOVE.bivariable.alterations[0].first) &&
                   is_indexed_binary_variable(
                       a_MOVE.bivariable.alterations[1].first);
        }
        return a_MOVE.general.alterations.size() == 2 &&
               ((a_MOVE.general.alterations[0].second == 1 &&
                 a_MOVE.general.alterations[1].second == 0) ||
                (a_MOVE.general.alterations[0].second == 0 &&
                 a_MOVE.general.alterations[1].second == 1)) &&
               is_indexed_binary_variable(
                   a_MOVE.general.alterations[0].first) &&
               is_indexed_binary_variable(a_MOVE.general.alterations[1].first);
    }

    /*************************************************************************/
    inline static int find_zero_target_alteration_index(
        const Move<T_Variable, T_Expression> &a_MOVE) noexcept {
        if (a_MOVE.is_bivariable_move) {
            for (int i = 0; i < 2; i++) {
                const auto &ALTERATION = a_MOVE.bivariable.alterations[i];
                if (ALTERATION.second == 0 &&
                    is_indexed_binary_variable(ALTERATION.first)) {
                    return i;
                }
            }
            return -1;
        }
        const int ALTERATIONS_SIZE =
            static_cast<int>(a_MOVE.general.alterations.size());
        if (ALTERATIONS_SIZE < 2) {
            return -1;
        }
        for (int i = 0; i < ALTERATIONS_SIZE; i++) {
            const auto &ALTERATION = a_MOVE.general.alterations[i];
            if (ALTERATION.second == 0 &&
                is_indexed_binary_variable(ALTERATION.first)) {
                return i;
            }
        }
        return -1;
    }

    /*************************************************************************/
    inline void rebuild_index(void) {
        m_pivot_variable_ptrs.clear();
        m_bucket_offsets.clear();
        m_bucket_entries.clear();
        m_multi_bucket_offsets.clear();
        m_multi_bucket_entries.clear();
        m_fallback_move_indices.clear();

        const int MOVES_SIZE = static_cast<int>(this->m_moves.size());
        m_indexed_moves_size = MOVES_SIZE;
        m_is_index_dirty     = false;

        if (m_model_ptr == nullptr || MOVES_SIZE == 0) {
            return;
        }

        int number_of_entries       = 0;
        int number_of_multi_entries = 0;

        auto register_pivot_variable =
            [this](const model_component::Variable<T_Variable, T_Expression>
                       *a_PIVOT_VARIABLE_PTR) {
                const int GLOBAL_INDEX = a_PIVOT_VARIABLE_PTR->global_index();
                if (GLOBAL_INDEX >=
                    static_cast<int>(m_variable_bucket_ids.size())) {
                    m_variable_bucket_ids.resize(GLOBAL_INDEX + 1, -1);
                }

                int bucket_id = m_variable_bucket_ids[GLOBAL_INDEX];
                if (bucket_id < 0) {
                    bucket_id = static_cast<int>(m_pivot_variable_ptrs.size());
                    m_variable_bucket_ids[GLOBAL_INDEX] = bucket_id;
                    m_pivot_variable_ptrs.push_back(a_PIVOT_VARIABLE_PTR);
                    m_bucket_offsets.push_back(0);
                    m_multi_bucket_offsets.push_back(0);
                }
                return bucket_id;
            };

        auto get_alteration =
            [](const auto &a_MOVE,
               int a_INDEX) -> const Alteration<T_Variable, T_Expression> & {
            return a_MOVE.is_bivariable_move
                       ? a_MOVE.bivariable.alterations[a_INDEX]
                       : a_MOVE.general.alterations[a_INDEX];
        };

        for (int i = 0; i < MOVES_SIZE; i++) {
            const auto &MOVE = this->m_moves[i];
            if (is_canonical_two_variable_chain_move(MOVE)) {
                const int PIVOT_INDEX =
                    (get_alteration(MOVE, 0).second == 0) ? 0 : 1;
                const int BUCKET_ID = register_pivot_variable(
                    get_alteration(MOVE, PIVOT_INDEX).first);
                m_bucket_offsets[BUCKET_ID]++;
                number_of_entries++;
                continue;
            }

            const int PIVOT_INDEX = find_zero_target_alteration_index(MOVE);
            if (PIVOT_INDEX < 0) {
                m_fallback_move_indices.push_back(i);
                continue;
            }

            const int BUCKET_ID = register_pivot_variable(
                get_alteration(MOVE, PIVOT_INDEX).first);
            m_multi_bucket_offsets[BUCKET_ID]++;
            number_of_multi_entries++;
        }

        const int NUMBER_OF_BUCKETS =
            static_cast<int>(m_pivot_variable_ptrs.size());
        m_bucket_offsets.push_back(0);
        m_multi_bucket_offsets.push_back(0);

        int running_offset       = 0;
        int running_multi_offset = 0;
        for (int b = 0; b <= NUMBER_OF_BUCKETS; b++) {
            const int COUNT     = m_bucket_offsets[b];
            m_bucket_offsets[b] = running_offset;
            running_offset += COUNT;

            const int MULTI_COUNT     = m_multi_bucket_offsets[b];
            m_multi_bucket_offsets[b] = running_multi_offset;
            running_multi_offset += MULTI_COUNT;
        }

        m_bucket_entries.resize(number_of_entries);
        m_multi_bucket_entries.resize(number_of_multi_entries);
        m_work_offsets       = m_bucket_offsets;
        m_work_multi_offsets = m_multi_bucket_offsets;

        for (int i = 0; i < MOVES_SIZE; i++) {
            const auto &MOVE = this->m_moves[i];
            if (is_canonical_two_variable_chain_move(MOVE)) {
                const int PIVOT_INDEX =
                    (get_alteration(MOVE, 0).second == 0) ? 0 : 1;
                const int BUCKET_ID =
                    m_variable_bucket_ids[get_alteration(MOVE, PIVOT_INDEX)
                                              .first->global_index()];
                m_bucket_entries[m_work_offsets[BUCKET_ID]++] = {
                    get_alteration(MOVE, 1 - PIVOT_INDEX).first, i};
                continue;
            }

            const int PIVOT_INDEX = find_zero_target_alteration_index(MOVE);
            if (PIVOT_INDEX < 0) {
                continue;
            }
            const auto *PIVOT_VARIABLE_PTR =
                get_alteration(MOVE, PIVOT_INDEX).first;
            const int BUCKET_ID =
                m_variable_bucket_ids[PIVOT_VARIABLE_PTR->global_index()];

            int       other_index = (PIVOT_INDEX == 0) ? 1 : 0;
            const int ALTERATIONS_SIZE =
                MOVE.is_bivariable_move
                    ? 2
                    : static_cast<int>(MOVE.general.alterations.size());
            for (int j = 0; j < ALTERATIONS_SIZE; j++) {
                if (j != PIVOT_INDEX && get_alteration(MOVE, j).second == 0) {
                    other_index = j;
                    break;
                }
            }
            const auto &OTHER_ALTERATION = get_alteration(MOVE, other_index);
            m_multi_bucket_entries[m_work_multi_offsets[BUCKET_ID]++] = {
                OTHER_ALTERATION.first, i, OTHER_ALTERATION.second};
        }

        for (const auto *PIVOT_VARIABLE_PTR : m_pivot_variable_ptrs) {
            m_variable_bucket_ids[PIVOT_VARIABLE_PTR->global_index()] = -1;
        }
    }

   public:
    /*************************************************************************/
    ChainMoveGenerator(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) override {
        AbstractMoveGenerator<T_Variable, T_Expression>::initialize();
        m_model_ptr = nullptr;
        m_pivot_variable_ptrs.clear();
        m_variable_bucket_ids.clear();
        m_bucket_offsets.clear();
        m_work_offsets.clear();
        m_bucket_entries.clear();
        m_multi_bucket_offsets.clear();
        m_work_multi_offsets.clear();
        m_multi_bucket_entries.clear();
        m_fallback_move_indices.clear();
        this->setup_epochs();
        m_indexed_moves_size = 0;
        m_is_index_dirty     = false;
        m_is_modified        = false;
        m_cache_ptr          = nullptr;
    }

    /*************************************************************************/
    inline void set_cache_ptr(
        evaluation_cache::EvaluationCache<T_Variable, T_Expression>
            *a_cache_ptr) noexcept {
        m_cache_ptr = a_cache_ptr;
    }

    /*************************************************************************/
    inline void setup_moves(void) {
        /// nothing to do
    }

    /*************************************************************************/
    inline void collect_all_moves(
        std::vector<Move<T_Variable, T_Expression> *> *a_move_ptrs) override {
        const int MOVES_SIZE = static_cast<int>(this->m_moves.size());
        for (int i = 0; i < MOVES_SIZE; i++) {
            auto &move = this->m_moves[i];
            if (!move.is_available) {
                continue;
            }
            bool is_acceptable = true;
            if (move.is_bivariable_move) {
                if (move.bivariable.alterations[0].first->value() ==
                        move.bivariable.alterations[0].second ||
                    move.bivariable.alterations[1].first->value() ==
                        move.bivariable.alterations[1].second) {
                    is_acceptable = false;
                }
            } else {
                for (const auto &alteration : move.general.alterations) {
                    if (alteration.first->value() == alteration.second) {
                        is_acceptable = false;
                        break;
                    }
                }
            }
            if (is_acceptable) {
                a_move_ptrs->push_back(&move);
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
        [[maybe_unused]] const bool a_IS_GLOBAL_SEARCH = false) override {
        const bool ACCEPT_OBJECTIVE =
            a_OBJECTIVE_IMPROVABLE_VARIABLE_PTRS != nullptr;
        const bool ACCEPT_FEASIBILITY =
            a_FEASIBILITY_IMPROVABLE_VARIABLE_PTRS != nullptr;
        if (!ACCEPT_OBJECTIVE && !ACCEPT_FEASIBILITY) {
            return;
        }

        const int MOVES_SIZE = static_cast<int>(this->m_moves.size());
        if (m_model_ptr != nullptr) {
            for (int i = m_indexed_moves_size; i < MOVES_SIZE; i++) {
                if (this->m_moves[i].is_available) {
                    m_is_index_dirty = true;
                    break;
                }
            }
            if (m_is_index_dirty) {
                this->rebuild_index();
            }

            auto is_acceptable = [&](const auto &a_MOVE) {
                if (!a_MOVE.is_available) {
                    return false;
                }
                if (a_MOVE.is_bivariable_move) {
                    if (a_MOVE.bivariable.alterations[0].first->value() ==
                            a_MOVE.bivariable.alterations[0].second ||
                        a_MOVE.bivariable.alterations[1].first->value() ==
                            a_MOVE.bivariable.alterations[1].second) {
                        return false;
                    }
                } else {
                    for (const auto &alteration : a_MOVE.general.alterations) {
                        if (alteration.first->value() == alteration.second) {
                            return false;
                        }
                    }
                }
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

            auto is_variable_improvable = [&](const auto *a_VARIABLE_PTR) {
                if (ACCEPT_OBJECTIVE &&
                    a_VARIABLE_PTR->is_objective_improvable()) {
                    return true;
                }
                if (ACCEPT_FEASIBILITY &&
                    a_VARIABLE_PTR->is_feasibility_improvable()) {
                    return true;
                }
                return false;
            };

            this->advance_epoch();
            auto add_move_if_acceptable = [&](const int a_MOVE_INDEX) {
                if (this->m_collected_epochs[a_MOVE_INDEX] !=
                    this->m_current_epoch) {
                    this->m_collected_epochs[a_MOVE_INDEX] =
                        this->m_current_epoch;
                    a_move_ptrs->push_back(&this->m_moves[a_MOVE_INDEX]);
                }
            };

            const int NUMBER_OF_PIVOT_BUCKETS =
                static_cast<int>(m_pivot_variable_ptrs.size());
            for (int j = 0; j < NUMBER_OF_PIVOT_BUCKETS; ++j) {
                const auto *PIVOT_VARIABLE_PTR = m_pivot_variable_ptrs[j];
                if (PIVOT_VARIABLE_PTR->value() != 1) {
                    continue;
                }
                const bool IS_PIVOT_IMPROVABLE =
                    is_variable_improvable(PIVOT_VARIABLE_PTR);

                const int START = m_bucket_offsets[j];
                const int END   = m_bucket_offsets[j + 1];
                if (IS_PIVOT_IMPROVABLE) {
                    for (int k = START; k < END; k++) {
                        const auto &ENTRY = m_bucket_entries[k];
                        if (ENTRY.other_variable_ptr->value() == 0 &&
                            this->m_moves[ENTRY.move_index].is_available) {
                            add_move_if_acceptable(ENTRY.move_index);
                        }
                    }
                } else {
                    for (int k = START; k < END; k++) {
                        const auto &ENTRY = m_bucket_entries[k];
                        if (ENTRY.other_variable_ptr->value() == 0 &&
                            is_variable_improvable(ENTRY.other_variable_ptr) &&
                            this->m_moves[ENTRY.move_index].is_available) {
                            add_move_if_acceptable(ENTRY.move_index);
                        }
                    }
                }

                const int MULTI_START = m_multi_bucket_offsets[j];
                const int MULTI_END   = m_multi_bucket_offsets[j + 1];
                for (int k = MULTI_START; k < MULTI_END; k++) {
                    const auto &ENTRY = m_multi_bucket_entries[k];
                    if (ENTRY.other_variable_ptr->value() ==
                        ENTRY.other_target_value) {
                        continue;
                    }
                    const auto &MOVE = this->m_moves[ENTRY.move_index];
                    if (is_acceptable(MOVE)) {
                        add_move_if_acceptable(ENTRY.move_index);
                    }
                }
            }

            for (const int MOVE_INDEX : m_fallback_move_indices) {
                if (is_acceptable(this->m_moves[MOVE_INDEX])) {
                    add_move_if_acceptable(MOVE_INDEX);
                }
            }
            return;
        }

        for (int i = 0; i < MOVES_SIZE; i++) {
            auto &move = this->m_moves[i];
            if (!move.is_available) {
                continue;
            }
            bool is_acceptable = true;
            if (move.is_bivariable_move) {
                if (move.bivariable.alterations[0].first->value() ==
                        move.bivariable.alterations[0].second ||
                    move.bivariable.alterations[1].first->value() ==
                        move.bivariable.alterations[1].second) {
                    is_acceptable = false;
                }
            } else {
                for (const auto &alteration : move.general.alterations) {
                    if (alteration.first->value() == alteration.second) {
                        is_acceptable = false;
                        break;
                    }
                }
            }
            if (!is_acceptable) {
                continue;
            }
            bool improvable = false;
            if (ACCEPT_OBJECTIVE && move.has_objective_improvable_variable()) {
                improvable = true;
            }
            if (ACCEPT_FEASIBILITY &&
                move.has_feasibility_improvable_variable()) {
                improvable = true;
            }
            if (improvable) {
                a_move_ptrs->push_back(&move);
            }
        }
    }
    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        m_model_ptr = a_model_ptr;
        this->setup_moves();
    }

    /*************************************************************************/
    inline void register_move(Move<T_Variable, T_Expression> &&a_move) {
        if (a_move.is_available) {
            m_is_index_dirty = true;
        }
        if (m_cache_ptr != nullptr && a_move.is_bivariable_move) {
            m_cache_ptr->register_dynamic_move(&a_move);
        }
        this->m_moves.push_back(std::move(a_move));
        this->m_flags.expand_to(this->m_moves.size());
        this->m_collected_epochs.push_back(0);
        m_is_modified = true;
    }

    /*************************************************************************/
    inline void register_move(const Move<T_Variable, T_Expression> &a_MOVE) {
        Move<T_Variable, T_Expression> move = a_MOVE;
        this->register_move(std::move(move));
    }

    /*************************************************************************/
    inline void clear_moves(void) {
        if (m_cache_ptr != nullptr) {
            m_cache_ptr->reset_dynamic_cache();
        }
        this->m_moves.clear();
        this->m_flags.clear();
        for (const auto *PIVOT_VARIABLE_PTR : m_pivot_variable_ptrs) {
            m_variable_bucket_ids[PIVOT_VARIABLE_PTR->global_index()] = -1;
        }
        m_pivot_variable_ptrs.clear();
        m_bucket_offsets.clear();
        m_work_offsets.clear();
        m_bucket_entries.clear();
        m_multi_bucket_offsets.clear();
        m_work_multi_offsets.clear();
        m_multi_bucket_entries.clear();
        m_fallback_move_indices.clear();
        this->setup_epochs();
        m_indexed_moves_size = 0;
        m_is_index_dirty     = false;
        m_is_modified        = false;
    }

    /*************************************************************************/
    inline void reindex_cached_moves(void) noexcept {
        if (m_cache_ptr != nullptr) {
            m_cache_ptr->reindex_dynamic_moves(&this->m_moves);
        }
    }

    /*************************************************************************/
    inline bool is_modified(void) const noexcept {
        return m_is_modified;
    }

    /*************************************************************************/
    inline void reset_is_modified(void) noexcept {
        m_is_modified = false;
    }

    /*************************************************************************/
    inline void deduplicate_moves(void) {
        this->m_moves.erase(std::unique(this->m_moves.begin(),  //
                                        this->m_moves.end()),
                            this->m_moves.end());
        this->m_flags.resize(this->m_moves.size());
        this->setup_epochs();
        m_is_index_dirty = true;
    }

    /*************************************************************************/
    inline void sort_moves(void) {
        auto get_alterations_size = [](const auto &m) -> int {
            return m.is_bivariable_move
                       ? 2
                       : static_cast<int>(m.general.alterations.size());
        };
        auto get_alteration =
            [](const auto &a_MOVE,
               int a_INDEX) -> const Alteration<T_Variable, T_Expression> & {
            return a_MOVE.is_bivariable_move
                       ? a_MOVE.bivariable.alterations[a_INDEX]
                       : a_MOVE.general.alterations[a_INDEX];
        };
        auto get_related_size = [](const auto &a_MOVE) -> int {
            if (a_MOVE.is_bivariable_move) {
                const int SIZE_0 =
                    a_MOVE.bivariable.alterations[0].first != nullptr
                        ? a_MOVE.bivariable.alterations[0]
                              .first->related_constraint_ptrs()
                              .size()
                        : 0;
                const int SIZE_1 =
                    a_MOVE.bivariable.alterations[1].first != nullptr
                        ? a_MOVE.bivariable.alterations[1]
                              .first->related_constraint_ptrs()
                              .size()
                        : 0;
                return SIZE_0 + SIZE_1;
            }
            return static_cast<int>(
                a_MOVE.general.related_constraint_ptrs.size());
        };

        std::stable_sort(
            this->m_moves.begin(), this->m_moves.end(),
            [&](const auto &a_LHS, const auto &a_RHS) {
                /**
                 * Firstly, compare the overlap rates.
                 */
                const auto OVERLAP_DIFFERENCE =
                    a_LHS.overlap_rate - a_RHS.overlap_rate;
                if (OVERLAP_DIFFERENCE > constant::EPSILON_10) {
                    return true;
                } else if (OVERLAP_DIFFERENCE < -constant::EPSILON_10) {
                    return false;
                }

                /**
                 * Secondly, compare the hashes
                 */
                if (a_LHS.hash > a_RHS.hash) {
                    return true;
                } else if (a_LHS.hash < a_RHS.hash) {
                    return false;
                }

                /**
                 * Thirdly, compare the number of alterations.
                 */
                const int LHS_ALTERATIONS_SIZE = get_alterations_size(a_LHS);
                const int RHS_ALTERATIONS_SIZE = get_alterations_size(a_RHS);
                const int ALTERATIONS_SIZE_DIFFERENCE =
                    LHS_ALTERATIONS_SIZE - RHS_ALTERATIONS_SIZE;
                if (ALTERATIONS_SIZE_DIFFERENCE > 0) {
                    return true;
                } else if (ALTERATIONS_SIZE_DIFFERENCE < 0) {
                    return false;
                }

                /**
                 * Fourthly, compare the number of related constraints.
                 */
                const int RELATED_CONSTRAINTS_SIZE_DIFFERENCE =
                    get_related_size(a_LHS) - get_related_size(a_RHS);

                if (RELATED_CONSTRAINTS_SIZE_DIFFERENCE > 0) {
                    return true;
                } else if (RELATED_CONSTRAINTS_SIZE_DIFFERENCE < 0) {
                    return false;
                }

                /**
                 * Fifthly, compare the global indices of variables.
                 */
                const int ALTERATIONS_SIZE = LHS_ALTERATIONS_SIZE;
                for (int i = 0; i < ALTERATIONS_SIZE; i++) {
                    const auto &LHS_ALTERATION = get_alteration(a_LHS, i);
                    const auto &RHS_ALTERATION = get_alteration(a_RHS, i);
                    const int   LHS_INDEX =
                        LHS_ALTERATION.first->has_global_index()
                              ? LHS_ALTERATION.first->global_index()
                              : 0;
                    const int RHS_INDEX =
                        RHS_ALTERATION.first->has_global_index()
                            ? RHS_ALTERATION.first->global_index()
                            : 0;
                    if (LHS_INDEX > RHS_INDEX) {
                        return true;
                    } else if (LHS_INDEX < RHS_INDEX) {
                        return false;
                    }
                }

                /**
                 * Finally, compare the values of variables.
                 */
                for (int i = 0; i < ALTERATIONS_SIZE; i++) {
                    const auto &LHS_ALTERATION = get_alteration(a_LHS, i);
                    const auto &RHS_ALTERATION = get_alteration(a_RHS, i);
                    const int   VALUE_DIFFERENCE =
                        LHS_ALTERATION.second - RHS_ALTERATION.second;

                    if (VALUE_DIFFERENCE > 0) {
                        return true;
                    } else if (VALUE_DIFFERENCE < 0) {
                        return false;
                    }
                }
                return false;
            });
        m_is_index_dirty = true;
    }

    /*************************************************************************/
    inline void shuffle_moves(std::mt19937 *a_mt19937_ptr) {
        std::shuffle(this->m_moves.begin(), this->m_moves.end(),
                     *a_mt19937_ptr);
        m_is_index_dirty = true;
    }

    /*************************************************************************/
    inline void reduce_moves(const int a_NUMBER_OF_MOVES) {
        if (static_cast<int>(this->m_moves.size()) <= a_NUMBER_OF_MOVES) {
            return;
        }

        this->m_moves.resize(a_NUMBER_OF_MOVES);
        this->m_flags.resize(a_NUMBER_OF_MOVES);
        this->setup_epochs();
        m_is_index_dirty = true;
    }

    /*************************************************************************/
    inline void remove_moves_on_fixed_variables(void) override {
        this->m_moves.erase(
            std::remove_if(
                this->m_moves.begin(), this->m_moves.end(),
                [](const auto &a_MOVE) { return a_MOVE.has_fixed_variable(); }),
            this->m_moves.end());
        this->m_flags.resize(this->m_moves.size());
        this->setup_epochs();
        m_is_index_dirty = true;
    }
};
}  // namespace printemps::neighborhood
#endif
/*****************************************************************************/
// END
/*****************************************************************************/