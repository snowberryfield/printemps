/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_EXECUTION_STATISTICS_H__
#define PRINTEMPS_SOLVER_EXECUTION_STATISTICS_H__

namespace printemps::solver {
/*****************************************************************************/
struct ExecutionStatistics {
    int number_of_pdlp_runs;
    int number_of_cdcl_runs;
    int number_of_lagrange_dual_runs;
    int number_of_local_search_runs;
    int number_of_tabu_search_runs;

    long number_of_pdlp_iterations;
    long number_of_cdcl_iterations;
    long number_of_lagrange_dual_iterations;
    long number_of_local_search_iterations;
    long number_of_tabu_search_outer_iterations;
    long number_of_tabu_search_inner_iterations;
    long number_of_tabu_search_evaluated_moves;

    double total_pdlp_elapsed_time;
    double total_cdcl_elapsed_time;
    double total_lagrange_dual_elapsed_time;
    double total_local_search_elapsed_time;
    double total_tabu_search_elapsed_time;

    double weighted_inner_iteration_speed_sum;
    double weighted_move_evaluation_speed_sum;
    double weighted_number_of_threads_move_evaluation_sum;

    std::vector<option::algorithm_type::AlgorithmType>   executed_algorithms;
    std::optional<option::algorithm_type::AlgorithmType> last_executed_algorithm;
    bool has_other_solver_since_last_tabu_search;

    /*************************************************************************/
    ExecutionStatistics(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->number_of_pdlp_runs          = 0;
        this->number_of_cdcl_runs          = 0;
        this->number_of_lagrange_dual_runs = 0;
        this->number_of_local_search_runs  = 0;
        this->number_of_tabu_search_runs   = 0;

        this->number_of_pdlp_iterations              = 0;
        this->number_of_cdcl_iterations              = 0;
        this->number_of_lagrange_dual_iterations     = 0;
        this->number_of_local_search_iterations      = 0;
        this->number_of_tabu_search_outer_iterations = 0;
        this->number_of_tabu_search_inner_iterations = 0;
        this->number_of_tabu_search_evaluated_moves  = 0;

        this->total_pdlp_elapsed_time          = 0.0;
        this->total_cdcl_elapsed_time          = 0.0;
        this->total_lagrange_dual_elapsed_time = 0.0;
        this->total_local_search_elapsed_time  = 0.0;
        this->total_tabu_search_elapsed_time   = 0.0;

        this->weighted_inner_iteration_speed_sum               = 0.0;
        this->weighted_move_evaluation_speed_sum               = 0.0;
        this->weighted_number_of_threads_move_evaluation_sum   = 0.0;

        this->executed_algorithms.clear();
        this->last_executed_algorithm.reset();
        this->has_other_solver_since_last_tabu_search = true;
    }

    /*************************************************************************/
    inline void record_pdlp_run(const long   a_ITERATIONS,
                                const double a_ELAPSED_TIME) {
        this->number_of_pdlp_runs++;
        this->number_of_pdlp_iterations += a_ITERATIONS;
        this->total_pdlp_elapsed_time += a_ELAPSED_TIME;
        this->executed_algorithms.push_back(
            option::algorithm_type::AlgorithmType::PDLP);
        this->last_executed_algorithm =
            option::algorithm_type::AlgorithmType::PDLP;
        this->has_other_solver_since_last_tabu_search = true;
    }

    /*************************************************************************/
    inline void record_cdcl_run(const long   a_ITERATIONS,
                                const double a_ELAPSED_TIME) {
        this->number_of_cdcl_runs++;
        this->number_of_cdcl_iterations += a_ITERATIONS;
        this->total_cdcl_elapsed_time += a_ELAPSED_TIME;
        this->executed_algorithms.push_back(
            option::algorithm_type::AlgorithmType::CDCL);
        this->last_executed_algorithm =
            option::algorithm_type::AlgorithmType::CDCL;
        this->has_other_solver_since_last_tabu_search = true;
    }

    /*************************************************************************/
    inline void record_lagrange_dual_run(const long   a_ITERATIONS,
                                         const double a_ELAPSED_TIME) {
        this->number_of_lagrange_dual_runs++;
        this->number_of_lagrange_dual_iterations += a_ITERATIONS;
        this->total_lagrange_dual_elapsed_time += a_ELAPSED_TIME;
        this->executed_algorithms.push_back(
            option::algorithm_type::AlgorithmType::LagrangeDual);
        this->last_executed_algorithm =
            option::algorithm_type::AlgorithmType::LagrangeDual;
        this->has_other_solver_since_last_tabu_search = true;
    }

