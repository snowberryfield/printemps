/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_INTEGER_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_INTEGER_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::model {
template <class T_Variable, class T_Expression>
class Model;
}  // namespace printemps::model

namespace printemps::neighborhood {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class IntegerMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    std::vector<model_component::Variable<T_Variable, T_Expression> *>
                                            m_mutable_variable_ptrs;
    model::Model<T_Variable, T_Expression> *m_model_ptr         = nullptr;
    int                                     m_move_index_offset = 0;

   public:
    /*************************************************************************/
    IntegerMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    inline void initialize(void) override {
        AbstractMoveGenerator<T_Variable, T_Expression>::initialize();
        m_mutable_variable_ptrs.clear();
        m_model_ptr         = nullptr;
        m_move_index_offset = 0;
    }

    /*************************************************************************/
    inline void setup(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
                                               &a_RAW_VARIABLE_PTRS,
        model::Model<T_Variable, T_Expression> *a_model_ptr         = nullptr,
        const int                               a_MOVE_INDEX_OFFSET = 0) {
        this->initialize();
        m_move_index_offset = a_MOVE_INDEX_OFFSET;
        m_mutable_variable_ptrs =
            extract_mutable_variable_ptrs(a_RAW_VARIABLE_PTRS);
        m_model_ptr = a_model_ptr;
        this->setup_moves();
    }

    /*************************************************************************/
    inline void setup_moves(void) {
        /**
         *  "Shift" move for integer variables:
         *  e.g) integer variable 0 <= x <= 10 (x \in Z)
         *  move: {(x = 5), (x = 7), (x = 3), (x = 8)} (if x = 6)
         *        {(x = 1), (x = 5)} (if x = 0)
         *        {(x = 9), (x = 5)} (if x = 10)
         */
        const int VARIABLES_SIZE = m_mutable_variable_ptrs.size();

        this->m_moves.clear();
        this->m_flags.clear();

        this->m_moves.resize(4 * VARIABLES_SIZE);
        this->m_flags.resize(4 * VARIABLES_SIZE);

        for (int i = 0; i < VARIABLES_SIZE; i++) {
            auto &move = this->m_moves[4 * i];

            move.type                         = MoveType::Integer;
            move.univariable.variable_ptr     = m_mutable_variable_ptrs[i];
            move.univariable.target_value     = 0;
            move.univariable.move_index       = m_move_index_offset + 4 * i;
            move.is_binary_move               = false;
            move.is_univariable_move          = true;
            move.is_selection_move            = false;
            move.is_special_neighborhood_move = false;
            move.is_available                 = true;
            move.overlap_rate                 = 0.0;

            this->m_moves[4 * i + 1] = move;
            this->m_moves[4 * i + 1].univariable.move_index =
                m_move_index_offset + 4 * i + 1;
            this->m_moves[4 * i + 2] = move;
            this->m_moves[4 * i + 2].univariable.move_index =
                m_move_index_offset + 4 * i + 2;
            this->m_moves[4 * i + 3] = move;
            this->m_moves[4 * i + 3].univariable.move_index =
                m_move_index_offset + 4 * i + 3;
        }

        const int TOTAL_VARIABLES =
            (m_model_ptr != nullptr)
                ? m_model_ptr->reference().number_of_variables()
                : 0;
        this->setup_to_move_index(m_mutable_variable_ptrs, TOTAL_VARIABLES, 1);

        for (int i = 0; i < VARIABLES_SIZE; i++) {
            this->refresh_moves(m_mutable_variable_ptrs[i], i);
        }
    }

    /*************************************************************************/
    inline void refresh_moves(
        const model_component::Variable<T_Variable, T_Expression>
                 *a_VARIABLE_PTR,
        const int a_VARIABLE_INDEX) noexcept {
        constexpr int DELTA_MAX   = 10000;
        const auto    VALUE       = a_VARIABLE_PTR->value();
        const auto    LOWER_BOUND = a_VARIABLE_PTR->lower_bound();
        const auto    UPPER_BOUND = a_VARIABLE_PTR->upper_bound();
        const int     BASE_INDEX  = 4 * a_VARIABLE_INDEX;

        if (VALUE != UPPER_BOUND) {
            this->m_moves[BASE_INDEX].univariable.target_value = VALUE + 1;
            this->m_moves[BASE_INDEX].is_available             = true;
        } else {
            this->m_moves[BASE_INDEX].is_available = false;
        }

        if (VALUE != LOWER_BOUND) {
            this->m_moves[BASE_INDEX + 1].univariable.target_value = VALUE - 1;
            this->m_moves[BASE_INDEX + 1].is_available             = true;
        } else {
            this->m_moves[BASE_INDEX + 1].is_available = false;
        }

        if (VALUE < UPPER_BOUND - 4 && UPPER_BOUND != constant::INT_HALF_MAX) {
            const auto DELTA = std::min(DELTA_MAX, (UPPER_BOUND - VALUE) / 2);
            this->m_moves[BASE_INDEX + 2].univariable.target_value =
                VALUE + DELTA;
            this->m_moves[BASE_INDEX + 2].is_available = true;
        } else {
            this->m_moves[BASE_INDEX + 2].is_available = false;
        }

        if (VALUE > LOWER_BOUND + 4 && LOWER_BOUND != constant::INT_HALF_MIN) {
            const auto DELTA = std::max(-DELTA_MAX, (LOWER_BOUND - VALUE) / 2);
            this->m_moves[BASE_INDEX + 3].univariable.target_value =
                VALUE + DELTA;
            this->m_moves[BASE_INDEX + 3].is_available = true;
        } else {
            this->m_moves[BASE_INDEX + 3].is_available = false;
        }
    }

