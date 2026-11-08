/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_EXTRACTOR_GF2_SOLVER_H__
#define PRINTEMPS_PREPROCESS_EXTRACTOR_GF2_SOLVER_H__

namespace printemps::preprocess {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct GF2SolverResult {
    bool is_solved;
    std::vector<std::pair<model_component::Variable<T_Variable, T_Expression> *,
                          T_Variable>>
        fixed_variables;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class GF2Solver {
   public:
    inline static const std::string LABEL = "GF2 Solver";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    GF2Solver(void) {
        this->initialize();
    }

    /*************************************************************************/
    GF2Solver(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        this->m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline GF2SolverResult<T_Variable, T_Expression> solve(void) {
        GF2SolverResult<T_Variable, T_Expression> result{false, {}};
        if (m_model_ptr == nullptr) {
            return result;
        }

        /**
         * Set up number of GF(2) equations.
         */
        auto &gf2_constraint_ptrs =
            m_model_ptr->reference().constraint_type.gf2_ptrs;
        const int GF2_CONSTRAINT_PTRS_SIZE = gf2_constraint_ptrs.size();

        /**
         * Set up binary/key variables sets.
         */
        std::unordered_set<
            model_component::Variable<T_Variable, T_Expression> *>
            binary_variable_ptrs;
        std::unordered_set<
            model_component::Variable<T_Variable, T_Expression> *>
            key_variable_ptrs;

        for (const auto &constraint_ptr : gf2_constraint_ptrs) {
            auto &expression       = constraint_ptr->expression();
            auto  key_variable_ptr = constraint_ptr->key_variable_ptr();
            for (const auto &sensitivity : expression.sensitivities()) {
                if (sensitivity.first != key_variable_ptr) {
                    binary_variable_ptrs.insert(sensitivity.first);
                } else {
                    key_variable_ptrs.insert(sensitivity.first);
                }
            }
        }

        /**
         * If the number of binary/key variables do not match that of
         * the GF(2) equations, skip the following processes.
         */
        if (static_cast<int>(binary_variable_ptrs.size()) !=
            GF2_CONSTRAINT_PTRS_SIZE) {
            return result;
        }

        if (static_cast<int>(key_variable_ptrs.size()) !=
            GF2_CONSTRAINT_PTRS_SIZE) {
            return result;
        }

        /**
         * Set up the maps between component pointers and matrix indices.
         */
        utility::DenseIndexMap<
            model_component::Variable<T_Variable, T_Expression>>
            variable_map(m_model_ptr->reference().number_of_variables());

        utility::DenseIndexMap<
            model_component::Constraint<T_Variable, T_Expression>>
            constraint_map(m_model_ptr->reference().number_of_constraints());

        int variable_index = 0;
        for (const auto &variable_ptr : binary_variable_ptrs) {
            variable_map.insert(variable_ptr, variable_index++);
        }

        int constraint_index = 0;
        for (const auto &constraint_ptr : gf2_constraint_ptrs) {
            constraint_map.insert(constraint_ptr, constraint_index++);
        }

        /**
         * Solve GF(2) equations.
         */
        utility::BinaryMatrix binary_matrix(GF2_CONSTRAINT_PTRS_SIZE,
                                            GF2_CONSTRAINT_PTRS_SIZE);
        std::vector<int>      constant_values(GF2_CONSTRAINT_PTRS_SIZE, 0);

        for (const auto &constraint_ptr : gf2_constraint_ptrs) {
            auto &expression       = constraint_ptr->expression();
            auto  key_variable_ptr = constraint_ptr->key_variable_ptr();
            int   row              = constraint_map.forward_at(constraint_ptr);
            for (const auto &sensitivity : expression.sensitivities()) {
                if (sensitivity.first != key_variable_ptr) {
                    int column = variable_map.forward_at(sensitivity.first);
                    binary_matrix[row][column] = 1;
                }
            }
            constant_values[row] =
                static_cast<int>(expression.constant_value()) & 1;
        }

        auto  matrix_result = binary_matrix.inverse_and_rank();
        auto &inverse       = matrix_result.first;
        int   rank          = matrix_result.second;

        /**
         * If the GF(2) matrix is not full-rank, skip the following processes.
         */
        if (rank != GF2_CONSTRAINT_PTRS_SIZE) {
            return result;
        }

        /**
         * Determine the values of variables in GF(2) equations based on the
         * result above.
         */
        auto solution = inverse.dot(constant_values);

        std::unordered_map<
            model_component::Variable<T_Variable, T_Expression> *, T_Variable>
            evaluated_values;

        for (int i = 0; i < GF2_CONSTRAINT_PTRS_SIZE; i++) {
            auto *variable_ptr = variable_map.reverse_at(i);
            result.fixed_variables.emplace_back(variable_ptr, solution[i]);
            evaluated_values[variable_ptr] = solution[i];
        }

        for (const auto &constraint_ptr : gf2_constraint_ptrs) {
            auto  &expression       = constraint_ptr->expression();
            auto   key_variable_ptr = constraint_ptr->key_variable_ptr();
            double value            = expression.constant_value();
            for (const auto &sensitivity : expression.sensitivities()) {
                if (sensitivity.first != key_variable_ptr) {
                    value += evaluated_values[sensitivity.first];
                }
            }
            double key_coefficient =
                expression.sensitivities().at(key_variable_ptr);
            const auto FIXED_VALUE =
                static_cast<T_Variable>(-value / key_coefficient);
            result.fixed_variables.emplace_back(key_variable_ptr, FIXED_VALUE);
        }

        result.is_solved = true;
        return result;
    }

    /*************************************************************************/
    inline void apply(
        const GF2SolverResult<T_Variable, T_Expression> &a_RESULT) {
        if (!a_RESULT.is_solved) {
            return;
        }
        for (const auto &pair : a_RESULT.fixed_variables) {
            pair.first->fix_by(pair.second);
        }
    }

    /*************************************************************************/
    inline std::string format_message(
        const std::pair<model_component::Variable<T_Variable, T_Expression> *,
                        T_Variable> &a_PAIR) const {
        if (a_PAIR.first == nullptr) {
            return "";
        }
        return "The value of variable " + a_PAIR.first->name() +
               " was fixed at " + std::to_string(a_PAIR.second) + ".";
    }

    /*************************************************************************/
    inline void print(
        const GF2SolverResult<T_Variable, T_Expression> &a_RESULT) const {
        if (a_RESULT.is_solved) {
            for (const auto &pair : a_RESULT.fixed_variables) {
                const auto MESSAGE = this->format_message(pair);
                if (!MESSAGE.empty()) {
                    utility::print_message(MESSAGE, true);
                }
            }
        } else {
            utility::print_message("Failed.", true);
        }
    }

    /*************************************************************************/
    inline GF2SolverResult<T_Variable, T_Expression> run(
        const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Attempting to solve GF(2) equations...",
                               a_IS_ENABLED_PRINT);

        const auto RESULT = this->solve();
        this->apply(RESULT);

        if (a_IS_ENABLED_PRINT) {
            this->print(RESULT);
            utility::print_message("Done.", true);
        }
        return RESULT;
    }
};
}  // namespace printemps::preprocess

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
