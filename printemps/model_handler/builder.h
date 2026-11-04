/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_HANDLER_BUILDER_H__
#define PRINTEMPS_MODEL_HANDLER_BUILDER_H__

namespace printemps::model_handler {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Builder {
   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

    /*************************************************************************/
    inline void presolve(const option::Option &a_OPTION,
                         const bool            a_IS_ENABLED_PRINT) {
        auto &model = *m_model_ptr;

        const bool IS_ENABLED_PARALLEL =
            a_OPTION.parallel.is_enabled_preprocess_parallelization;
        const int NUMBER_OF_THREADS =
            a_OPTION.parallel.number_of_threads_preprocess <= 0
#ifdef _OPENMP
                ? omp_get_max_threads()
#else
                ? 1
#endif
                : a_OPTION.parallel.number_of_threads_preprocess;

        bool continue_flag = true;
        while (continue_flag) {
            continue_flag = false;
            const auto RESULT = model.problem_size_reducer_basic().run(
                a_IS_ENABLED_PRINT, IS_ENABLED_PARALLEL, NUMBER_OF_THREADS);

            if (RESULT.is_reduced()) {
                this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                                NUMBER_OF_THREADS);
            }

            /**
             * Extract implicit equality constraints.
             */
            if (a_OPTION.preprocess
                    .is_enabled_extract_implicit_equality_constraints) {
                const auto RESULT = model.problem_size_reducer_special()
                                        .extract_implicit_equality_constraints(
                                            a_IS_ENABLED_PRINT);
                if (RESULT.is_reduced()) {
                    this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                                    NUMBER_OF_THREADS);
                    continue_flag = true;
                }
            }

            /**
             * Remove redundant set partitioning/covering/packing constraints.
             */
            if (a_OPTION.preprocess
                    .is_enabled_remove_redundant_set_constraints) {
                const auto RESULT =
                    model.problem_size_reducer_special()
                        .remove_redundant_set_constraints(a_IS_ENABLED_PRINT);
                if (RESULT.is_reduced()) {
                    this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                                    NUMBER_OF_THREADS);
                    continue_flag = true;
                }
            }