    /*************************************************************************/
    inline void refresh_moves(
        const model_component::Variable<T_Variable, T_Expression>
            *a_VARIABLE_PTR) noexcept {
        const int VARIABLE_INDEX = this->move_index(a_VARIABLE_PTR);
        if (VARIABLE_INDEX >= 0) {
            this->refresh_moves(a_VARIABLE_PTR, VARIABLE_INDEX);
        }
    }

    /*************************************************************************/
    inline void refresh_all_moves(void) noexcept {
        const int VARIABLES_SIZE =
            static_cast<int>(m_mutable_variable_ptrs.size());
        for (int i = 0; i < VARIABLES_SIZE; i++) {
            this->refresh_moves(m_mutable_variable_ptrs[i], i);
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
        [[maybe_unused]] const bool a_IS_GLOBAL_SEARCH = false) override {
        const bool HAS_OBJECTIVE =
            (a_objective_improvable_variable_ptrs != nullptr) &&
            (!a_objective_improvable_variable_ptrs->empty());
        const bool HAS_FEASIBILITY =
            (a_feasibility_improvable_variable_ptrs != nullptr) &&
            (!a_feasibility_improvable_variable_ptrs->empty());

        if (!HAS_OBJECTIVE && !HAS_FEASIBILITY) {
            return;
        }

        auto collect_moves_without_check = [this, a_move_ptrs](
                                               const auto *a_VARIABLE_PTR) {
            const int VARIABLE_INDEX = this->move_index(a_VARIABLE_PTR);
            if (VARIABLE_INDEX >= 0) {
                this->refresh_moves(a_VARIABLE_PTR, VARIABLE_INDEX);
                const int BASE_INDEX = 4 * VARIABLE_INDEX;
                for (int k = 0; k < 4; k++) {
                    if (this->m_moves[BASE_INDEX + k].is_available) {
                        a_move_ptrs->push_back(&this->m_moves[BASE_INDEX + k]);
                    }
                }
            }
        };

        if (!HAS_OBJECTIVE && HAS_FEASIBILITY) {
            for (const auto *variable_ptr :
                 *a_feasibility_improvable_variable_ptrs) {
                collect_moves_without_check(variable_ptr);
            }
            return;
        }

        if (HAS_OBJECTIVE && !HAS_FEASIBILITY) {
            for (const auto *variable_ptr :
                 *a_objective_improvable_variable_ptrs) {
                collect_moves_without_check(variable_ptr);
            }
            return;
        }

        const int START = static_cast<int>(a_move_ptrs->size());
        auto      collect_moves_for_variable = [this, a_move_ptrs](
                                              const auto *a_VARIABLE_PTR) {
            const int VARIABLE_INDEX = this->move_index(a_VARIABLE_PTR);
            if (VARIABLE_INDEX >= 0 && !this->m_flags.get(VARIABLE_INDEX)) {
                this->m_flags.set(VARIABLE_INDEX, true);
                this->refresh_moves(a_VARIABLE_PTR, VARIABLE_INDEX);
                const int BASE_INDEX = 4 * VARIABLE_INDEX;
                for (int k = 0; k < 4; k++) {
                    if (this->m_moves[BASE_INDEX + k].is_available) {
                        a_move_ptrs->push_back(&this->m_moves[BASE_INDEX + k]);
                    }
                }
            }
        };

        for (const auto *variable_ptr : *a_objective_improvable_variable_ptrs) {
            collect_moves_for_variable(variable_ptr);
        }
        for (const auto *variable_ptr :
             *a_feasibility_improvable_variable_ptrs) {
            collect_moves_for_variable(variable_ptr);
        }

        const int NUMBER_OF_COLLECTED_MOVES =
            static_cast<int>(a_move_ptrs->size());
        if (!this->m_moves.empty()) {
            const auto *MOVES_DATA = &this->m_moves[0];
            for (int i = START; i < NUMBER_OF_COLLECTED_MOVES; i++) {
                const int VARIABLE_INDEX =
                    static_cast<int>((*a_move_ptrs)[i] - MOVES_DATA) / 4;
                this->m_flags.set(VARIABLE_INDEX, false);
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
