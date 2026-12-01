/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_SELECTION_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_SELECTION_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::model {
template <class T_Variable, class T_Expression>
class Model;
}

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class SelectionMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    std::vector<model_component::Variable<T_Variable, T_Expression> *>
        m_mutable_variable_ptrs;
    std::vector<model_component::Selection<T_Variable, T_Expression> *>
                                            m_selection_ptrs;
    model::Model<T_Variable, T_Expression> *m_model_ptr = nullptr;

   public:
    /*************************************************************************/
    SelectionMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    inline void initialize(void) override {
        AbstractMoveGenerator<T_Variable, T_Expression>::initialize();
        m_mutable_variable_ptrs.clear();
        m_selection_ptrs.clear();
        m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
                                               &a_RAW_VARIABLE_PTRS,
        model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        m_mutable_variable_ptrs =
            extract_mutable_variable_ptrs(a_RAW_VARIABLE_PTRS);
        m_model_ptr = a_model_ptr;
        this->setup_moves();
    }

    /*************************************************************************/
    inline void setup_moves(void) {
        /**
         *  "Swap" move for binary variables in selection
         * constraints: e.g.) selection constraint x + y + z = 1 (x,
         * y, z \in {0, 1}) move: {(x = 0, y = 1), (x = 0, z = 1)}
         * (if x = 1, y = 0, z = 0)
         */
        const int VARIABLES_SIZE = m_mutable_variable_ptrs.size();

        this->m_moves.clear();
        this->m_flags.clear();

        this->m_moves.resize(VARIABLES_SIZE);
        this->m_flags.resize(VARIABLES_SIZE);

        for (int i = 0; i < VARIABLES_SIZE; i++) {
            auto &move = this->m_moves[i];

            move.as_bivariable();
            move.type                             = MoveType::Selection;
            move.bivariable.alterations[0].first  = nullptr;
            move.bivariable.alterations[0].second = 0;
            move.bivariable.alterations[1].first  = m_mutable_variable_ptrs[i];
            move.bivariable.alterations[1].second = 1;
            move.bivariable.associated_constraint_ptr = nullptr;
            move.is_univariable_move                  = false;
            move.is_bivariable_move                   = true;
            move.is_selection_move                    = true;
            move.is_special_neighborhood_move         = false;
            move.is_available                         = true;
            move.overlap_rate                         = 0.0;
        }

        const int TOTAL_VARIABLES =
            (m_model_ptr != nullptr)
                ? m_model_ptr->reference().number_of_variables()
                : 0;
        this->setup_to_move_index(m_mutable_variable_ptrs, TOTAL_VARIABLES, 1);
        this->setup_epochs();

        m_selection_ptrs.clear();
        std::unordered_set<
            model_component::Selection<T_Variable, T_Expression> *>
            seen_selections;
        for (const auto *variable_ptr : m_mutable_variable_ptrs) {
            auto *selection_ptr = variable_ptr->selection_ptr();
            if (selection_ptr != nullptr &&
                seen_selections.insert(selection_ptr).second) {
                m_selection_ptrs.push_back(selection_ptr);
                this->refresh_moves(selection_ptr);
            }
        }
    }

    /*************************************************************************/
    inline void refresh_moves(
        model_component::Selection<T_Variable, T_Expression>
            *a_SELECTION_PTR) noexcept {
        if (a_SELECTION_PTR == nullptr) {
            return;
        }
        auto *selected_ptr = a_SELECTION_PTR->selected_variable_ptr;
        for (const auto *variable_ptr : a_SELECTION_PTR->variable_ptrs) {
            const int INDEX = this->move_index(variable_ptr);
            if (INDEX < 0) {
                continue;
            }
            auto &move                           = this->m_moves[INDEX];
            move.bivariable.alterations[0].first = selected_ptr;
            move.is_available =
                (selected_ptr != nullptr && selected_ptr != variable_ptr);
        }
    }

    /*************************************************************************/
    inline void refresh_moves(
        model_component::Variable<T_Variable, T_Expression>
            *a_VARIABLE_PTR) noexcept {
        if (a_VARIABLE_PTR != nullptr && this->has_move_index(a_VARIABLE_PTR)) {
            this->refresh_moves(a_VARIABLE_PTR->selection_ptr());
        }
    }

    /*************************************************************************/
    inline void refresh_all_moves(void) noexcept {
        for (auto *selection_ptr : m_selection_ptrs) {
            this->refresh_moves(selection_ptr);
        }
    }

    /*************************************************************************/
    inline void collect_all_moves(
        std::vector<Move<T_Variable, T_Expression> *> *a_move_ptrs) override {
        this->refresh_all_moves();
        const int MOVES_SIZE = static_cast<int>(this->m_moves.size());
        for (int i = 0; i < MOVES_SIZE; i++) {
            if (this->m_moves[i].is_available) {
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
        const bool HAS_OBJECTIVE =
            (a_objective_improvable_variable_ptrs != nullptr) &&
            (!a_objective_improvable_variable_ptrs->empty());
        const bool HAS_FEASIBILITY =
            (a_feasibility_improvable_variable_ptrs != nullptr) &&
            (!a_feasibility_improvable_variable_ptrs->empty());

        if (!HAS_OBJECTIVE && !HAS_FEASIBILITY) {
            return;
        }

        /**
         * Global search (dense scan): Scan selections directly without
         * duplicate check because variables across selections are disjoint.
         */
        if (a_IS_GLOBAL_SEARCH) {
            auto is_variable_improvable =
                [HAS_OBJECTIVE,
                 HAS_FEASIBILITY](const auto *a_VARIABLE_PTR) noexcept {
                    if (HAS_OBJECTIVE &&
                        a_VARIABLE_PTR->is_objective_improvable()) {
                        return true;
                    }
                    if (HAS_FEASIBILITY &&
                        a_VARIABLE_PTR->is_feasibility_improvable()) {
                        return true;
                    }
                    return false;
                };

            for (auto *selection_ptr : m_selection_ptrs) {
                if (selection_ptr == nullptr) {
                    continue;
                }
                auto *selected_variable_ptr =
                    selection_ptr->selected_variable_ptr;
                if (selected_variable_ptr == nullptr) {
                    continue;
                }

                const bool IS_SELECTED_VARIABLE_IMPROVABLE =
                    is_variable_improvable(selected_variable_ptr);

                if (IS_SELECTED_VARIABLE_IMPROVABLE) {
                    for (const auto *variable_ptr :
                         selection_ptr->variable_ptrs) {
                        if (variable_ptr != selected_variable_ptr) {
                            const int VARIABLE_INDEX =
                                this->move_index(variable_ptr);
                            if (VARIABLE_INDEX >= 0) {
                                auto &move = this->m_moves[VARIABLE_INDEX];
                                move.bivariable.alterations[0].first =
                                    selected_variable_ptr;
                                a_move_ptrs->push_back(&move);
                            }
                        }
                    }
                } else {
                    for (const auto *variable_ptr :
                         selection_ptr->variable_ptrs) {
                        if (variable_ptr != selected_variable_ptr &&
                            is_variable_improvable(variable_ptr)) {
                            const int VARIABLE_INDEX =
                                this->move_index(variable_ptr);
                            if (VARIABLE_INDEX >= 0) {
                                auto &move = this->m_moves[VARIABLE_INDEX];
                                move.bivariable.alterations[0].first =
                                    selected_variable_ptr;
                                a_move_ptrs->push_back(&move);
                            }
                        }
                    }
                }
            }
            return;
        }

        /**
         * Sparse push with epoch stamping.
         */
        this->advance_epoch();
        auto collect_moves_for_variable = [this, a_move_ptrs](
                                              const auto *a_VARIABLE_PTR) {
            const int VARIABLE_INDEX = this->move_index(a_VARIABLE_PTR);
            if (VARIABLE_INDEX < 0) {
                return;
            }
            auto *selection_ptr = a_VARIABLE_PTR->selection_ptr();
            if (selection_ptr == nullptr) {
                return;
            }
            auto *selected_variable_ptr = selection_ptr->selected_variable_ptr;
            if (selected_variable_ptr == nullptr) {
                return;
            }
            if (a_VARIABLE_PTR != selected_variable_ptr) {
                if (this->m_collected_epochs[VARIABLE_INDEX] !=
                    this->m_current_epoch) {
                    this->m_collected_epochs[VARIABLE_INDEX] =
                        this->m_current_epoch;
                    this->m_moves[VARIABLE_INDEX]
                        .bivariable.alterations[0]
                        .first = selected_variable_ptr;
                    a_move_ptrs->push_back(&this->m_moves[VARIABLE_INDEX]);
                }
            } else {
                for (const auto *other_variable_ptr :
                     selection_ptr->variable_ptrs) {
                    if (other_variable_ptr != a_VARIABLE_PTR) {
                        const int OTHER_INDEX =
                            this->move_index(other_variable_ptr);
                        if (OTHER_INDEX >= 0 &&
                            this->m_collected_epochs[OTHER_INDEX] !=
                                this->m_current_epoch) {
                            this->m_collected_epochs[OTHER_INDEX] =
                                this->m_current_epoch;
                            this->m_moves[OTHER_INDEX]
                                .bivariable.alterations[0]
                                .first = selected_variable_ptr;
                            a_move_ptrs->push_back(&this->m_moves[OTHER_INDEX]);
                        }
                    }
                }
            }
        };

        if (HAS_OBJECTIVE) {
            for (const auto *variable_ptr :
                 *a_objective_improvable_variable_ptrs) {
                collect_moves_for_variable(variable_ptr);
            }
        }
        if (HAS_FEASIBILITY) {
            for (const auto *variable_ptr :
                 *a_feasibility_improvable_variable_ptrs) {
                collect_moves_for_variable(variable_ptr);
            }
        }
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::Variable<T_Variable, T_Expression> *> &
    mutable_variable_ptrs(void) const noexcept {
        return m_mutable_variable_ptrs;
    }
};
}  // namespace printemps::neighborhood
#endif
/*****************************************************************************/
// END
/*****************************************************************************/