            /**
             * Remove redundant set variables.
             */
            if (a_OPTION.preprocess.is_enabled_remove_redundant_set_variables) {
                const auto RESULT =
                    model.problem_size_reducer_special()
                        .remove_redundant_set_variables(a_IS_ENABLED_PRINT);
                if (RESULT.is_reduced()) {
                    this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                                    NUMBER_OF_THREADS);
                    continue_flag = true;
                }
            }

            /**
             * Remove duplicated constraints.
             */
            if (a_OPTION.preprocess.is_enabled_remove_duplicated_constraints) {
                const auto RESULT =
                    model.problem_size_reducer_special()
                        .remove_duplicated_constraints(a_IS_ENABLED_PRINT);
                if (RESULT.is_reduced()) {
                    this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                                    NUMBER_OF_THREADS);
                    continue_flag = true;
                }
            }

            /**
             * Run partial feasible enumerator.
             */
            if (a_OPTION.preprocess.is_enabled_partial_feasible_enumeration) {
                model.partial_feasible_enumerator().run(
                    a_IS_ENABLED_PRINT, IS_ENABLED_PARALLEL, NUMBER_OF_THREADS);
            }

            /**
             * Remove implicitly fixed variables by checking precence and set
             * partitioning/packing constraints.
             */
            if (a_OPTION.preprocess
                    .is_enabled_remove_implicit_fixed_variables) {
                const auto RESULT =
                    model.problem_size_reducer_special()
                        .remove_implicit_fixed_variables_from_precedence_constraints(
                            a_IS_ENABLED_PRINT);
                if (RESULT.is_reduced()) {
                    this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                                    NUMBER_OF_THREADS);
                    continue_flag = true;
                }
            }

            /**
             * Remove implicitly fixed variables by partial feasible
             * enumeration.
             */
            if (a_OPTION.preprocess.is_enabled_partial_feasible_enumeration &&
                a_OPTION.preprocess
                    .is_enabled_remove_implicit_fixed_variables) {
                const auto RESULT =
                    model.problem_size_reducer_special()
                        .remove_implicit_fixed_variables_from_small_constraint_groups(
                            model.partial_feasible_enumerator()
                                .small_constraint_groups(),
                            a_IS_ENABLED_PRINT);
                if (RESULT.is_reduced()) {
                    this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                                    NUMBER_OF_THREADS);
                    continue_flag = true;
                    continue_flag = true;
                }
            }

            /**
             * Extract and eliminate the intermediate variables.
             */
            if (a_OPTION.preprocess.is_enabled_extract_dependent()) {
                while (true) {
                    if (a_OPTION.preprocess
                            .is_enabled_partial_feasible_enumeration) {
                        model.partial_feasible_enumerator().run(
                            a_IS_ENABLED_PRINT, IS_ENABLED_PARALLEL,
                            NUMBER_OF_THREADS);
                    }

                    const auto NUMBER_OF_EXTRACTED_DEPENDENT_BINARY_VARIABLES =
                        model.dependent_binary_variable_extractor().run(
                            a_OPTION, a_IS_ENABLED_PRINT);

                    const auto NUMBER_OF_EXTRACTED_DEPENDENT_INTEGER_VARIABLES =
                        model.dependent_integer_variable_extractor().run(
                            a_OPTION, a_IS_ENABLED_PRINT);

                    if (NUMBER_OF_EXTRACTED_DEPENDENT_BINARY_VARIABLES == 0 &&
                        NUMBER_OF_EXTRACTED_DEPENDENT_INTEGER_VARIABLES == 0) {
                        break;
                    }
                    this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                                    NUMBER_OF_THREADS);
                    continue_flag = true;

                    if (model.dependent_variable_eliminator().run(
                            a_IS_ENABLED_PRINT) > 0) {
                        this->update_derived_components(
                            false, IS_ENABLED_PARALLEL, NUMBER_OF_THREADS);
                        continue_flag = true;
                    }

                    const auto RESULT = model.problem_size_reducer_basic().run(
                        a_IS_ENABLED_PRINT, IS_ENABLED_PARALLEL,
                        NUMBER_OF_THREADS);
                    if (RESULT.is_reduced()) {
                        this->update_derived_components(
                            false, IS_ENABLED_PARALLEL, NUMBER_OF_THREADS);
                        continue_flag = true;
                    }
                }
            }
        }
    }

   public:
    /*************************************************************************/
    Builder(void) {
        this->initialize();
    }

    /*************************************************************************/
    Builder(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(
        model::Model<T_Variable, T_Expression> *a_model_ptr) noexcept {
        this->initialize();
        m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline void build(const option::Option &a_OPTION,
                      const bool            a_IS_ENABLED_PRINT) {
        auto &model = *m_model_ptr;

        const bool IS_ENABLED_PARALLEL =
            a_OPTION.parallel.is_enabled_preprocess_parallelization;
        const int NUMBER_OF_THREADS =
            a_OPTION.parallel.number_of_threads_preprocess <= 0
#ifdef _OPENMP
                ? omp_get_max_threads()
#else
                ? 1
#endif
                : a_OPTION.parallel.number_of_threads_preprocess;

        /**
         * Verify the problem.
         */
        model.verifier().verify_problem(a_IS_ENABLED_PRINT);

        /**
         * Determine unique name of variables and constraints.
         */
        this->setup_unique_names();

        /**
         * Initialize the derived components.
         */
        this->update_derived_components(true, IS_ENABLED_PARALLEL,
                                        NUMBER_OF_THREADS);

        /**
         * Store original categorization results. The final categorization would
         * be changed by presolving, extracting/eliminating intermediate
         * variables, and extracting selection constraints.
         */
        model.m_reference_original = model.m_reference;

        /**
         * Presolve the instance by removing redundant constraints and fixing
         * variables.
         */
        if (a_OPTION.preprocess.is_enabled_presolve) {
            this->presolve(a_OPTION, a_IS_ENABLED_PRINT);
        }

        /**
         * Extract selection constraints.
         */
        if (a_OPTION.neighborhood.selection_mode !=
            option::selection_mode::Off) {
            preprocess::SelectionExtractor<T_Variable, T_Expression>
                selection_extractor(m_model_ptr);
            selection_extractor.run(a_OPTION.neighborhood.selection_mode,
                                    a_IS_ENABLED_PRINT, IS_ENABLED_PARALLEL,
                                    NUMBER_OF_THREADS);
            this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                            NUMBER_OF_THREADS);
        }

        /**
         * Solve GF(2) equations if needed.
         */
        if (a_OPTION.preprocess.is_enabled_presolve &&
            model.reference().constraint_type.gf2_ptrs.size() > 0) {
            preprocess::GF2Solver<T_Variable, T_Expression> gf2_solver(
                m_model_ptr);
            const auto IS_SOLVED = gf2_solver.solve(a_IS_ENABLED_PRINT);

            /**
             * Update fixed variables.
             */
            if (IS_SOLVED) {
                this->update_derived_components(false, IS_ENABLED_PARALLEL,
                                                NUMBER_OF_THREADS);
            }
        }

        /**
         * Run final partial feasible enumerator.
         */
        if (a_OPTION.preprocess.is_enabled_partial_feasible_enumeration) {
            model.partial_feasible_enumerator().run(
                a_IS_ENABLED_PRINT, IS_ENABLED_PARALLEL, NUMBER_OF_THREADS);
        }

        /**
         * Setup the neighborhood generators.
         */
        this->setup_neighborhood(a_OPTION, a_IS_ENABLED_PRINT);

        /**
         * Verify and correct the initial values.
         */
        model.verifier().verify_and_correct(
            a_OPTION.preprocess.is_enabled_initial_value_correction,
            a_IS_ENABLED_PRINT);

        /**
         * Set up the fixed sensitivities.
         */
        this->setup_fixed_sensitivities(a_IS_ENABLED_PRINT, IS_ENABLED_PARALLEL,
                                        NUMBER_OF_THREADS);

        /**
         * Set up the pointers to mutable variable with positive and negative
         * coefficients for efficient improvability screening.
         */
        this->setup_positive_and_negative_coefficient_mutable_variable_ptrs(
            IS_ENABLED_PARALLEL, NUMBER_OF_THREADS);

        /**
         * Set up the indices of related constraints for selection variables.
         */
        this->setup_variable_related_selection_constraint_ptr_index();

        /**
         * Set up pure slack variables.
         */
        this->setup_pure_slack_variables(a_IS_ENABLED_PRINT);

        /**
         * Set up the binary nature of variables.
         */
        this->setup_is_all_binary_variables();

        /**
         * Set up the integrity of constraints.
         */
        this->setup_is_all_integer_coefficients();

        /**
         * Set up the monotonicity of constraints.
         */
        this->setup_is_monotone();

        /**
         * Store the global penalty coefficient for evaluation.
         */
        model.set_global_penalty_coefficient(
            a_OPTION.penalty.initial_penalty_coefficient);

        /**
         * Modify the global penalty coefficient.
         */
        if (model.m_is_all_integer_coefficients &&
            a_OPTION.penalty.is_enabled_shrink_penalty_coefficient) {
            this->shrink_global_penalty_coefficient(a_IS_ENABLED_PRINT);
        }

        for (auto &&proxy : model.constraint_proxies()) {
            for (auto &&constraint : proxy.flat_indexed_constraints()) {
                constraint.global_penalty_coefficient() =
                    model.global_penalty_coefficient();
            }
        }

        /**
         * Finalize name maps.
         */
        model.reference().update_variable_name_map();
        model.reference().update_contraint_name_map();

        model.problem_size_reducer_basic().set_is_preprocess(false);
    }

    /*************************************************************************/
    inline void update_derived_components(
        const bool a_IS_ENABLED_UPDATE_NAME_MAP = true,
        const bool a_IS_ENABLED_PARALLEL        = false,
        const int  a_NUMBER_OF_THREADS          = 1) {
        auto &model = *m_model_ptr;
        for (auto &&proxy : model.constraint_proxies()) {
            const int SIZE = proxy.number_of_elements();
#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
            for (int i = 0; i < SIZE; i++) {
                proxy.flat_indexed_constraints()[i].update_structure();
                proxy.flat_indexed_constraints()[i].update_constraint_type();
            }
        }
        model.reference().update_variable_reference();
        model.reference().update_constraint_reference();
        if (a_IS_ENABLED_UPDATE_NAME_MAP) {
            model.reference().update_variable_name_map();
            model.reference().update_contraint_name_map();
        }

        this->setup_constraint_compacts();
        this->setup_variable_objective_sensitivities();
        this->setup_variable_constraint_sensitivities();
        this->setup_variable_related_constraint_ptrs();
        this->setup_variable_constraint_sensitivities_compact();
    }

    /*************************************************************************/
    inline void setup_unique_names(void) {
        auto &model = *m_model_ptr;

        const int VARIABLE_PROXIES_SIZE   = model.variable_proxies().size();
        const int EXPRESSION_PROXIES_SIZE = model.expression_proxies().size();
        const int CONSTRAINT_PROXIES_SIZE = model.constraint_proxies().size();

        for (int i = 0; i < VARIABLE_PROXIES_SIZE; i++) {
            const int NUMBER_OF_ELEMENTS =
                model.variable_proxies()[i].number_of_elements();
            for (int j = 0; j < NUMBER_OF_ELEMENTS; j++) {
                auto &variable =
                    model.variable_proxies()[i].flat_indexed_variables(j);

                if (variable.name() == "") {
                    variable.set_name(
                        model.variable_names()[i] +
                        model.variable_proxies()[i].indices_label(j));
                }
            }
        }

        /// Expression
        for (int i = 0; i < EXPRESSION_PROXIES_SIZE; i++) {
            const int NUMBER_OF_ELEMENTS =
                model.expression_proxies()[i].number_of_elements();
            for (int j = 0; j < NUMBER_OF_ELEMENTS; j++) {
                auto &expression =
                    model.expression_proxies()[i].flat_indexed_expressions(j);

                if (expression.name() == "") {
                    expression.set_name(
                        model.expression_names()[i] +
                        model.expression_proxies()[i].indices_label(j));
                }
            }
        }

        /// Constraint
        for (int i = 0; i < CONSTRAINT_PROXIES_SIZE; i++) {
            const int NUMBER_OF_ELEMENTS =
                model.constraint_proxies()[i].number_of_elements();
            for (int j = 0; j < NUMBER_OF_ELEMENTS; j++) {
                auto &constraint =
                    model.constraint_proxies()[i].flat_indexed_constraints(j);

                if (constraint.name() == "") {
                    constraint.set_name(
                        model.constraint_names()[i] +
                        model.constraint_proxies()[i].indices_label(j));
                }
            }
        }
    }

    /*************************************************************************/
    inline void setup_pure_slack_variables(const bool a_IS_ENABLED_PRINT) {
        auto &model = *m_model_ptr;
        model.pure_slack_variables() =
            model.pure_slack_variable_extractor().extract(a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void setup_is_all_binary_variables(void) {
        auto &model = *m_model_ptr;
        model.m_is_all_binary_variables =
            model.inspector().compute_is_all_binary_variables();
        model.m_is_all_binary_or_pure_slack_variables =
            model.inspector().compute_is_all_binary_or_pure_slack_variables();
    }

    /*************************************************************************/
    inline void setup_is_all_integer_coefficients(void) {
        auto &model = *m_model_ptr;
        model.m_is_all_integer_coefficients =
            model.inspector().compute_is_all_integer_coefficients();
    }

    /*************************************************************************/
    inline void setup_is_monotone(void) {
        auto &model         = *m_model_ptr;
        model.m_is_monotone = model.inspector().compute_is_monotone();
    }

    /*************************************************************************/
    inline void setup_constraint_compacts(void) {
        auto &model                 = *m_model_ptr;
        int   number_of_constraints = 0;

        for (auto &&proxy : model.constraint_proxies()) {
            number_of_constraints += proxy.number_of_elements();
        }

        model.m_constraint_compacts.resize(number_of_constraints);
        int count = 0;

        for (auto &&proxy : model.constraint_proxies()) {
            for (auto &&constraint : proxy.flat_indexed_constraints()) {
                constraint.set_compact_ptr(
                    &model.m_constraint_compacts[count++]);
            }
        }
    }

    /*************************************************************************/
    inline void setup_variable_objective_sensitivities(void) {
        auto &model = *m_model_ptr;

        for (auto &&proxy : model.variable_proxies()) {
            for (auto &&variable : proxy.flat_indexed_variables()) {
                variable.set_objective_sensitivity(0);
            }
        }

        for (auto &&sensitivity :
             model.objective().expression().sensitivities()) {
            sensitivity.first->set_objective_sensitivity(sensitivity.second);
        }
    }

    /*************************************************************************/
    inline void setup_variable_constraint_sensitivities(void) {
        auto &model = *m_model_ptr;

        for (auto &&proxy : model.variable_proxies()) {
            for (auto &&variable : proxy.flat_indexed_variables()) {
                variable.reset_constraint_sensitivities();
            }
        }
        std::vector<model_component::Constraint<T_Variable, T_Expression> *>
            constraint_ptrs;
        int number_of_constraints = 0;
        for (auto &&proxy : model.constraint_proxies()) {
            number_of_constraints += proxy.number_of_elements();
        }
        constraint_ptrs.reserve(number_of_constraints);
        for (auto &&proxy : model.constraint_proxies()) {
            for (auto &&constraint : proxy.flat_indexed_constraints()) {
                constraint_ptrs.push_back(&constraint);
            }
        }
        std::stable_sort(constraint_ptrs.begin(), constraint_ptrs.end(),
                         [](const auto &a_FIRST, const auto &a_SECOND) {
                             return a_FIRST->name() < a_SECOND->name();
                         });

        for (auto &&constraint_ptr : constraint_ptrs) {
            for (auto &&sensitivity :
                 constraint_ptr->expression().sensitivities()) {
                sensitivity.first->register_constraint_sensitivity(
                    constraint_ptr, sensitivity.second);
            }
        }
    }

    /*************************************************************************/
    inline void setup_variable_related_constraint_ptrs(void) {
        auto &model = *m_model_ptr;

        for (auto &&proxy : model.variable_proxies()) {
            for (auto &&variable : proxy.flat_indexed_variables()) {
                variable.setup_related_constraint_ptrs();
            }
        }
    }

    /*************************************************************************/
    inline void setup_variable_constraint_sensitivities_compact(void) {
        auto &model = *m_model_ptr;
        for (auto &&proxy : model.variable_proxies()) {
            for (auto &&variable : proxy.flat_indexed_variables()) {
                variable.setup_constraint_sensitivities_compact();
            }
        }
    }

    /*************************************************************************/
    inline void setup_variable_related_selection_constraint_ptr_index(void) {
        auto &model = *m_model_ptr;

        const auto &REFERENCE     = model.reference();
        const auto &VARIABLE_TYPE = REFERENCE.variable_type;

        for (auto &&variable_ptr : VARIABLE_TYPE.selection_variable_ptrs) {
            variable_ptr->setup_related_selection_constraint_ptr_index();
        }
    }

    /*************************************************************************/
    inline void setup_neighborhood(const option::Option &a_OPTION,
                                   const bool            a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Detecting the neighborhood structure...",
                               a_IS_ENABLED_PRINT);
        auto &model = *m_model_ptr;
        model.neighborhood().setup(m_model_ptr, a_OPTION);

        utility::print_message("Done.", a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void setup_fixed_sensitivities(
        const bool a_IS_ENABLED_PRINT, const bool a_IS_ENABLED_PARALLEL = false,
        const int a_NUMBER_OF_THREADS = 1) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Creating the sensitivity matrix...",
                               a_IS_ENABLED_PRINT);

        auto &model = *m_model_ptr;
        for (auto &&proxy : model.expression_proxies()) {
            const int SIZE = proxy.number_of_elements();
#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
            for (int i = 0; i < SIZE; i++) {
                proxy.flat_indexed_expressions()[i].setup_fixed_sensitivities();
            }
        }

        for (auto &&proxy : model.constraint_proxies()) {
            const int SIZE = proxy.number_of_elements();
#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
            for (int i = 0; i < SIZE; i++) {
                proxy.flat_indexed_constraints()[i]
                    .expression()
                    .setup_fixed_sensitivities();
            }
        }
        model.objective().expression().setup_fixed_sensitivities();

        /**
         * The fixed sensitivities for the constraints and the objective are
         * build in their own setup() methods.
         */
        utility::print_message("Done.", a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void setup_positive_and_negative_coefficient_mutable_variable_ptrs(
        const bool a_IS_ENABLED_PARALLEL = false,
        const int  a_NUMBER_OF_THREADS   = 1) {
        auto &model = *m_model_ptr;
        for (auto &&proxy : model.expression_proxies()) {
            const int SIZE = proxy.number_of_elements();
#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
            for (int i = 0; i < SIZE; i++) {
                proxy.flat_indexed_expressions()[i]
                    .setup_positive_and_negative_coefficient_mutable_variable_ptrs();
            }
        }

        for (auto &&proxy : model.constraint_proxies()) {
            const int SIZE = proxy.number_of_elements();
#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
            for (int i = 0; i < SIZE; i++) {
                proxy.flat_indexed_constraints()[i]
                    .expression()
                    .setup_positive_and_negative_coefficient_mutable_variable_ptrs();
            }
        }
        model.objective()
            .expression()
            .setup_positive_and_negative_coefficient_mutable_variable_ptrs();
    }

    /*************************************************************************/
    inline void shrink_global_penalty_coefficient(
        const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Modifying the global penalty coefficient...",
                               a_IS_ENABLED_PRINT);

        auto      &model    = *m_model_ptr;
        const auto ORIGINAL = model.global_penalty_coefficient();
        const auto MODIFIED = model.objective().expression().range() + 1.0;

        if (MODIFIED < ORIGINAL) {
            model.set_global_penalty_coefficient(MODIFIED);
            utility::print_message(
                "The global penalty coefficient is modified from " +
                    utility::to_string(ORIGINAL, "%.2e") + " to " +
                    utility::to_string(MODIFIED, "%.2e") + ".",
                a_IS_ENABLED_PRINT);
        } else {
            utility::print_message(
                "The global penalty coefficient remains at the original "
                "value.",
                a_IS_ENABLED_PRINT);
        }

        utility::print_message("Done.", a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void setup_selections(
        const std::vector<model_component::Selection<T_Variable, T_Expression>>
            &a_SELECTIONS) {
        auto &model        = *m_model_ptr;
        model.m_selections = a_SELECTIONS;

        /**
         * Register the selection object to the variables which is covered by
         * the corresponding selection constraint, and categorize the variable
         * into "Selection".
         */
        for (auto &&selection : model.m_selections) {
            for (auto &&variable_ptr : selection.variable_ptrs) {
                variable_ptr->set_selection_ptr(&selection);
            }
            selection.constraint_ptr->set_is_selection(true);
        }
    }

    /*************************************************************************/
    inline void setup_user_defined_selection_constraints(
        const std::unordered_set<std::string> &a_CONSTRAINT_NAMES) {
        auto &model = *m_model_ptr;

        for (auto &&proxy : model.constraint_proxies()) {
            for (auto &&constraint : proxy.flat_indexed_constraints()) {
                if (a_CONSTRAINT_NAMES.find(constraint.name()) !=
                    a_CONSTRAINT_NAMES.end()) {
                    constraint.set_is_user_defined_selection(true);
                }
            }
        }
    }

    /*************************************************************************/
    inline void setup_flippable_variable_ptr_pairs(
        const std::vector<std::pair<std::string, std::string>>
            &a_VARIABLE_NAME_PAIRS) {
        auto &model = *m_model_ptr;

        std::unordered_map<
            std::string, model_component::Variable<T_Variable, T_Expression> *>
            variable_ptrs;

        for (auto &&proxy : model.variable_proxies()) {
            for (auto &&variable : proxy.flat_indexed_variables()) {
                variable_ptrs[variable.name()] = &variable;
            }
        }

        std::vector<
            std::pair<model_component::Variable<T_Variable, T_Expression> *,
                      model_component::Variable<T_Variable, T_Expression> *>>
            flippable_variable_ptr_pairs;

        for (const auto &pair : a_VARIABLE_NAME_PAIRS) {
            if (variable_ptrs.find(pair.first) != variable_ptrs.end() &&
                variable_ptrs.find(pair.second) != variable_ptrs.end()) {
                flippable_variable_ptr_pairs.emplace_back(
                    variable_ptrs[pair.first],  //
                    variable_ptrs[pair.second]);
            }
        }

        model.m_flippable_variable_ptr_pairs = flippable_variable_ptr_pairs;
    }
};
}  // namespace printemps::model_handler
#endif
/*****************************************************************************/
// END
/*****************************************************************************/