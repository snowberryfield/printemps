/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_STATUS_H__
#define PRINTEMPS_SOLVER_STATUS_H__

#include "termination_status.h"

namespace printemps::solver {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Solver;

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct Status {
    model::Model<T_Variable, T_Expression>* model_ptr;
    option::Option                          option;

    T_Expression      objective;
    T_Expression      total_violation;
    bool              is_found_feasible_solution;
    TerminationStatus termination_status;

    /*************************************************************************/
    inline bool is_proven_infeasible(void) const noexcept {
        return this->termination_status == TerminationStatus::INFEASIBLE;
    }

    std::string start_date_time;
    std::string finish_date_time;

    std::string name;
    int         number_of_variables;
    int         number_of_constraints;
    double      elapsed_time;
    int         number_of_pdlp_runs;
    int         number_of_cdcl_runs;
    int         number_of_lagrange_dual_runs;
    int         number_of_local_search_runs;
    int         number_of_tabu_search_runs;
    long        number_of_pdlp_iterations;
    long        number_of_cdcl_iterations;
    long        number_of_lagrange_dual_iterations;
    long        number_of_local_search_iterations;
    long        number_of_tabu_search_iterations;
    long        number_of_tabu_search_loops;
    long        number_of_evaluated_moves;

    double averaged_inner_iteration_speed;
    double averaged_move_evaluation_speed;

    double averaged_number_of_threads_move_evaluation;

    long   evaluation_cache_hits;
    long   evaluation_cache_misses;
    double evaluation_cache_hit_rate;

    std::unordered_map<std::string, multi_array::ValueProxy<double>>
        penalty_coefficients;

    std::unordered_map<std::string, multi_array::ValueProxy<long>>
        update_counts;
    std::unordered_map<std::string, multi_array::ValueProxy<long>>
        violation_counts;

    /*************************************************************************/
    Status(Solver<T_Variable, T_Expression>* a_solver_ptr) {
        this->setup(a_solver_ptr);
    }

    /*************************************************************************/
    Status(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->model_ptr = nullptr;
        this->option.initialize();

        this->objective                  = 0;
        this->total_violation            = 0;
        this->is_found_feasible_solution = false;
        this->termination_status         = TerminationStatus::UNKNOWN;

        this->start_date_time.clear();
        this->finish_date_time.clear();
        this->name                               = "";
        this->number_of_variables                = 0;
        this->number_of_constraints              = 0;
        this->elapsed_time                       = 0.0;
        this->number_of_pdlp_runs                = 0;
        this->number_of_cdcl_runs                = 0;
        this->number_of_lagrange_dual_runs       = 0;
        this->number_of_local_search_runs        = 0;
        this->number_of_tabu_search_runs         = 0;
        this->number_of_pdlp_iterations          = 0;
        this->number_of_cdcl_iterations          = 0;
        this->number_of_local_search_iterations  = 0;
        this->number_of_lagrange_dual_iterations = 0;
        this->number_of_tabu_search_iterations   = 0;
        this->number_of_tabu_search_loops        = 0;
        this->number_of_evaluated_moves          = 0;

        this->averaged_inner_iteration_speed             = 0.0;
        this->averaged_move_evaluation_speed             = 0.0;
        this->averaged_number_of_threads_move_evaluation = 0.0;
        this->evaluation_cache_hits                      = 0;
        this->evaluation_cache_misses                    = 0;
        this->evaluation_cache_hit_rate                  = 0.0;

        this->penalty_coefficients.clear();
        this->update_counts.clear();
        this->violation_counts.clear();
    }

    /*************************************************************************/
    inline void setup(Solver<T_Variable, T_Expression>* a_solver_ptr) {
        const auto& TABU_SEARCH_RESULT =
            a_solver_ptr->tabu_search_controller().result();

        const auto& GLOBAL_STATE = a_solver_ptr->global_state();
        const auto& STATISTICS   = GLOBAL_STATE.execution_statistics;
        const auto& INCUMBENT_SOLUTION =
            GLOBAL_STATE.incumbent_holder.global_augmented_incumbent_solution();

        this->model_ptr = a_solver_ptr->model_ptr();
        this->option    = a_solver_ptr->option_original();

        this->objective = INCUMBENT_SOLUTION.objective;

        this->total_violation            = INCUMBENT_SOLUTION.total_violation;
        this->is_found_feasible_solution = INCUMBENT_SOLUTION.is_feasible;

        if (GLOBAL_STATE.termination_status != TerminationStatus::UNKNOWN) {
            this->termination_status = GLOBAL_STATE.termination_status;
        } else if (this->option.general.time_max >= 0 &&
                   a_solver_ptr->time_keeper().elapsed_time() >=
                       this->option.general.time_max) {
            this->termination_status = TerminationStatus::TIME_OVER;
        } else if (this->option.tabu_search.is_enabled &&
                   this->option.tabu_search.outer_iteration_max >= 0 &&
                   STATISTICS.number_of_tabu_search_runs > 0 &&
                   TABU_SEARCH_RESULT.state.iteration >=
                       this->option.tabu_search.outer_iteration_max) {
            this->termination_status = TerminationStatus::ITERATION_OVER;
        } else {
            this->termination_status = TerminationStatus::UNKNOWN;
        }

        this->start_date_time  = a_solver_ptr->start_date_time();
        this->finish_date_time = a_solver_ptr->finish_date_time();

        this->name = this->model_ptr->name();
        this->number_of_variables =
            this->model_ptr->reference().number_of_variables();
        this->number_of_constraints =
            this->model_ptr->reference().number_of_constraints();
        this->elapsed_time = a_solver_ptr->time_keeper().elapsed_time();

        this->number_of_pdlp_runs = STATISTICS.number_of_pdlp_runs;
        this->number_of_cdcl_runs = STATISTICS.number_of_cdcl_runs;
        this->number_of_lagrange_dual_runs =
            STATISTICS.number_of_lagrange_dual_runs;
        this->number_of_local_search_runs =
            STATISTICS.number_of_local_search_runs;
        this->number_of_tabu_search_runs =
            STATISTICS.number_of_tabu_search_runs;

        this->number_of_pdlp_iterations = STATISTICS.number_of_pdlp_iterations;
        this->number_of_cdcl_iterations = STATISTICS.number_of_cdcl_iterations;
        this->number_of_local_search_iterations =
            STATISTICS.number_of_local_search_iterations;
        this->number_of_lagrange_dual_iterations =
            STATISTICS.number_of_lagrange_dual_iterations;
        this->number_of_tabu_search_iterations =
            STATISTICS.number_of_tabu_search_inner_iterations;
        this->number_of_tabu_search_loops =
            STATISTICS.number_of_tabu_search_outer_iterations;
        this->number_of_evaluated_moves =
            STATISTICS.number_of_tabu_search_evaluated_moves;

        this->averaged_inner_iteration_speed =
            STATISTICS.averaged_inner_iteration_speed();
        this->averaged_move_evaluation_speed =
            STATISTICS.averaged_move_evaluation_speed();
        this->averaged_number_of_threads_move_evaluation =
            STATISTICS.averaged_number_of_threads_move_evaluation();

        this->penalty_coefficients = this->model_ptr->state_exporter()
                                         .export_named_penalty_coefficients();
        this->update_counts =
            this->model_ptr->state_exporter().export_named_update_counts(
                &a_solver_ptr->global_state().memory);
        this->violation_counts =
            this->model_ptr->state_exporter().export_named_violation_counts(
                &a_solver_ptr->global_state().memory);

        if (this->model_ptr != nullptr) {
            const auto& CACHE =
                this->model_ptr->neighborhood().evaluation_cache();
            this->evaluation_cache_hits     = CACHE.cache_hits();
            this->evaluation_cache_misses   = CACHE.cache_misses();
            this->evaluation_cache_hit_rate = CACHE.cache_hit_rate();
        }
    }

    /*************************************************************************/
    inline void print_penalty_coefficients(void) const {
        multi_array::print_values(this->penalty_coefficients,
                                  "penalty_coefficients");
    }

    /*************************************************************************/
    inline void print_update_counts(void) const {
        multi_array::print_values(this->update_counts, "update_counts");
    }

    /*************************************************************************/
    inline void print_violation_counts(void) const {
        multi_array::print_values(this->violation_counts, "violation_counts");
    }

    /*************************************************************************/
    inline void add_summary(utility::json::JSONObject* a_object_ptr) const {
        a_object_ptr->emplace_back(  //
            "version", constant::VERSION);

        a_object_ptr->emplace_back(  //
            "name", this->name);

        a_object_ptr->emplace_back(  //
            "number_of_variables", this->number_of_variables);

        a_object_ptr->emplace_back(  //
            "number_of_constraints", this->number_of_constraints);

        a_object_ptr->emplace_back(  //
            "objective", this->objective);

        a_object_ptr->emplace_back(  //
            "total_violation", this->total_violation);

        a_object_ptr->emplace_back(  //
            "is_found_feasible_solution", this->is_found_feasible_solution);

        a_object_ptr->emplace_back(  //
            "termination_status",
            TerminationStatusInverseMap.at(this->termination_status));

        a_object_ptr->emplace_back(  //
            "start_date_time", this->start_date_time);

        a_object_ptr->emplace_back(  //
            "finish_date_time", this->finish_date_time);

        a_object_ptr->emplace_back(  //
            "elapsed_time", this->elapsed_time);

        a_object_ptr->emplace_back(  //
            "number_of_pdlp_runs", this->number_of_pdlp_runs);

        a_object_ptr->emplace_back(  //
            "number_of_cdcl_runs", this->number_of_cdcl_runs);

        a_object_ptr->emplace_back(  //
            "number_of_lagrange_dual_runs", this->number_of_lagrange_dual_runs);

        a_object_ptr->emplace_back(  //
            "number_of_local_search_runs", this->number_of_local_search_runs);

        a_object_ptr->emplace_back(  //
            "number_of_tabu_search_runs", this->number_of_tabu_search_runs);

        a_object_ptr->emplace_back(  //
            "number_of_pdlp_iterations", this->number_of_pdlp_iterations);

        a_object_ptr->emplace_back(  //
            "number_of_cdcl_iterations", this->number_of_cdcl_iterations);

        a_object_ptr->emplace_back(                //
            "number_of_lagrange_dual_iterations",  //
            this->number_of_lagrange_dual_iterations);

        a_object_ptr->emplace_back(               //
            "number_of_local_search_iterations",  //
            this->number_of_local_search_iterations);

        a_object_ptr->emplace_back(              //
            "number_of_tabu_search_iterations",  //
            this->number_of_tabu_search_iterations);

        a_object_ptr->emplace_back(         //
            "number_of_tabu_search_loops",  //
            this->number_of_tabu_search_loops);

        a_object_ptr->emplace_back(       //
            "number_of_evaluated_moves",  //
            this->number_of_evaluated_moves);

        a_object_ptr->emplace_back(            //
            "averaged_inner_iteration_speed",  //
            this->averaged_inner_iteration_speed);

        a_object_ptr->emplace_back(            //
            "averaged_move_evaluation_speed",  //
            this->averaged_move_evaluation_speed);

        a_object_ptr->emplace_back(                        //
            "averaged_number_of_threads_move_evaluation",  //
            this->averaged_number_of_threads_move_evaluation);

        a_object_ptr->emplace_back(  //
            "evaluation_cache_hits", this->evaluation_cache_hits);

        a_object_ptr->emplace_back(  //
            "evaluation_cache_misses", this->evaluation_cache_misses);

        a_object_ptr->emplace_back(  //
            "evaluation_cache_hit_rate", this->evaluation_cache_hit_rate);

        if (this->model_ptr != nullptr) {
            const auto& PROBLEM_SIZE_REDUCER =
                this->model_ptr->problem_size_reducer();

            a_object_ptr->emplace_back(                       //
                "variable_bound_update_count_in_preprocess",  //
                PROBLEM_SIZE_REDUCER.basic()
                    .variable_bound_update_count_in_preprocess());

            a_object_ptr->emplace_back(                         //
                "variable_bound_update_count_in_optimization",  //
                PROBLEM_SIZE_REDUCER.basic()
                    .variable_bound_update_count_in_optimization());
        } else {
            a_object_ptr->emplace_back(
                "variable_bound_update_count_in_preprocess", 0);
            a_object_ptr->emplace_back(
                "variable_bound_update_count_in_optimization", 0);
        }
    }

    /*************************************************************************/
    inline void add_option(utility::json::JSONObject* a_object_ptr) const {
        a_object_ptr->emplace_back("option", this->option.to_json());
    }

    /*************************************************************************/
    inline void add_nonzero_detail(
        utility::json::JSONObject* a_object_ptr) const {
        if (this->model_ptr == nullptr) {
            return;
        }
        using namespace model_handler;
        const std::array<std::string, 2> LABELS = {"original", "presolved"};
        const std::array<  //
            const VariableReference<T_Variable, T_Expression>*, 2>
            VARIABLE_REFERENCE_PTRS = {
                &(this->model_ptr->reference_original().variable),
                &(this->model_ptr->reference().variable)};
        const std::array<  //
            const ConstraintReference<T_Variable, T_Expression>*, 2>
            CONSTRAINT_REFERENCE_PTRS = {
                &(this->model_ptr->reference_original().constraint),
                &(this->model_ptr->reference().constraint)};

        utility::json::JSONObject nonzero_detail;

        for (int i = 0; i < 2; i++) {
            const auto  LABEL = LABELS[i];
            const auto& VARIABLE_PTRS =
                VARIABLE_REFERENCE_PTRS[i]->mutable_variable_ptrs;
            const auto& CONSTRAINT_PTRS =
                CONSTRAINT_REFERENCE_PTRS[i]->enabled_constraint_ptrs;
            const int VARIABLES_SIZE   = VARIABLE_PTRS.size();
            const int CONSTRAINTS_SIZE = CONSTRAINT_PTRS.size();

            long   nonzero                 = 0;
            double density                 = 0.0;
            double variable_nonzero_mean   = 0.0;
            double constraint_nonzero_mean = 0.0;

            utility::Range<int> variable_nonzero_range;
            utility::Range<int> constraint_nonzero_range;

            for (auto&& constraint_ptr : CONSTRAINT_PTRS) {
                const int NUMBER_OF_RELATED_VARIABLES =
                    constraint_ptr->expression().sensitivities().size();
                nonzero += NUMBER_OF_RELATED_VARIABLES;
                constraint_nonzero_range.update(NUMBER_OF_RELATED_VARIABLES);
            }

            for (auto&& variable_ptr : VARIABLE_PTRS) {
                const int NUMBER_OF_RELATED_CONSTRAINTS =
                    variable_ptr->related_constraint_ptrs().size();
                variable_nonzero_range.update(NUMBER_OF_RELATED_CONSTRAINTS);
            }

            if (VARIABLES_SIZE > 0 && CONSTRAINTS_SIZE > 0) {
                density = static_cast<double>(nonzero) /
                          (static_cast<double>(VARIABLES_SIZE) *
                           static_cast<double>(CONSTRAINTS_SIZE));
            }

            if (VARIABLES_SIZE > 0) {
                variable_nonzero_mean = static_cast<double>(nonzero) /
                                        static_cast<double>(VARIABLES_SIZE);
            }

            if (CONSTRAINTS_SIZE > 0) {
                constraint_nonzero_mean = static_cast<double>(nonzero) /
                                          static_cast<double>(CONSTRAINTS_SIZE);
            }

            utility::json::JSONObject object;

            object.emplace_back("nonzero", nonzero);
            object.emplace_back("density", density);

            object.emplace_back(  //
                "variable_nonzero_mean", variable_nonzero_mean);

            object.emplace_back(  //
                "variable_nonzero_min", variable_nonzero_range.min());

            object.emplace_back(  //
                "variable_nonzero_max", variable_nonzero_range.max());

            object.emplace_back(  //
                "constraint_nonzero_mean", constraint_nonzero_mean);

            object.emplace_back(  //
                "constraint_nonzero_min", constraint_nonzero_range.min());

            object.emplace_back(  //
                "constraint_nonzero_max", constraint_nonzero_range.max());

            nonzero_detail.emplace_back(LABEL, object);
        }
        a_object_ptr->emplace_back("nonzero_detail", nonzero_detail);
    }

    /*************************************************************************/
    inline void add_variable_detail(
        utility::json::JSONObject* a_object_ptr) const {
        if (this->model_ptr == nullptr) {
            return;
        }
        using namespace model_handler;
        const std::array<std::string, 2> LABELS = {"original", "presolved"};
        const std::array<const VariableReference<T_Variable, T_Expression>*, 2>
            VARIABLE_REFERENCE_PTRS = {
                &(this->model_ptr->reference_original().variable),
                &(this->model_ptr->reference().variable)};

        utility::json::JSONObject variable_detail;

        for (int i = 0; i < 2; i++) {
            const auto  LABEL     = LABELS[i];
            const auto& REFERENCE = (*VARIABLE_REFERENCE_PTRS[i]);

            utility::json::JSONObject object;
            object.emplace_back("all", REFERENCE.variable_ptrs.size());
            object.emplace_back("fixed", REFERENCE.fixed_variable_ptrs.size());
            object.emplace_back("mutable",
                                REFERENCE.mutable_variable_ptrs.size());

            variable_detail.emplace_back(LABEL, object);
        }

        a_object_ptr->emplace_back("variable_detail", variable_detail);
    }

    /*************************************************************************/
    inline void add_variable_type_detail(
        utility::json::JSONObject* a_object_ptr) const {
        if (this->model_ptr == nullptr) {
            return;
        }
        using namespace model_handler;
        const std::array<std::string, 2> LABELS = {"original", "presolved"};
        const std::array<const VariableTypeReference<T_Variable, T_Expression>*,
                         2>
            VARIABLE_TYPE_REFERENCE_PTRS = {
                &(this->model_ptr->reference_original().variable_type),
                &(this->model_ptr->reference().variable_type)};

        utility::json::JSONObject variable_type_detail;

        for (int i = 0; i < 2; i++) {
            const auto  LABEL     = LABELS[i];
            const auto& REFERENCE = (*VARIABLE_TYPE_REFERENCE_PTRS[i]);

            auto compute_number_of_variables =
                [&](const auto& a_VARIABLE_PTRS) -> std::size_t {
                return (i == 0) ? a_VARIABLE_PTRS.size()
                                : Reference<T_Variable, T_Expression>::
                                      count_mutable_variables(a_VARIABLE_PTRS);
            };

            utility::json::JSONObject object;

            object.emplace_back(  //
                "binary",         //
                compute_number_of_variables(REFERENCE.binary_variable_ptrs));

            object.emplace_back(  //
                "integer",        //
                compute_number_of_variables(REFERENCE.integer_variable_ptrs));

            object.emplace_back(  //
                "selection",      //
                compute_number_of_variables(REFERENCE.selection_variable_ptrs));

            object.emplace_back(  //
                "dependent_binary",
                compute_number_of_variables(
                    REFERENCE.dependent_binary_variable_ptrs));

            object.emplace_back(      //
                "dependent_integer",  //
                compute_number_of_variables(
                    REFERENCE.dependent_integer_variable_ptrs));

            variable_type_detail.emplace_back(LABEL, object);
        }
        a_object_ptr->emplace_back("variable_type_detail",
                                   variable_type_detail);
    }

    /*************************************************************************/
    inline void add_constraint_detail(
        utility::json::JSONObject* a_object_ptr) const {
        if (this->model_ptr == nullptr) {
            return;
        }
        using namespace model_handler;
        const std::array<std::string, 2> LABELS = {"original", "presolved"};
        const std::array<  //
            const ConstraintReference<T_Variable, T_Expression>*, 2>
            CONSTRAINT_REFERENCE_PTRS = {
                &(this->model_ptr->reference_original().constraint),
                &(this->model_ptr->reference().constraint)};

        utility::json::JSONObject constraint_detail;

        for (int i = 0; i < 2; i++) {
            const auto  LABEL     = LABELS[i];
            const auto& REFERENCE = (*CONSTRAINT_REFERENCE_PTRS[i]);

            utility::json::JSONObject object;

            object.emplace_back(  //
                "all", REFERENCE.constraint_ptrs.size());

            object.emplace_back(  //
                "enabled", REFERENCE.enabled_constraint_ptrs.size());

            object.emplace_back(  //
                "disabled", REFERENCE.disabled_constraint_ptrs.size());

            constraint_detail.emplace_back(LABEL, object);
        }

        a_object_ptr->emplace_back("constraint_detail", constraint_detail);
    }

    /*************************************************************************/
    inline void add_constraint_type_detail(
        utility::json::JSONObject* a_object_ptr) const {
        if (this->model_ptr == nullptr) {
            return;
        }
        using namespace model_handler;
        const std::array<std::string, 2> LABELS = {"original", "presolved"};
        const std::array<  //
            const ConstraintTypeReference<T_Variable, T_Expression>*, 2>
            CONSTRAINT_TYPE_REFERENCE_PTRS = {
                &(this->model_ptr->reference_original().constraint_type),
                &(this->model_ptr->reference().constraint_type)};

        utility::json::JSONObject constraint_type_detail;

        for (int i = 0; i < 2; i++) {
            const auto  LABEL     = LABELS[i];
            const auto& REFERENCE = (*CONSTRAINT_TYPE_REFERENCE_PTRS[i]);

            auto compute_number_of_constraints =
                [&](const auto& a_CONSTRAINT_PTRS) -> std::size_t {
                return (i == 0)
                           ? a_CONSTRAINT_PTRS.size()
                           : Reference<T_Variable, T_Expression>::
                                 count_enabled_constraints(a_CONSTRAINT_PTRS);
            };

            utility::json::JSONObject object;

            object.emplace_back(  //
                "empty",          //
                compute_number_of_constraints(REFERENCE.empty_ptrs));

            object.emplace_back(  //
                "singleton",      //
                compute_number_of_constraints(REFERENCE.singleton_ptrs));

            object.emplace_back(  //
                "exclusive_or",   //
                compute_number_of_constraints(REFERENCE.exclusive_or_ptrs));

            object.emplace_back(  //
                "exclusive_nor",  //
                compute_number_of_constraints(REFERENCE.exclusive_nor_ptrs));

            object.emplace_back(      //
                "inverted_integers",  //
                compute_number_of_constraints(
                    REFERENCE.inverted_integers_ptrs));

            object.emplace_back(      //
                "balanced_integers",  //
                compute_number_of_constraints(
                    REFERENCE.balanced_integers_ptrs));

            object.emplace_back(          //
                "constant_sum_integers",  //
                compute_number_of_constraints(
                    REFERENCE.constant_sum_integers_ptrs));

            object.emplace_back(                 //
                "constant_difference_integers",  //
                compute_number_of_constraints(
                    REFERENCE.constant_difference_integers_ptrs));

            object.emplace_back(            //
                "constant_ratio_integers",  //
                compute_number_of_constraints(
                    REFERENCE.constant_ratio_integers_ptrs));

            object.emplace_back(  //
                "aggregation",    //
                compute_number_of_constraints(REFERENCE.aggregation_ptrs));

            object.emplace_back(  //
                "precedence",     //
                compute_number_of_constraints(REFERENCE.precedence_ptrs));

            object.emplace_back(   //
                "variable_bound",  //
                compute_number_of_constraints(REFERENCE.variable_bound_ptrs));

            object.emplace_back(            //
                "trinomial_exclusive_nor",  //
                compute_number_of_constraints(
                    REFERENCE.trinomial_exclusive_nor_ptrs));

            object.emplace_back(   //
                "all_or_nothing",  //
                compute_number_of_constraints(REFERENCE.all_or_nothing_ptrs));

            object.emplace_back(     //
                "set_partitioning",  //
                compute_number_of_constraints(REFERENCE.set_partitioning_ptrs));

            object.emplace_back(  //
                "set_packing",    //
                compute_number_of_constraints(REFERENCE.set_packing_ptrs));

            object.emplace_back(  //
                "set_covering",   //
                compute_number_of_constraints(REFERENCE.set_covering_ptrs));

            object.emplace_back(  //
                "cardinality",    //
                compute_number_of_constraints(REFERENCE.cardinality_ptrs));

            object.emplace_back(       //
                "invariant_knapsack",  //
                compute_number_of_constraints(
                    REFERENCE.invariant_knapsack_ptrs));

            object.emplace_back(      //
                "multiple_covering",  //
                compute_number_of_constraints(
                    REFERENCE.multiple_covering_ptrs));

            object.emplace_back(  //
                "binary_flow",    //
                compute_number_of_constraints(REFERENCE.binary_flow_ptrs));

            object.emplace_back(  //
                "integer_flow",   //
                compute_number_of_constraints(REFERENCE.integer_flow_ptrs));

            object.emplace_back(   //
                "soft_selection",  //
                compute_number_of_constraints(REFERENCE.soft_selection_ptrs));

            object.emplace_back(  //
                "min_max",        //
                compute_number_of_constraints(REFERENCE.min_max_ptrs));

            object.emplace_back(  //
                "max_min",        //
                compute_number_of_constraints(REFERENCE.max_min_ptrs));

            object.emplace_back(  //
                "intermediate",   //
                compute_number_of_constraints(REFERENCE.intermediate_ptrs));

            object.emplace_back(      //
                "equation_knapsack",  //
                compute_number_of_constraints(
                    REFERENCE.equation_knapsack_ptrs));

            object.emplace_back(  //
                "bin_packing",    //
                compute_number_of_constraints(REFERENCE.bin_packing_ptrs));

            object.emplace_back(  //
                "knapsack",       //
                compute_number_of_constraints(REFERENCE.knapsack_ptrs));

            object.emplace_back(     //
                "integer_knapsack",  //
                compute_number_of_constraints(REFERENCE.integer_knapsack_ptrs));

            object.emplace_back(  //
                "gf2",            //
                compute_number_of_constraints(REFERENCE.gf2_ptrs));

            object.emplace_back(   //
                "general_linear",  //
                compute_number_of_constraints(REFERENCE.general_linear_ptrs));

            constraint_type_detail.emplace_back(LABEL, object);
        }

        a_object_ptr->emplace_back("constraint_type_detail",
                                   constraint_type_detail);
    }

    /*************************************************************************/
    inline void add_partial_feasible_enumeration(
        utility::json::JSONObject* a_object_ptr) const {
        utility::json::JSONArray groups;
        if (this->model_ptr != nullptr) {
            const auto& SMALL_CONSTRAINT_GROUPS =
                this->model_ptr->partial_feasible_enumerator()
                    .small_constraint_groups();

            for (const auto& group : SMALL_CONSTRAINT_GROUPS) {
                utility::json::JSONArray variables;
                for (const auto* variable_ptr : group.variable_ptrs) {
                    variables.emplace_back(variable_ptr->name());
                }

                utility::json::JSONArray constraints;
                for (const auto* constraint_ptr : group.constraint_ptrs) {
                    constraints.emplace_back(constraint_ptr->name());
                }

                utility::json::JSONArray solutions;
                for (const auto& solution : group.solutions) {
                    utility::json::JSONObject solution_object;
                    for (const auto& entry : solution) {
                        solution_object.emplace_back(entry.first->name(),
                                                     entry.second);
                    }
                    solutions.emplace_back(solution_object);
                }

                utility::json::JSONObject fixed_variables;
                for (const auto& entry : group.fixed_variables) {
                    fixed_variables.emplace_back(entry.first->name(),
                                                 entry.second);
                }

                utility::json::JSONArray equal_variable_pairs;
                for (const auto& pair : group.equal_variable_pairs) {
                    utility::json::JSONArray pair_array;
                    pair_array.emplace_back(pair.first->name());
                    pair_array.emplace_back(pair.second->name());
                    equal_variable_pairs.emplace_back(pair_array);
                }

                utility::json::JSONArray not_equal_variable_pairs;
                for (const auto& pair : group.not_equal_variable_pairs) {
                    utility::json::JSONArray pair_array;
                    pair_array.emplace_back(pair.first->name());
                    pair_array.emplace_back(pair.second->name());
                    not_equal_variable_pairs.emplace_back(pair_array);
                }

                utility::json::JSONArray implied_binary_clauses;
                for (const auto& clause : group.implied_binary_clauses) {
                    utility::json::JSONObject clause_object;
                    clause_object.emplace_back(
                        "first_variable", clause.first_variable_ptr->name());
                    clause_object.emplace_back("first_is_negated",
                                               clause.first_is_negated);
                    clause_object.emplace_back(
                        "second_variable", clause.second_variable_ptr->name());
                    clause_object.emplace_back("second_is_negated",
                                               clause.second_is_negated);
                    implied_binary_clauses.emplace_back(clause_object);
                }

                utility::json::JSONObject group_object;
                group_object.emplace_back("variables", variables);
                group_object.emplace_back("constraints", constraints);
                group_object.emplace_back("number_of_solutions",
                                          group.number_of_solutions);
                group_object.emplace_back("solutions", solutions);
                group_object.emplace_back("fixed_variables", fixed_variables);
                group_object.emplace_back("equal_variable_pairs",
                                          equal_variable_pairs);
                group_object.emplace_back("not_equal_variable_pairs",
                                          not_equal_variable_pairs);
                group_object.emplace_back("implied_binary_clauses",
                                          implied_binary_clauses);
                groups.emplace_back(group_object);
            }
        }

        a_object_ptr->emplace_back("partial_feasible_enumeration_groups",
                                   groups);
    }

    /*************************************************************************/
    inline void write_json_by_name(const std::string& a_FILE_NAME) const {
        utility::json::JSONObject object;
        this->add_summary(&object);
        this->add_variable_detail(&object);
        this->add_variable_type_detail(&object);
        this->add_constraint_detail(&object);
        this->add_constraint_type_detail(&object);
        this->add_nonzero_detail(&object);
        this->add_partial_feasible_enumeration(&object);
        this->add_option(&object);

        /// Penalty coefficients
        object.emplace_back(         //
            "penalty_coefficients",  //
            multi_array::create_json_object(penalty_coefficients));

        /// Update counts
        object.emplace_back(  //
            "update_counts",  //
            multi_array::create_json_object(update_counts));

        /// Violation counts
        object.emplace_back(     //
            "violation_counts",  //
            multi_array::create_json_object(violation_counts));

        utility::json::write_json_object(object, a_FILE_NAME);
    }

    /*************************************************************************/
    inline void write_json_by_array(const std::string& a_FILE_NAME) const {
        utility::json::JSONObject object;
        this->add_summary(&object);
        this->add_variable_detail(&object);
        this->add_variable_type_detail(&object);
        this->add_constraint_detail(&object);
        this->add_constraint_type_detail(&object);
        this->add_nonzero_detail(&object);
        this->add_partial_feasible_enumeration(&object);
        this->add_option(&object);

        /// Penalty coefficients
        object.emplace_back(         //
            "penalty_coefficients",  //
            multi_array::create_json_array(penalty_coefficients));

        /// Update counts
        object.emplace_back(  //
            "update_counts",  //
            multi_array::create_json_array(update_counts));

        /// Violation counts
        object.emplace_back(     //
            "violation_counts",  //
            multi_array::create_json_array(violation_counts));

        utility::json::write_json_object(object, a_FILE_NAME);
    }
};
}  // namespace printemps::solver

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
