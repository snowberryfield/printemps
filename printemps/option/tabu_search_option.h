/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_TABU_SEARCH_OPTION_H__
#define PRINTEMPS_OPTION_TABU_SEARCH_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct TabuSearchOption {
    static constexpr bool   DEFAULT_IS_ENABLED                          = true;
    static constexpr int    DEFAULT_OUTER_ITERATION_MAX                 = 100;
    static constexpr int    DEFAULT_INNER_ITERATION_MAX                 = 200;
    static constexpr double DEFAULT_OUTER_TIME_MAX                      = -1.0;
    static constexpr double DEFAULT_INNER_TIME_MAX                      = 120.0;
    static constexpr int    DEFAULT_LOG_INTERVAL                        = 10;
    static constexpr int    DEFAULT_INITIAL_TABU_TENURE                 = 10;
    static constexpr double DEFAULT_TABU_TENURE_RANDOMIZE_RATE          = 0.3;
    static constexpr double DEFAULT_INITIAL_MODIFICATION_FIXED_RATE     = 0.5;
    static constexpr double DEFAULT_INITIAL_MODIFICATION_RANDOMIZE_RATE = 0.5;
    static constexpr tabu_mode::TabuMode DEFAULT_TABU_MODE = tabu_mode::All;
    static constexpr tabu_search_restart_mode::TabuSearchRestartMode
        DEFAULT_RESTART_MODE =
            tabu_search_restart_mode::TabuSearchRestartMode::Smart;
    static constexpr double DEFAULT_MOVE_PRESERVE_RATE             = 1.0;
    static constexpr double DEFAULT_FREQUENCY_PENALTY_COEFFICIENT  = 1E-4;
    static constexpr double DEFAULT_LAGRANGIAN_PENALTY_COEFFICIENT = 1.0;
    static constexpr double DEFAULT_PRUNING_RATE_THRESHOLD         = 1.0;

    static constexpr bool DEFAULT_IS_ENABLED_SHUFFLE      = true;
    static constexpr bool DEFAULT_IS_ENABLED_MOVE_CURTAIL = false;
    static constexpr bool DEFAULT_IS_ENABLED_AUTOMATIC_TABU_TENURE_ADJUSTMENT =
        true;
    static constexpr bool DEFAULT_IS_ENABLED_AUTOMATIC_ITERATION_ADJUSTMENT =
        true;
    static constexpr bool DEFAULT_IS_ENABLED_INITIAL_MODIFICATION = true;

    static constexpr int    DEFAULT_INTENSITY_INCREASE_COUNT_THRESHOLD = 10;
    static constexpr int    DEFAULT_INTENSITY_DECREASE_COUNT_THRESHOLD = 10;
    static constexpr double DEFAULT_ITERATION_INCREASE_RATE            = 1.5;
    static constexpr bool   DEFAULT_IS_ENABLED_IGNORE_TABU_IF_GLOBAL_INCUMBENT =
        true;
    static constexpr int DEFAULT_NUMBER_OF_INITIAL_MODIFICATION = 0;

    bool is_enabled;

    utility::ConstrainedValue<int> outer_iteration_max =
        utility::ConstrainedValue<int>::Builder(DEFAULT_OUTER_ITERATION_MAX)
            .prefix("tabu_search")
            .name("outer_iteration_max")
            .build();

    utility::ConstrainedValue<int> inner_iteration_max =
        utility::ConstrainedValue<int>::Builder(DEFAULT_INNER_ITERATION_MAX)
            .prefix("tabu_search")
            .name("inner_iteration_max")
            .lower_bound(0, true)
            .build();

    utility::ConstrainedValue<double> outer_time_max =
        utility::ConstrainedValue<double>::Builder(DEFAULT_OUTER_TIME_MAX)
            .prefix("tabu_search")
            .name("outer_time_max")
            .build();

    utility::ConstrainedValue<double> inner_time_max =
        utility::ConstrainedValue<double>::Builder(DEFAULT_INNER_TIME_MAX)
            .prefix("tabu_search")
            .name("inner_time_max")
            .build();

    utility::ConstrainedValue<int> log_interval =
        utility::ConstrainedValue<int>::Builder(DEFAULT_LOG_INTERVAL)
            .prefix("tabu_search")
            .name("log_interval")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<int> initial_tabu_tenure =
        utility::ConstrainedValue<int>::Builder(DEFAULT_INITIAL_TABU_TENURE)
            .prefix("tabu_search")
            .name("initial_tabu_tenure")
            .lower_bound(0, true)
            .build();

    utility::ConstrainedValue<double> tabu_tenure_randomize_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_TABU_TENURE_RANDOMIZE_RATE)
            .prefix("tabu_search")
            .name("tabu_tenure_randomize_rate")
            .bounds(0.0, 1.0, true, true)
            .build();

    utility::ConstrainedValue<double> initial_modification_fixed_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_INITIAL_MODIFICATION_FIXED_RATE)
            .prefix("tabu_search")
            .name("initial_modification_fixed_rate")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<double> initial_modification_randomize_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_INITIAL_MODIFICATION_RANDOMIZE_RATE)
            .prefix("tabu_search")
            .name("initial_modification_randomize_rate")
            .bounds(0.0, 1.0, true, true)
            .build();

    tabu_mode::TabuMode                             tabu_mode;
    tabu_search_restart_mode::TabuSearchRestartMode restart_mode;

    utility::ConstrainedValue<double> move_preserve_rate =
        utility::ConstrainedValue<double>::Builder(DEFAULT_MOVE_PRESERVE_RATE)
            .prefix("tabu_search")
            .name("move_preserve_rate")
            .bounds(0.0, 1.0, false, true)
            .build();

    utility::ConstrainedValue<double> frequency_penalty_coefficient =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_FREQUENCY_PENALTY_COEFFICIENT)
            .prefix("tabu_search")
            .name("frequency_penalty_coefficient")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<double> lagrangian_penalty_coefficient =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_LAGRANGIAN_PENALTY_COEFFICIENT)
            .prefix("tabu_search")
            .name("lagrangian_penalty_coefficient")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<double> pruning_rate_threshold =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_PRUNING_RATE_THRESHOLD)
            .prefix("tabu_search")
            .name("pruning_rate_threshold")
            .bounds(0.0, 1.0, true, true)
            .build();

    bool is_enabled_shuffle;
    bool is_enabled_move_curtail;
    bool is_enabled_automatic_tabu_tenure_adjustment;
    bool is_enabled_automatic_iteration_adjustment;
    bool is_enabled_initial_modification;

    utility::ConstrainedValue<int> intensity_increase_count_threshold =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_INTENSITY_INCREASE_COUNT_THRESHOLD)
            .prefix("tabu_search")
            .name("intensity_increase_count_threshold")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<int> intensity_decrease_count_threshold =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_INTENSITY_DECREASE_COUNT_THRESHOLD)
            .prefix("tabu_search")
            .name("intensity_decrease_count_threshold")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<double> iteration_increase_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_ITERATION_INCREASE_RATE)
            .prefix("tabu_search")
            .name("iteration_increase_rate")
            .lower_bound(1.0, true)
            .build();

    bool is_enabled_ignore_tabu_if_global_incumbent;

    utility::ConstrainedValue<int> number_of_initial_modification =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_NUMBER_OF_INITIAL_MODIFICATION)
            .prefix("tabu_search")
            .name("number_of_initial_modification")
            .lower_bound(0, true)
            .build();

    /*************************************************************************/
    TabuSearchOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    TabuSearchOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled = DEFAULT_IS_ENABLED;
        this->outer_iteration_max.reset();
        this->inner_iteration_max.reset();
        this->outer_time_max.reset();
        this->inner_time_max.reset();
        this->log_interval.reset();
        this->initial_tabu_tenure.reset();
        this->tabu_tenure_randomize_rate.reset();
        this->initial_modification_fixed_rate.reset();
        this->initial_modification_randomize_rate.reset();
        this->tabu_mode    = DEFAULT_TABU_MODE;
        this->restart_mode = DEFAULT_RESTART_MODE;
        this->move_preserve_rate.reset();
        this->frequency_penalty_coefficient.reset();
        this->lagrangian_penalty_coefficient.reset();
        this->pruning_rate_threshold.reset();
        this->is_enabled_shuffle      = DEFAULT_IS_ENABLED_SHUFFLE;
        this->is_enabled_move_curtail = DEFAULT_IS_ENABLED_MOVE_CURTAIL;
        this->is_enabled_automatic_tabu_tenure_adjustment =
            DEFAULT_IS_ENABLED_AUTOMATIC_TABU_TENURE_ADJUSTMENT;
        this->is_enabled_automatic_iteration_adjustment =
            DEFAULT_IS_ENABLED_AUTOMATIC_ITERATION_ADJUSTMENT;
        this->is_enabled_initial_modification =
            DEFAULT_IS_ENABLED_INITIAL_MODIFICATION;
        this->intensity_increase_count_threshold.reset();
        this->intensity_decrease_count_threshold.reset();
        this->iteration_increase_rate.reset();
        this->is_enabled_ignore_tabu_if_global_incumbent =
            DEFAULT_IS_ENABLED_IGNORE_TABU_IF_GLOBAL_INCUMBENT;
        this->number_of_initial_modification.reset();
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "tabu_search.is_enabled: " +    //
                utility::to_true_or_false(  //
                    this->is_enabled),
            true);

        utility::print_with_label(  //
            " -- ",
            this->outer_iteration_max.full_name() + ": " +  //
                utility::to_string(                         //
                    this->outer_iteration_max.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->inner_iteration_max.full_name() + ": " +  //
                utility::to_string(                         //
                    this->inner_iteration_max.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->outer_time_max.full_name() + ": " +  //
                utility::to_string(                    //
                    this->outer_time_max.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->inner_time_max.full_name() + ": " +  //
                utility::to_string(                    //
                    this->inner_time_max.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->log_interval.full_name() + ": " +  //
                utility::to_string(                  //
                    this->log_interval.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->initial_tabu_tenure.full_name() + ": " +  //
                utility::to_string(                         //
                    this->initial_tabu_tenure.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->tabu_tenure_randomize_rate.full_name() + ": " +  //
                utility::to_string(                                //
                    this->tabu_tenure_randomize_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->initial_modification_fixed_rate.full_name() + ": " +  //
                utility::to_string(                                     //
                    this->initial_modification_fixed_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->initial_modification_randomize_rate.full_name() + ": " +  //
                utility::to_string(                                         //
                    this->initial_modification_randomize_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.tabu_mode: " +  //
                tabu_mode::TabuModeInverseMap.at(this->tabu_mode),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.restart_mode: " +  //
                tabu_search_restart_mode::TabuSearchRestartModeInverseMap.at(
                    this->restart_mode),
            true);

        utility::print_with_label(  //
            " -- ",
            this->move_preserve_rate.full_name() + ": " +  //
                utility::to_string(                        //
                    this->move_preserve_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->frequency_penalty_coefficient.full_name() + ": " +  //
                utility::to_string(                                   //
                    this->frequency_penalty_coefficient.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->lagrangian_penalty_coefficient.full_name() + ": " +  //
                utility::to_string(                                    //
                    this->lagrangian_penalty_coefficient.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->pruning_rate_threshold.full_name() + ": " +  //
                utility::to_string(                            //
                    this->pruning_rate_threshold.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.is_enabled_shuffle: " +  //
                utility::to_true_or_false(        //
                    this->is_enabled_shuffle),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.is_enabled_move_curtail: " +  //
                utility::to_true_or_false(             //
                    this->is_enabled_move_curtail),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.is_enabled_automatic_tabu_tenure_adjustment: " +  //
                utility::to_true_or_false(                                 //
                    this->is_enabled_automatic_tabu_tenure_adjustment),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.is_enabled_automatic_iteration_adjustment: " +  //
                utility::to_true_or_false(                               //
                    this->is_enabled_automatic_iteration_adjustment),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.is_enabled_initial_modification: " +  //
                utility::to_true_or_false(                     //
                    this->is_enabled_initial_modification),
            true);

        utility::print_with_label(  //
            " -- ",
            this->intensity_increase_count_threshold.full_name() + ": " +  //
                utility::to_string(                                        //
                    this->intensity_increase_count_threshold.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->intensity_decrease_count_threshold.full_name() + ": " +  //
                utility::to_string(                                        //
                    this->intensity_decrease_count_threshold.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->iteration_increase_rate.full_name() + ": " +  //
                utility::to_string(                             //
                    this->iteration_increase_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.is_enabled_ignore_tabu_if_global_incumbent: " +  //
                utility::to_true_or_false(                                //
                    this->is_enabled_ignore_tabu_if_global_incumbent),
            true);

        utility::print_with_label(  //
            " -- ",
            this->number_of_initial_modification.full_name() + ": " +  //
                utility::to_string(                                    //
                    this->number_of_initial_modification.value(), "%d"),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject& a_OBJECT) {
        this->initialize();

        read_json(              //
            &this->is_enabled,  //
            "is_enabled", a_OBJECT);

        read_json(&this->outer_iteration_max, a_OBJECT);
        read_json(&this->inner_iteration_max, a_OBJECT);
        read_json(&this->outer_time_max, a_OBJECT);
        read_json(&this->inner_time_max, a_OBJECT);
        read_json(&this->log_interval, a_OBJECT);
        read_json(&this->initial_tabu_tenure, a_OBJECT);
        read_json(&this->tabu_tenure_randomize_rate, a_OBJECT);
        read_json(&this->initial_modification_fixed_rate, a_OBJECT);
        read_json(&this->initial_modification_randomize_rate, a_OBJECT);

        read_json(             //
            &this->tabu_mode,  //
            "tabu_mode", a_OBJECT);

        read_json(                //
            &this->restart_mode,  //
            "restart_mode", a_OBJECT);

        read_json(&this->move_preserve_rate, a_OBJECT);
        read_json(&this->frequency_penalty_coefficient, a_OBJECT);
        read_json(&this->lagrangian_penalty_coefficient, a_OBJECT);
        read_json(&this->pruning_rate_threshold, a_OBJECT);

        read_json(                      //
            &this->is_enabled_shuffle,  //
            "is_enabled_shuffle", a_OBJECT);

        read_json(                           //
            &this->is_enabled_move_curtail,  //
            "is_enabled_move_curtail", a_OBJECT);

        read_json(                                               //
            &this->is_enabled_automatic_tabu_tenure_adjustment,  //
            "is_enabled_automatic_tabu_tenure_adjustment", a_OBJECT);

        read_json(                                             //
            &this->is_enabled_automatic_iteration_adjustment,  //
            "is_enabled_automatic_iteration_adjustment", a_OBJECT);

        read_json(                                   //
            &this->is_enabled_initial_modification,  //
            "is_enabled_initial_modification", a_OBJECT);

        read_json(&this->intensity_increase_count_threshold, a_OBJECT);
        read_json(&this->intensity_decrease_count_threshold, a_OBJECT);
        read_json(&this->iteration_increase_rate, a_OBJECT);

        read_json(                                              //
            &this->is_enabled_ignore_tabu_if_global_incumbent,  //
            "is_enabled_ignore_tabu_if_global_incumbent", a_OBJECT);

        read_json(&this->number_of_initial_modification, a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(  //
            "is_enabled",     //
            this->is_enabled);

        object.emplace_back(                   //
            this->outer_iteration_max.name(),  //
            this->outer_iteration_max.value());

        object.emplace_back(                   //
            this->inner_iteration_max.name(),  //
            this->inner_iteration_max.value());

        object.emplace_back(              //
            this->outer_time_max.name(),  //
            this->outer_time_max.value());

        object.emplace_back(              //
            this->inner_time_max.name(),  //
            this->inner_time_max.value());

        object.emplace_back(            //
            this->log_interval.name(),  //
            this->log_interval.value());

        object.emplace_back(                   //
            this->initial_tabu_tenure.name(),  //
            this->initial_tabu_tenure.value());

        object.emplace_back(                          //
            this->tabu_tenure_randomize_rate.name(),  //
            this->tabu_tenure_randomize_rate.value());

        object.emplace_back(                               //
            this->initial_modification_fixed_rate.name(),  //
            this->initial_modification_fixed_rate.value());

        object.emplace_back(                                   //
            this->initial_modification_randomize_rate.name(),  //
            this->initial_modification_randomize_rate.value());

        object.emplace_back(  //
            "tabu_mode",      //
            tabu_mode::TabuModeInverseMap.at(this->tabu_mode));

        object.emplace_back(  //
            "restart_mode",   //
            tabu_search_restart_mode::TabuSearchRestartModeInverseMap.at(
                this->restart_mode));

        object.emplace_back(                  //
            this->move_preserve_rate.name(),  //
            this->move_preserve_rate.value());

        object.emplace_back(                             //
            this->frequency_penalty_coefficient.name(),  //
            this->frequency_penalty_coefficient.value());

        object.emplace_back(                              //
            this->lagrangian_penalty_coefficient.name(),  //
            this->lagrangian_penalty_coefficient.value());

        object.emplace_back(                      //
            this->pruning_rate_threshold.name(),  //
            this->pruning_rate_threshold.value());

        object.emplace_back(       //
            "is_enabled_shuffle",  //
            this->is_enabled_shuffle);

        object.emplace_back(            //
            "is_enabled_move_curtail",  //
            this->is_enabled_move_curtail);

        object.emplace_back(                                //
            "is_enabled_automatic_tabu_tenure_adjustment",  //
            this->is_enabled_automatic_tabu_tenure_adjustment);

        object.emplace_back(                              //
            "is_enabled_automatic_iteration_adjustment",  //
            this->is_enabled_automatic_iteration_adjustment);

        object.emplace_back(                    //
            "is_enabled_initial_modification",  //
            this->is_enabled_initial_modification);

        object.emplace_back(                                  //
            this->intensity_increase_count_threshold.name(),  //
            this->intensity_increase_count_threshold.value());

        object.emplace_back(                                  //
            this->intensity_decrease_count_threshold.name(),  //
            this->intensity_decrease_count_threshold.value());

        object.emplace_back(                       //
            this->iteration_increase_rate.name(),  //
            this->iteration_increase_rate.value());

        object.emplace_back(                               //
            "is_enabled_ignore_tabu_if_global_incumbent",  //
            this->is_enabled_ignore_tabu_if_global_incumbent);

        object.emplace_back(                              //
            this->number_of_initial_modification.name(),  //
            this->number_of_initial_modification.value());

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
