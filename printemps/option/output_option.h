/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_OUTPUT_OPTION_H__
#define PRINTEMPS_OPTION_OUTPUT_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct OutputOption {
    static constexpr verbose::Verbose DEFAULT_VERBOSE = verbose::Minimal;
    static constexpr bool             DEFAULT_IS_ENABLED_WRITE_TREND  = false;
    static constexpr bool DEFAULT_IS_ENABLED_STORE_FEASIBLE_SOLUTIONS = false;
    static constexpr int  DEFAULT_FEASIBLE_SOLUTIONS_CAPACITY         = 1000;

    static constexpr bool  //
        DEFAULT_IS_ENABLED_PRINT_SEARCH_BEHAVIOR_SUMMARY = true;

    static constexpr bool  //
        DEFAULT_IS_ENABLED_PRINT_TREE_SUMMARY = true;

    static constexpr bool  //
        DEFAULT_IS_ENABLED_PRINT_THREAD_COUNT_OPTIMIZER_SUMMARY = true;

    static constexpr bool  //
        DEFAULT_IS_ENABLED_PRINT_VARIABLE_UPDATE_SUMMARY = true;

    static constexpr bool  //
        DEFAULT_IS_ENABLED_PRINT_CONSTRAINT_VIOLATION_SUMMARY = true;

    static constexpr bool  //
        DEFAULT_IS_ENABLED_PRINT_VIOLATION_AND_PENALTY_SUMMARY = true;

    static constexpr bool  //
        DEFAULT_IS_ENABLED_PRINT_TABU_SEARCH_PARAMETER = true;

    verbose::Verbose verbose;
    bool             is_enabled_write_trend;
    bool             is_enabled_store_feasible_solutions;

    utility::ConstrainedValue<int> feasible_solutions_capacity =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_FEASIBLE_SOLUTIONS_CAPACITY)
            .prefix("output")
            .name("feasible_solutions_capacity")
            .build();

    bool is_enabled_print_search_behavior_summary;
    bool is_enabled_print_tree_summary;
    bool is_enabled_print_thread_count_optimizer_summary;
    bool is_enabled_print_variable_update_summary;
    bool is_enabled_print_constraint_violation_summary;
    bool is_enabled_print_violation_and_penalty_summary;
    bool is_enabled_print_tabu_search_parameter;

    /*************************************************************************/
    OutputOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    OutputOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->verbose                = DEFAULT_VERBOSE;
        this->is_enabled_write_trend = DEFAULT_IS_ENABLED_WRITE_TREND;
        this->is_enabled_store_feasible_solutions =
            DEFAULT_IS_ENABLED_STORE_FEASIBLE_SOLUTIONS;
        this->feasible_solutions_capacity.reset();

        this->is_enabled_print_search_behavior_summary =  //

            DEFAULT_IS_ENABLED_PRINT_SEARCH_BEHAVIOR_SUMMARY;

        this->is_enabled_print_tree_summary =  //
            DEFAULT_IS_ENABLED_PRINT_TREE_SUMMARY;

        this->is_enabled_print_thread_count_optimizer_summary =

            DEFAULT_IS_ENABLED_PRINT_THREAD_COUNT_OPTIMIZER_SUMMARY;

        this->is_enabled_print_variable_update_summary =  //

            DEFAULT_IS_ENABLED_PRINT_VARIABLE_UPDATE_SUMMARY;

        this->is_enabled_print_constraint_violation_summary =

            DEFAULT_IS_ENABLED_PRINT_CONSTRAINT_VIOLATION_SUMMARY;

        this->is_enabled_print_violation_and_penalty_summary =

            DEFAULT_IS_ENABLED_PRINT_VIOLATION_AND_PENALTY_SUMMARY;

        this->is_enabled_print_tabu_search_parameter =
            DEFAULT_IS_ENABLED_PRINT_TABU_SEARCH_PARAMETER;
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "output.verbose: " +  //
                verbose::VerboseInverseMap.at(this->verbose),
            true);

        utility::print_with_label(  //
            " -- ",
            "output.is_enabled_write_trend: " +  //
                utility::to_true_or_false(       //
                    this->is_enabled_write_trend),
            true);

        utility::print_with_label(  //
            " -- ",
            "output.is_enabled_store_feasible_solutions: " +  //
                utility::to_true_or_false(                    //
                    this->is_enabled_store_feasible_solutions),
            true);

        utility::print_with_label(  //
            " -- ",
            this->feasible_solutions_capacity.full_name() + ": " +  //
                utility::to_string(                                 //
                    this->feasible_solutions_capacity.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "output.is_enabled_print_search_behavior_summary: " +  //
                utility::to_true_or_false(                         //
                    this->is_enabled_print_search_behavior_summary),
            true);

        utility::print_with_label(  //
            " -- ",
            "output.is_enabled_print_tree_summary: " +  //
                utility::to_true_or_false(              //
                    this->is_enabled_print_tree_summary),
            true);

        utility::print_with_label(  //
            " -- ",
            "output.is_enabled_print_thread_count_optimizer_summary: " +  //
                utility::to_true_or_false(                                //
                    this->is_enabled_print_thread_count_optimizer_summary),
            true);

        utility::print_with_label(  //
            " -- ",
            "output.is_enabled_print_variable_update_summary: " +  //
                utility::to_true_or_false(                         //
                    this->is_enabled_print_variable_update_summary),
            true);

        utility::print_with_label(  //
            " -- ",
            "output.is_enabled_print_constraint_violation_summary: " +  //
                utility::to_true_or_false(                              //
                    this->is_enabled_print_constraint_violation_summary),
            true);

        utility::print_with_label(  //
            " -- ",
            "output.is_enabled_print_violation_and_penalty_summary: " +  //
                utility::to_true_or_false(                               //
                    this->is_enabled_print_violation_and_penalty_summary),
            true);

        utility::print_with_label(  //
            " -- ",
            "output.is_enabled_print_tabu_search_parameter: " +  //
                utility::to_true_or_false(                       //
                    this->is_enabled_print_tabu_search_parameter),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject& a_OBJECT) {
        this->initialize();

        read_json(           //
            &this->verbose,  //
            "verbose", a_OBJECT);

        read_json(                          //
            &this->is_enabled_write_trend,  //
            "is_enabled_write_trend", a_OBJECT);

        read_json(                                       //
            &this->is_enabled_store_feasible_solutions,  //
            "is_enabled_store_feasible_solutions", a_OBJECT);

        read_json(&this->feasible_solutions_capacity, a_OBJECT);

        read_json(                                            //
            &this->is_enabled_print_search_behavior_summary,  //
            "is_enabled_print_search_behavior_summary", a_OBJECT);

        read_json(                                 //
            &this->is_enabled_print_tree_summary,  //
            "is_enabled_print_tree_summary", a_OBJECT);

        read_json(                                                   //
            &this->is_enabled_print_thread_count_optimizer_summary,  //
            "is_enabled_print_thread_count_optimizer_summary", a_OBJECT);

        read_json(                                            //
            &this->is_enabled_print_variable_update_summary,  //
            "is_enabled_print_variable_update_summary", a_OBJECT);

        read_json(                                                 //
            &this->is_enabled_print_constraint_violation_summary,  //
            "is_enabled_print_constraint_violation_summary", a_OBJECT);

        read_json(                                                  //
            &this->is_enabled_print_violation_and_penalty_summary,  //
            "is_enabled_print_violation_and_penalty_summary", a_OBJECT);

        read_json(                                          //
            &this->is_enabled_print_tabu_search_parameter,  //
            "is_enabled_print_tabu_search_parameter", a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(  //
            "verbose",        //
            verbose::VerboseInverseMap.at(this->verbose));

        object.emplace_back(           //
            "is_enabled_write_trend",  //
            this->is_enabled_write_trend);

        object.emplace_back(                        //
            "is_enabled_store_feasible_solutions",  //
            this->is_enabled_store_feasible_solutions);

        object.emplace_back(                           //
            this->feasible_solutions_capacity.name(),  //
            this->feasible_solutions_capacity.value());

        object.emplace_back(                             //
            "is_enabled_print_search_behavior_summary",  //
            this->is_enabled_print_search_behavior_summary);

        object.emplace_back(                  //
            "is_enabled_print_tree_summary",  //
            this->is_enabled_print_tree_summary);

        object.emplace_back(                                    //
            "is_enabled_print_thread_count_optimizer_summary",  //
            this->is_enabled_print_thread_count_optimizer_summary);

        object.emplace_back(                             //
            "is_enabled_print_variable_update_summary",  //
            this->is_enabled_print_variable_update_summary);

        object.emplace_back(                                  //
            "is_enabled_print_constraint_violation_summary",  //
            this->is_enabled_print_constraint_violation_summary);

        object.emplace_back(                                   //
            "is_enabled_print_violation_and_penalty_summary",  //
            this->is_enabled_print_violation_and_penalty_summary);

        object.emplace_back(                           //
            "is_enabled_print_tabu_search_parameter",  //
            this->is_enabled_print_tabu_search_parameter);

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
