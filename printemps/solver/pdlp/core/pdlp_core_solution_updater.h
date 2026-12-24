/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_PDLP_CORE_PDLP_CORE_SOLUTION_UPDATER_H__
#define PRINTEMPS_SOLVER_PDLP_CORE_PDLP_CORE_SOLUTION_UPDATER_H__

#include "matrix_model/matrix_model.h"
#include "pdlp_core_state.h"

namespace printemps::solver::pdlp::core {
/*****************************************************************************/
class PDLPCoreSolutionUpdater {
   private:
    const matrix_model::MatrixModel* m_instance_ptr;
    option::Option                   m_option;

   public:
    /*************************************************************************/
    PDLPCoreSolutionUpdater(void) {
        this->initialize();
    }

    /*************************************************************************/
    PDLPCoreSolutionUpdater(const matrix_model::MatrixModel* a_INSTANCE_PTR,
                            const option::Option&            a_OPTION) {
        this->setup(a_INSTANCE_PTR, a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_instance_ptr = nullptr;
        m_option.initialize();
    }

    /*************************************************************************/
    inline void setup(const matrix_model::MatrixModel* a_INSTANCE_PTR,
                      const option::Option&            a_OPTION) {
        this->initialize();
        m_instance_ptr = a_INSTANCE_PTR;
        m_option       = a_OPTION;
    }

    /*************************************************************************/
    inline void update_products(PDLPCoreState* a_state_ptr) const {
        auto& state = *a_state_ptr;
        m_instance_ptr->dual_constraint_coefficients.dot(&state.primal.product,
                                                         state.dual.solution);
        m_instance_ptr->constraint_coefficients.dot(&state.dual.product,
                                                    state.primal.solution);
    }

    /*************************************************************************/
    inline void update_solution(PDLPCoreState* a_state_ptr) const {
        auto&        state                 = *a_state_ptr;
        double       step_size_trial       = state.step_size_current;
        const auto&  INSTANCE              = *m_instance_ptr;
        const int    NUMBER_OF_VARIABLES   = INSTANCE.number_of_variables;
        const int    NUMBER_OF_CONSTRAINTS = INSTANCE.number_of_constraints;
        const double PRIMAL_WEIGHT         = state.primal_weight;
        const double INVERSE_PRIMAL_WEIGHT = 1.0 / PRIMAL_WEIGHT;

        const double* PRINTEMPS_RESTRICT primal_solution_ptr =
            state.primal.solution.values.data();
        const double* PRINTEMPS_RESTRICT primal_product_ptr =
            state.primal.product.values.data();
        const double* PRINTEMPS_RESTRICT primal_objective_ptr =
            INSTANCE.objective_coefficients.values.data();
        const double* PRINTEMPS_RESTRICT primal_lower_bounds_ptr =
            INSTANCE.variable_lower_bounds.values.data();
        const double* PRINTEMPS_RESTRICT primal_upper_bounds_ptr =
            INSTANCE.variable_upper_bounds.values.data();
        double* PRINTEMPS_RESTRICT primal_solution_trial_ptr =
            state.primal.solution_trial.values.data();
        double* PRINTEMPS_RESTRICT primal_move_ptr =
            state.primal.move.values.data();

        const double* PRINTEMPS_RESTRICT dual_solution_ptr =
            state.dual.solution.values.data();
        const double* PRINTEMPS_RESTRICT dual_product_ptr =
            state.dual.product.values.data();
        const double* PRINTEMPS_RESTRICT dual_objective_ptr =
            INSTANCE.dual_objective_coefficients.values.data();
        const double* PRINTEMPS_RESTRICT dual_lower_bounds_ptr =
            INSTANCE.dual_lower_bounds.values.data();
        const double* PRINTEMPS_RESTRICT dual_upper_bounds_ptr =
            INSTANCE.dual_upper_bounds.values.data();
        double* PRINTEMPS_RESTRICT dual_solution_trial_ptr =
            state.dual.solution_trial.values.data();
        double* PRINTEMPS_RESTRICT dual_buffer_ptr =
            state.dual.buffer.values.data();

        while (true) {
            state.number_of_solution_update_attempt++;

            /// Primal (fused: step + clamp + move + squared norm)
            const double PRIMAL_STEP_SIZE =
                step_size_trial * INVERSE_PRIMAL_WEIGHT;
            double primal_move_square_sum = 0.0;

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static) \
    reduction(+ : primal_move_square_sum)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static) reduction(+ : primal_move_square_sum)
#endif
            for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
                const double PRIMAL_OLD = primal_solution_ptr[i];
                const double PRIMAL_RAW =
                    PRIMAL_OLD + PRIMAL_STEP_SIZE * (primal_product_ptr[i] -
                                                     primal_objective_ptr[i]);
                const double PRIMAL_NEW =
                    std::min(std::max(PRIMAL_RAW, primal_lower_bounds_ptr[i]),
                             primal_upper_bounds_ptr[i]);
                const double PRIMAL_DELTA    = PRIMAL_NEW - PRIMAL_OLD;
                primal_solution_trial_ptr[i] = PRIMAL_NEW;
                primal_move_ptr[i]           = PRIMAL_DELTA;
                primal_move_square_sum += PRIMAL_DELTA * PRIMAL_DELTA;
            }

            /// Dual product delta
            INSTANCE.constraint_coefficients.dot(&state.dual.buffer,
                                                 state.primal.move);

