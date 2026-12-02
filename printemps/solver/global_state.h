/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_GLOBAL_STATE_H__
#define PRINTEMPS_SOLVER_GLOBAL_STATE_H__

#include "memory.h"
#include "search_tree.h"
#include "termination_status.h"
#include "minimal_progress_tracker.h"

namespace printemps::solver {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Solver;

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct GlobalState {
    model::Model<T_Variable, T_Expression>*   model_ptr;
    solver::Solver<T_Variable, T_Expression>* solver_ptr;

    solution::IncumbentHolder<T_Variable, T_Expression> incumbent_holder;
    Memory<T_Variable, T_Expression>                    memory;

    solution::SolutionArchive<T_Variable, T_Expression>
        feasible_solution_archive;
    solution::SolutionArchive<T_Variable, T_Expression>
        incumbent_solution_archive;

    SearchTree<T_Variable, T_Expression> search_tree;

    MinimalProgressTracker minimal_progress_tracker;

    /**
     * Solver-level termination status.
     */
    TerminationStatus termination_status;

    /*************************************************************************/
    inline bool is_proven_infeasible(void) const noexcept {
        return this->termination_status == TerminationStatus::INFEASIBLE;
    }

    /*************************************************************************/
    GlobalState(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->model_ptr  = nullptr;
        this->solver_ptr = nullptr;

        this->incumbent_holder.initialize();
        this->memory.initialize();
        this->feasible_solution_archive.initialize();
        this->incumbent_solution_archive.initialize();
        this->search_tree.initialize();
        this->minimal_progress_tracker.initialize();
        this->termination_status = TerminationStatus::UNKNOWN;
    }

    /*************************************************************************/
    inline void update_feasible_solution_archive(
        const std::vector<solution::SparseSolution<T_Variable, T_Expression>>&
            a_SOLUTIONS) {
        if (a_SOLUTIONS.size() == 0) {
            return;
        }
        this->feasible_solution_archive.push(a_SOLUTIONS);
    }

    /*************************************************************************/
    inline void update_incumbent_solution_archive_and_search_tree(
        const std::vector<solution::SparseSolution<T_Variable, T_Expression>>&
            a_SOLUTIONS) {
        if (a_SOLUTIONS.size() == 0) {
            return;
        }
        this->incumbent_solution_archive.push(a_SOLUTIONS);

        if (!this->incumbent_solution_archive.has_feasible_solution()) {
            if (this->incumbent_solution_archive.update_has_feasible_solution(
                    a_SOLUTIONS)) {
                this->incumbent_solution_archive.remove_infeasible_solutions();
                this->search_tree.initialize();
            }
        }

        this->search_tree.update(
            this->incumbent_solution_archive,
            this->incumbent_holder
                .global_augmented_incumbent_sparse_solution());
    }

    /*************************************************************************/
    inline void print_incumbent_summary(const bool a_IS_ENABLED_PRINT) const {
        const auto& GLOBAL_INCUMBENT_SCORE =
            this->incumbent_holder.global_augmented_incumbent_score();
        utility::print_info(
            " -- Incumbent objective: " +
                utility::to_string(GLOBAL_INCUMBENT_SCORE.objective, "%.5e"),
            a_IS_ENABLED_PRINT);

        utility::print_info(
            " -- Incumbent violation: " +
                utility::to_string(GLOBAL_INCUMBENT_SCORE.total_violation,
                                   "%.5e") +
                " (duplicate constraints included) ",
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_dual_bound(const bool a_IS_ENABLED_PRINT) const {
        utility::print_info(
            " -- Dual bound: " +
                utility::to_string(this->incumbent_holder.dual_bound(), "%.5e"),
            a_IS_ENABLED_PRINT);
    }
};
using IPGlobalState = GlobalState<int, double>;
}  // namespace printemps::solver

#endif
/*****************************************************************************/
// END
/*****************************************************************************/