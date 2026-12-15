/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_SOLUTION_EXTRACTOR_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_SOLUTION_EXTRACTOR_H__

#include "cdcl_core_constants.h"
#include "cdcl_model.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Extracts a full candidate binary solution from the current CDCLModel
 * assignment/phases (repairing selection constraints) and evaluates its total
 * violation against the original MatrixModel.
 */
class CDCLCoreSolutionExtractor {
   public:
    /*************************************************************************/
    static inline std::vector<int> extract_current_solution(
        const CDCLModel& a_MODEL) {
        const auto& VARIABLES           = a_MODEL.variables();
        const int   NUMBER_OF_VARIABLES = static_cast<int>(VARIABLES.size());
        std::vector<int> solution(NUMBER_OF_VARIABLES);
        for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
             variable_index++) {
            solution[variable_index] = VARIABLES[variable_index].is_assigned()
                                           ? VARIABLES[variable_index].value
                                           : VARIABLES[variable_index].phase;
        }

        const CDCLStaticModel* STATIC_MODEL_PTR = a_MODEL.static_model();
        if (STATIC_MODEL_PTR == nullptr) {
            return solution;
        }

        const auto& INITIAL_ACTIVITIES = STATIC_MODEL_PTR->initial_activities();
        const bool  HAS_INITIAL_ACTIVITIES = !INITIAL_ACTIVITIES.empty();

        for (const auto& selection_variable_indices :
             STATIC_MODEL_PTR->selection_variable_indices()) {
            if (selection_variable_indices.empty()) {
                continue;
            }
            int count = 0;
            for (const int variable_index : selection_variable_indices) {
                if (solution[variable_index] == 1) {
                    count++;
                }
            }
            if (count == 1) {
                continue;
            }

            int best_variable_index = CDCLCoreConstant::NO_VARIABLE;
            if (count > 1) {
                for (const int variable_index : selection_variable_indices) {
                    if (solution[variable_index] != 1) {
                        continue;
                    }
                    if (best_variable_index == CDCLCoreConstant::NO_VARIABLE) {
                        best_variable_index = variable_index;
                        continue;
                    }
                    const auto& CURRENT_VARIABLE = VARIABLES[variable_index];
                    const auto& BEST_VARIABLE = VARIABLES[best_variable_index];
                    if (CURRENT_VARIABLE.is_assigned() &&
                        !BEST_VARIABLE.is_assigned()) {
                        best_variable_index = variable_index;
                    } else if (CURRENT_VARIABLE.is_assigned() &&
                               BEST_VARIABLE.is_assigned()) {
                        if (CURRENT_VARIABLE.decision_level == 0 &&
                            BEST_VARIABLE.decision_level > 0) {
                            best_variable_index = variable_index;
                        } else if (BEST_VARIABLE.decision_level != 0 &&
                                   CURRENT_VARIABLE.decision_level >
                                       BEST_VARIABLE.decision_level) {
                            best_variable_index = variable_index;
                        } else if (CURRENT_VARIABLE.decision_level ==
                                       BEST_VARIABLE.decision_level &&
                                   HAS_INITIAL_ACTIVITIES &&
                                   INITIAL_ACTIVITIES[variable_index] >
                                       INITIAL_ACTIVITIES
                                           [best_variable_index]) {
                            best_variable_index = variable_index;
                        }
                    } else if (!CURRENT_VARIABLE.is_assigned() &&
                               !BEST_VARIABLE.is_assigned()) {
                        if (HAS_INITIAL_ACTIVITIES &&
                            INITIAL_ACTIVITIES[variable_index] >
                                INITIAL_ACTIVITIES[best_variable_index]) {
                            best_variable_index = variable_index;
                        }
                    }
                }
            } else {
                for (const int variable_index : selection_variable_indices) {
                    if (best_variable_index == CDCLCoreConstant::NO_VARIABLE) {
                        best_variable_index = variable_index;
                        continue;
                    }
                    if (HAS_INITIAL_ACTIVITIES &&
                        INITIAL_ACTIVITIES[variable_index] >
                            INITIAL_ACTIVITIES[best_variable_index]) {
                        best_variable_index = variable_index;
                    }
                }
            }

            for (const int variable_index : selection_variable_indices) {
                solution[variable_index] =
                    (variable_index == best_variable_index) ? 1 : 0;
            }
        }

        return solution;
    }

    /*************************************************************************/
    static inline double compute_total_violation(
        const CDCLStaticModel*  a_STATIC_MODEL_PTR,
        const std::vector<int>& a_SOLUTION) {
        if (a_STATIC_MODEL_PTR == nullptr ||
            a_STATIC_MODEL_PTR->instance_ptr() == nullptr) {
            return 0.0;
        }
        auto*       instance_ptr = a_STATIC_MODEL_PTR->instance_ptr();
        const auto& MATRIX       = instance_ptr->constraint_coefficients;
        const auto& LOWER_BOUNDS = instance_ptr->constraint_lower_bounds.values;
        const auto& UPPER_BOUNDS = instance_ptr->constraint_upper_bounds.values;
        const int   NUMBER_OF_CONSTRAINTS = instance_ptr->number_of_constraints;

        double total_violation = 0.0;
        for (int constraint_index = 0; constraint_index < NUMBER_OF_CONSTRAINTS;
             constraint_index++) {
            const int ROW_BEGIN = MATRIX.row_ptrs[constraint_index];
            const int ROW_END   = MATRIX.row_ptrs[constraint_index + 1];

            double left_hand_side = 0.0;
            for (int entry_index = ROW_BEGIN; entry_index < ROW_END;
                 entry_index++) {
                if (a_SOLUTION[MATRIX.column_indices[entry_index]]) {
                    left_hand_side += MATRIX.values[entry_index];
                }
            }

            const double LOWER_BOUND = LOWER_BOUNDS[constraint_index];
            const double UPPER_BOUND = UPPER_BOUNDS[constraint_index];

            if (std::isfinite(LOWER_BOUND) && left_hand_side < LOWER_BOUND) {
                total_violation += (LOWER_BOUND - left_hand_side);
            }
            if (std::isfinite(UPPER_BOUND) && left_hand_side > UPPER_BOUND) {
                total_violation += (left_hand_side - UPPER_BOUND);
            }
        }
        return total_violation;
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