            /// Dual (fused: extrapolated product + step + clamp + move +
            /// squared norm + interaction)
            const double DUAL_STEP_SIZE       = step_size_trial * PRIMAL_WEIGHT;
            double       dual_move_square_sum = 0.0;
            double       interaction_sum      = 0.0;

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static) \
    reduction(+ : dual_move_square_sum, interaction_sum)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static) \
    reduction(+ : dual_move_square_sum, interaction_sum)
#endif
            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                const double DUAL_OLD          = dual_solution_ptr[i];
                const double DUAL_BUFFER_VALUE = dual_buffer_ptr[i];
                const double EXTRAPOLATED_PRODUCT =
                    dual_product_ptr[i] + 2.0 * DUAL_BUFFER_VALUE;
                const double DUAL_RAW =
                    DUAL_OLD + DUAL_STEP_SIZE * (dual_objective_ptr[i] -
                                                 EXTRAPOLATED_PRODUCT);
                const double DUAL_NEW =
                    std::min(std::max(DUAL_RAW, dual_lower_bounds_ptr[i]),
                             dual_upper_bounds_ptr[i]);
                const double DUAL_DELTA    = DUAL_NEW - DUAL_OLD;
                dual_solution_trial_ptr[i] = DUAL_NEW;
                dual_move_square_sum += DUAL_DELTA * DUAL_DELTA;
                interaction_sum += DUAL_DELTA * DUAL_BUFFER_VALUE;
            }

            const double MOVE_SQUARE_SUM =
                PRIMAL_WEIGHT * primal_move_square_sum +
                INVERSE_PRIMAL_WEIGHT * dual_move_square_sum;
            const double INTERACTION = std::fabs(interaction_sum);

            const double STEP_SIZE_LIMIT =
                INTERACTION > constant::EPSILON
                    ? 0.5 * MOVE_SQUARE_SUM / INTERACTION
                    : std::numeric_limits<double>::max();

            const double STEP_SIZE_CANDIDATE = std::min(
                (1.0 - std::pow(state.number_of_solution_update_attempt + 1.0,
                                m_option.pdlp.step_size_reduce_exponent)) *
                    STEP_SIZE_LIMIT,
                (1.0 + std::pow(state.number_of_solution_update_attempt + 1.0,
                                m_option.pdlp.step_size_extend_exponent)) *
                    step_size_trial);

            if (step_size_trial < STEP_SIZE_LIMIT) {
                std::swap(state.primal.solution.values,
                          state.primal.solution_trial.values);
                std::swap(state.dual.solution.values,
                          state.dual.solution_trial.values);
                state.dual.product += state.dual.buffer;
                INSTANCE.dual_constraint_coefficients.dot(&state.primal.product,
                                                          state.dual.solution);
                state.step_size_previous = step_size_trial;
                state.step_size_current  = STEP_SIZE_CANDIDATE;
                return;
            }
            step_size_trial = STEP_SIZE_CANDIDATE;
        }
    }

    /*************************************************************************/
    inline void update_averaged_solution(PDLPCoreState* a_state_ptr) const {
        auto& state = *a_state_ptr;
        state.step_size_cumulative_sum += state.step_size_previous;

        const double LEARNING_RATE =
            state.step_size_previous / state.step_size_cumulative_sum;
        const double FORGET_RATE = 1.0 - LEARNING_RATE;

        const int NUMBER_OF_VARIABLES   = m_instance_ptr->number_of_variables;
        const int NUMBER_OF_CONSTRAINTS = m_instance_ptr->number_of_constraints;

        double* PRINTEMPS_RESTRICT primal_solution_average_ptr =
            state.primal.solution_average.values.data();
        const double* PRINTEMPS_RESTRICT primal_solution_ptr =
            state.primal.solution.values.data();
        double* PRINTEMPS_RESTRICT primal_product_average_ptr =
            state.primal.product_average.values.data();
        const double* PRINTEMPS_RESTRICT primal_product_ptr =
            state.primal.product.values.data();

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static)
#endif
        for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
            primal_solution_average_ptr[i] =
                FORGET_RATE * primal_solution_average_ptr[i] +
                LEARNING_RATE * primal_solution_ptr[i];
            primal_product_average_ptr[i] =
                FORGET_RATE * primal_product_average_ptr[i] +
                LEARNING_RATE * primal_product_ptr[i];
        }

        double* PRINTEMPS_RESTRICT dual_solution_average_ptr =
            state.dual.solution_average.values.data();
        const double* PRINTEMPS_RESTRICT dual_solution_ptr =
            state.dual.solution.values.data();
        double* PRINTEMPS_RESTRICT dual_product_average_ptr =
            state.dual.product_average.values.data();
        const double* PRINTEMPS_RESTRICT dual_product_ptr =
            state.dual.product.values.data();

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static)
#endif
        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            dual_solution_average_ptr[i] =
                FORGET_RATE * dual_solution_average_ptr[i] +
                LEARNING_RATE * dual_solution_ptr[i];
            dual_product_average_ptr[i] =
                FORGET_RATE * dual_product_average_ptr[i] +
                LEARNING_RATE * dual_product_ptr[i];
        }
    }

    /*************************************************************************/
    inline void update_restart_solution(PDLPCoreState* a_state_ptr) const {
        auto& state           = *a_state_ptr;
        state.primal.solution = *(state.primal.solution_restart_candidate_ptr);
        state.dual.solution   = *(state.dual.solution_restart_candidate_ptr);
        this->update_products(a_state_ptr);
    }
};
}  // namespace printemps::solver::pdlp::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
