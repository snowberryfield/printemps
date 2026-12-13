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
    bool                is_enabled;
    int                 outer_iteration_max;
    int                 inner_iteration_max;
    double              outer_time_max;
    double              inner_time_max;
    int                 log_interval;
    int                 initial_tabu_tenure;
    double              tabu_tenure_randomize_rate;
    double              initial_modification_fixed_rate;
    double              initial_modification_randomize_rate;
    tabu_mode::TabuMode tabu_mode;
    tabu_search_restart_mode::TabuSearchRestartMode restart_mode;
    double                                          move_preserve_rate;
    double frequency_penalty_coefficient;
    double lagrangian_penalty_coefficient;
    double pruning_rate_threshold;
    bool   is_enabled_shuffle;
    bool   is_enabled_move_curtail;
    bool   is_enabled_automatic_tabu_tenure_adjustment;
    bool   is_enabled_automatic_iteration_adjustment;
    bool   is_enabled_initial_modification;
    int    intensity_increase_count_threshold;
    int    intensity_decrease_count_threshold;
    double iteration_increase_rate;
    bool   is_enabled_ignore_tabu_if_global_incumbent;
    int    number_of_initial_modification;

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

    /*************************************************************************/
    TabuSearchOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    TabuSearchOption(const utility::json::JsonObject &a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    void initialize(void) {
        this->is_enabled                 = DEFAULT_IS_ENABLED;
        this->outer_iteration_max        = DEFAULT_OUTER_ITERATION_MAX;
        this->inner_iteration_max        = DEFAULT_INNER_ITERATION_MAX;
        this->outer_time_max             = DEFAULT_OUTER_TIME_MAX;
        this->inner_time_max             = DEFAULT_INNER_TIME_MAX;
        this->log_interval               = DEFAULT_LOG_INTERVAL;
        this->initial_tabu_tenure        = DEFAULT_INITIAL_TABU_TENURE;
        this->tabu_tenure_randomize_rate = DEFAULT_TABU_TENURE_RANDOMIZE_RATE;
        this->initial_modification_fixed_rate =
            DEFAULT_INITIAL_MODIFICATION_FIXED_RATE;
        this->initial_modification_randomize_rate =
            DEFAULT_INITIAL_MODIFICATION_RANDOMIZE_RATE;
        this->tabu_mode          = DEFAULT_TABU_MODE;
        this->restart_mode       = DEFAULT_RESTART_MODE;
        this->move_preserve_rate = DEFAULT_MOVE_PRESERVE_RATE;
        this->frequency_penalty_coefficient =
            DEFAULT_FREQUENCY_PENALTY_COEFFICIENT;
        this->lagrangian_penalty_coefficient =
            DEFAULT_LAGRANGIAN_PENALTY_COEFFICIENT;
        this->pruning_rate_threshold  = DEFAULT_PRUNING_RATE_THRESHOLD;
        this->is_enabled_shuffle      = DEFAULT_IS_ENABLED_SHUFFLE;
        this->is_enabled_move_curtail = DEFAULT_IS_ENABLED_MOVE_CURTAIL;
        this->is_enabled_automatic_tabu_tenure_adjustment =
            DEFAULT_IS_ENABLED_AUTOMATIC_TABU_TENURE_ADJUSTMENT;
        this->is_enabled_automatic_iteration_adjustment =
            DEFAULT_IS_ENABLED_AUTOMATIC_ITERATION_ADJUSTMENT;
        this->is_enabled_initial_modification =
            DEFAULT_IS_ENABLED_INITIAL_MODIFICATION;
        this->intensity_increase_count_threshold =
            DEFAULT_INTENSITY_INCREASE_COUNT_THRESHOLD;
        this->intensity_decrease_count_threshold =
            DEFAULT_INTENSITY_DECREASE_COUNT_THRESHOLD;
        this->iteration_increase_rate = DEFAULT_ITERATION_INCREASE_RATE;
        this->is_enabled_ignore_tabu_if_global_incumbent =
            DEFAULT_IS_ENABLED_IGNORE_TABU_IF_GLOBAL_INCUMBENT;
        this->number_of_initial_modification =
            DEFAULT_NUMBER_OF_INITIAL_MODIFICATION;
    }

    /*************************************************************************/
    void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "tabu_search.is_enabled: " +    //
                utility::to_true_or_false(  //
                    this->is_enabled),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.outer_iteration_max: " +  //
                utility::to_string(                //
                    this->outer_iteration_max, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.inner_iteration_max: " +  //
                utility::to_string(                //
                    this->inner_iteration_max, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.outer_time_max: " +  //
                utility::to_string(           //
                    this->outer_time_max, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.inner_time_max: " +  //
                utility::to_string(           //
                    this->inner_time_max, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.log_interval: " +  //
                utility::to_string(         //
                    this->log_interval, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.initial_tabu_tenure: " +  //
                utility::to_string(                //
                    this->initial_tabu_tenure, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.tabu_tenure_randomize_rate: " +  //
                utility::to_string(                       //
                    this->tabu_tenure_randomize_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.initial_modification_fixed_rate: " +  //
                utility::to_string(                            //
                    this->initial_modification_fixed_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.initial_modification_randomize_rate: " +  //
                utility::to_string(                                //
                    this->initial_modification_randomize_rate, "%f"),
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
            "tabu_search.move_preserve_rate: " +  //
                utility::to_string(               //
                    this->move_preserve_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.frequency_penalty_coefficient: " +  //
                utility::to_string(                          //
                    this->frequency_penalty_coefficient, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.lagrangian_penalty_coefficient: " +  //
                utility::to_string(                           //
                    this->lagrangian_penalty_coefficient, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.pruning_rate_threshold: " +  //
                utility::to_string(                   //
                    this->pruning_rate_threshold, "%f"),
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
            "tabu_search.intensity_increase_count_threshold: " +  //
                utility::to_string(                               //
                    this->intensity_increase_count_threshold, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.intensity_decrease_count_threshold: " +  //
                utility::to_string(                               //
                    this->intensity_decrease_count_threshold, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.iteration_increase_rate: " +  //
                utility::to_string(                    //
                    this->iteration_increase_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.is_enabled_ignore_tabu_if_global_incumbent: " +  //
                utility::to_true_or_false(                                //
                    this->is_enabled_ignore_tabu_if_global_incumbent),
            true);

        utility::print_with_label(  //
            " -- ",
            "tabu_search.number_of_initial_modification: " +  //
                utility::to_string(                           //
                    this->number_of_initial_modification, "%d"),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JsonObject &a_OBJECT) {
        this->initialize();

        read_json(              //
            &this->is_enabled,  //
            "is_enabled", a_OBJECT);

        read_json(                       //
            &this->outer_iteration_max,  //
            "outer_iteration_max", a_OBJECT);

        read_json(                       //
            &this->inner_iteration_max,  //
            "inner_iteration_max", a_OBJECT);

        read_json(                  //
            &this->outer_time_max,  //
            "outer_time_max", a_OBJECT);

        read_json(                  //
            &this->inner_time_max,  //
            "inner_time_max", a_OBJECT);

        read_json(                //
            &this->log_interval,  //
            "log_interval", a_OBJECT);

        read_json(                       //
            &this->initial_tabu_tenure,  //
            "initial_tabu_tenure", a_OBJECT);

        read_json(                              //
            &this->tabu_tenure_randomize_rate,  //
            "tabu_tenure_randomize_rate", a_OBJECT);

        read_json(                                   //
            &this->initial_modification_fixed_rate,  //
            "initial_modification_fixed_rate", a_OBJECT);

        read_json(                                       //
            &this->initial_modification_randomize_rate,  //
            "initial_modification_randomize_rate", a_OBJECT);

        read_json(             //
            &this->tabu_mode,  //
            "tabu_mode", a_OBJECT);

        read_json(                //
            &this->restart_mode,  //
            "restart_mode", a_OBJECT);

        read_json(                      //
            &this->move_preserve_rate,  //
            "move_preserve_rate", a_OBJECT);

        read_json(                                 //
            &this->frequency_penalty_coefficient,  //
            "frequency_penalty_coefficient", a_OBJECT);

        read_json(                                  //
            &this->lagrangian_penalty_coefficient,  //
            "lagrangian_penalty_coefficient", a_OBJECT);

        read_json(                          //
            &this->pruning_rate_threshold,  //
            "pruning_rate_threshold", a_OBJECT);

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

        read_json(                                      //
            &this->intensity_increase_count_threshold,  //
            "intensity_increase_count_threshold", a_OBJECT);

        read_json(                                      //
            &this->intensity_decrease_count_threshold,  //
            "intensity_decrease_count_threshold", a_OBJECT);

        read_json(                           //
            &this->iteration_increase_rate,  //
            "iteration_increase_rate", a_OBJECT);

        read_json(                                              //
            &this->is_enabled_ignore_tabu_if_global_incumbent,  //
            "is_enabled_ignore_tabu_if_global_incumbent", a_OBJECT);

        read_json(                                  //
            &this->number_of_initial_modification,  //
            "number_of_initial_modification", a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JsonObject to_json(void) const {
        utility::json::JsonObject object;
        object.emplace_back(  //
            "is_enabled",     //
            this->is_enabled);

        object.emplace_back(        //
            "outer_iteration_max",  //
            this->outer_iteration_max);

        object.emplace_back(        //
            "inner_iteration_max",  //
            this->inner_iteration_max);

        object.emplace_back(   //
            "outer_time_max",  //
            this->outer_time_max);

        object.emplace_back(   //
            "inner_time_max",  //
            this->inner_time_max);

        object.emplace_back(  //
            "log_interval",   //
            this->log_interval);

        object.emplace_back(        //
            "initial_tabu_tenure",  //
            this->initial_tabu_tenure);

        object.emplace_back(               //
            "tabu_tenure_randomize_rate",  //
            this->tabu_tenure_randomize_rate);

        object.emplace_back(  //
            "initial_modification_fixed_rate",
            this->initial_modification_fixed_rate);

        object.emplace_back(  //
            "initial_modification_randomize_rate",
            this->initial_modification_randomize_rate);

        object.emplace_back(  //
            "tabu_mode",      //
            tabu_mode::TabuModeInverseMap.at(this->tabu_mode));

        object.emplace_back(  //
            "restart_mode",   //
            tabu_search_restart_mode::TabuSearchRestartModeInverseMap.at(
                this->restart_mode));

        object.emplace_back(       //
            "move_preserve_rate",  //
            this->move_preserve_rate);

        object.emplace_back(                  //
            "frequency_penalty_coefficient",  //
            this->frequency_penalty_coefficient);

        object.emplace_back(                   //
            "lagrangian_penalty_coefficient",  //
            this->lagrangian_penalty_coefficient);

        object.emplace_back(           //
            "pruning_rate_threshold",  //
            this->pruning_rate_threshold);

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

        object.emplace_back(                       //
            "intensity_increase_count_threshold",  //
            this->intensity_increase_count_threshold);

        object.emplace_back(                       //
            "intensity_decrease_count_threshold",  //
            this->intensity_decrease_count_threshold);

        object.emplace_back(            //
            "iteration_increase_rate",  //
            this->iteration_increase_rate);

        object.emplace_back(                               //
            "is_enabled_ignore_tabu_if_global_incumbent",  //
            this->is_enabled_ignore_tabu_if_global_incumbent);

        object.emplace_back(                   //
            "number_of_initial_modification",  //
            this->number_of_initial_modification);

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/