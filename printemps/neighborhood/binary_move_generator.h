/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_BINARY_MOVE_GENERATOR_H__
#define PRINTEMPS_NEIGHBORHOOD_BINARY_MOVE_GENERATOR_H__

#include "abstract_move_generator.h"

namespace printemps::model {
template <class T_Variable, class T_Expression>
class Model;
}  // namespace printemps::model

namespace printemps::neighborhood {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class BinaryMoveGenerator
    : public AbstractMoveGenerator<T_Variable, T_Expression> {
   private:
    std::vector<model_component::Variable<T_Variable, T_Expression> *>
                                                  m_mutable_variable_ptrs;
    std::vector<Move<T_Variable, T_Expression> *> m_all_move_ptrs;
    model::Model<T_Variable, T_Expression>       *m_model_ptr = nullptr;

   public:
    /*************************************************************************/
    BinaryMoveGenerator(void) {
        /// nothing to do
    }

    /*************************************************************************/
    inline void initialize(void) override {
        AbstractMoveGenerator<T_Variable, T_Expression>::initialize();
        m_mutable_variable_ptrs.clear();
        m_all_move_ptrs.clear();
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
         * "Flip" move for binary variables:
         * e.g) binary variable x \in {0, 1}
         *  move: {(x = 1)} (if x = 0)
         *        {(x = 0)} (if x = 1)
         */
        const int VARIABLES_SIZE = m_mutable_variable_ptrs.size();

        this->m_moves.clear();
        this->m_flags.clear();

        this->m_moves.resize(VARIABLES_SIZE);
        this->m_flags.resize(VARIABLES_SIZE);
        this->m_all_move_ptrs.resize(VARIABLES_SIZE);

        for (int i = 0; i < VARIABLES_SIZE; i++) {
            auto &move = this->m_moves[i];

            move.type                         = MoveType::Binary;
            move.univariable.variable_ptr     = m_mutable_variable_ptrs[i];
            move.univariable.target_value     = 0;
            move.univariable.move_index       = i;
            move.is_binary_move               = true;
            move.is_univariable_move          = true;
            move.is_selection_move            = false;
            move.is_special_neighborhood_move = false;
            move.is_available                 = true;
            move.overlap_rate                 = 0.0;

            this->m_all_move_ptrs[i] = &move;
        }

        const int TOTAL_VARIABLES =
            (m_model_ptr != nullptr)
                ? m_model_ptr->reference().number_of_variables()
                : 0;
        this->setup_to_move_index(m_mutable_variable_ptrs, TOTAL_VARIABLES, 1);
    }

    /*************************************************************************/
    inline void collect_all_moves(
        std::vector<Move<T_Variable, T_Expression> *> *a_move_ptrs) override {
        a_move_ptrs->insert(a_move_ptrs->end(),  //
                            m_all_move_ptrs.begin(), m_all_move_ptrs.end());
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

        if (!HAS_OBJECTIVE && HAS_FEASIBILITY) {
            for (const auto *variable_ptr :
                 *a_feasibility_improvable_variable_ptrs) {
                const int VARIABLE_INDEX = this->move_index(variable_ptr);
                if (VARIABLE_INDEX >= 0) {
                    a_move_ptrs->push_back(&this->m_moves[VARIABLE_INDEX]);
                }
            }
            return;
        }

        if (HAS_OBJECTIVE && !HAS_FEASIBILITY) {
            for (const auto *variable_ptr :
                 *a_objective_improvable_variable_ptrs) {
                const int VARIABLE_INDEX = this->move_index(variable_ptr);
                if (VARIABLE_INDEX >= 0) {
                    a_move_ptrs->push_back(&this->m_moves[VARIABLE_INDEX]);
                }
            }
            return;
        }

        const int START = static_cast<int>(a_move_ptrs->size());
        for (const auto *variable_ptr : *a_objective_improvable_variable_ptrs) {
            const int VARIABLE_INDEX = this->move_index(variable_ptr);
            if (VARIABLE_INDEX >= 0 && !this->m_flags.get(VARIABLE_INDEX)) {
                this->m_flags.set(VARIABLE_INDEX, true);
                a_move_ptrs->push_back(&this->m_moves[VARIABLE_INDEX]);
            }
        }
        for (const auto *variable_ptr :
             *a_feasibility_improvable_variable_ptrs) {
            const int VARIABLE_INDEX = this->move_index(variable_ptr);
            if (VARIABLE_INDEX >= 0 && !this->m_flags.get(VARIABLE_INDEX)) {
                this->m_flags.set(VARIABLE_INDEX, true);
                a_move_ptrs->push_back(&this->m_moves[VARIABLE_INDEX]);
            }
        }

        const int NUMBER_OF_COLLECTED_MOVES =
            static_cast<int>(a_move_ptrs->size());
        if (!this->m_moves.empty()) {
            const auto *MOVES_DATA = &this->m_moves[0];
            for (int i = START; i < NUMBER_OF_COLLECTED_MOVES; i++) {
                const int VARIABLE_INDEX =
                    static_cast<int>((*a_move_ptrs)[i] - MOVES_DATA);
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