    /*************************************************************************/
    inline void record_local_search_run(const long   a_ITERATIONS,
                                        const double a_ELAPSED_TIME) {
        this->number_of_local_search_runs++;
        this->number_of_local_search_iterations += a_ITERATIONS;
        this->total_local_search_elapsed_time += a_ELAPSED_TIME;
        this->executed_algorithms.push_back(
            option::algorithm_type::AlgorithmType::LocalSearch);
        this->last_executed_algorithm =
            option::algorithm_type::AlgorithmType::LocalSearch;
        this->has_other_solver_since_last_tabu_search = true;
    }

    /*************************************************************************/
    inline void record_tabu_search_run_start(void) {
        this->number_of_tabu_search_runs++;
    }

    /*************************************************************************/
    inline void record_tabu_search_run_finish(
        const long   a_OUTER_ITERATIONS,
        const long   a_INNER_ITERATIONS,
        const long   a_EVALUATED_MOVES,
        const double a_ELAPSED_TIME,
        const double a_AVERAGED_INNER_ITERATION_SPEED,
        const double a_AVERAGED_MOVE_EVALUATION_SPEED,
        const double a_AVERAGED_NUMBER_OF_THREADS_MOVE_EVALUATION) {
        this->number_of_tabu_search_outer_iterations += a_OUTER_ITERATIONS;
        this->number_of_tabu_search_inner_iterations += a_INNER_ITERATIONS;
        this->number_of_tabu_search_evaluated_moves += a_EVALUATED_MOVES;
        this->total_tabu_search_elapsed_time += a_ELAPSED_TIME;

        if (a_OUTER_ITERATIONS > 0) {
            const double WEIGHT = static_cast<double>(a_OUTER_ITERATIONS);
            this->weighted_inner_iteration_speed_sum +=
                a_AVERAGED_INNER_ITERATION_SPEED * WEIGHT;
            this->weighted_move_evaluation_speed_sum +=
                a_AVERAGED_MOVE_EVALUATION_SPEED * WEIGHT;
            this->weighted_number_of_threads_move_evaluation_sum +=
                a_AVERAGED_NUMBER_OF_THREADS_MOVE_EVALUATION * WEIGHT;
        }

        this->executed_algorithms.push_back(
            option::algorithm_type::AlgorithmType::TabuSearch);
        this->last_executed_algorithm =
            option::algorithm_type::AlgorithmType::TabuSearch;
        this->has_other_solver_since_last_tabu_search = false;
    }

    /*************************************************************************/
    inline double averaged_inner_iteration_speed(void) const noexcept {
        if (this->number_of_tabu_search_outer_iterations <= 0) {
            return 0.0;
        }
        return this->weighted_inner_iteration_speed_sum /
               static_cast<double>(
                   this->number_of_tabu_search_outer_iterations);
    }

    /*************************************************************************/
    inline double averaged_move_evaluation_speed(void) const noexcept {
        if (this->number_of_tabu_search_outer_iterations <= 0) {
            return 0.0;
        }
        return this->weighted_move_evaluation_speed_sum /
               static_cast<double>(
                   this->number_of_tabu_search_outer_iterations);
    }

    /*************************************************************************/
    inline double averaged_number_of_threads_move_evaluation(
        void) const noexcept {
        if (this->number_of_tabu_search_outer_iterations <= 0) {
            return 0.0;
        }
        return this->weighted_number_of_threads_move_evaluation_sum /
               static_cast<double>(
                   this->number_of_tabu_search_outer_iterations);
    }

    /*************************************************************************/
    inline int number_of_runs(
        const option::algorithm_type::AlgorithmType a_ALGORITHM)
        const noexcept {
        switch (a_ALGORITHM) {
            case option::algorithm_type::AlgorithmType::PDLP:
                return this->number_of_pdlp_runs;
            case option::algorithm_type::AlgorithmType::CDCL:
                return this->number_of_cdcl_runs;
            case option::algorithm_type::AlgorithmType::LagrangeDual:
                return this->number_of_lagrange_dual_runs;
            case option::algorithm_type::AlgorithmType::LocalSearch:
                return this->number_of_local_search_runs;
            case option::algorithm_type::AlgorithmType::TabuSearch:
                return this->number_of_tabu_search_runs;
            default:
                return 0;
        }
    }
};
}  // namespace printemps::solver

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
