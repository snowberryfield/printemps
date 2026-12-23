/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_PENALTY_OPTION_H__
#define PRINTEMPS_OPTION_PENALTY_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct PenaltyOption {
    static constexpr double DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE    = 0.9;
    static constexpr double DEFAULT_PENALTY_COEFFICIENT_TIGHTENING_RATE  = 1.0;
    static constexpr double DEFAULT_PENALTY_COEFFICIENT_PULLBACK_RATE    = 1E-4;
    static constexpr double DEFAULT_PENALTY_COEFFICIENT_UPDATING_BALANCE = 0.0;
    static constexpr double DEFAULT_INITIAL_PENALTY_COEFFICIENT          = 1E7;

    static constexpr double  //
        DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE_MIN = 0.3;
    static constexpr double  //
        DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE_MAX = 1.0 - 1E-4;
    static constexpr double  //
        DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE_INCREASE_RATE = 0.1;
    static constexpr double  //
        DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE_DECREASE_RATE = 0.9;

    static constexpr int DEFAULT_INNER_STAGNATION_THRESHOLD = 20;
    static constexpr int DEFAULT_OUTER_STAGNATION_THRESHOLD = 80;

    static constexpr bool DEFAULT_IS_ENABLED_INNER_STAGNATION_BREAKER   = true;
    static constexpr bool DEFAULT_IS_ENABLED_GROUP_PENALTY_COEFFICIENT  = false;
    static constexpr bool DEFAULT_IS_ENABLED_SHRINK_PENALTY_COEFFICIENT = true;

    utility::ConstrainedValue<double> penalty_coefficient_relaxing_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE)
            .prefix("penalty")
            .name("penalty_coefficient_relaxing_rate")
            .bounds(0.0, 1.0, false, true)
            .build();

    utility::ConstrainedValue<double> penalty_coefficient_tightening_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_PENALTY_COEFFICIENT_TIGHTENING_RATE)
            .prefix("penalty")
            .name("penalty_coefficient_tightening_rate")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<double> penalty_coefficient_pullback_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_PENALTY_COEFFICIENT_PULLBACK_RATE)
            .prefix("penalty")
            .name("penalty_coefficient_pullback_rate")
            .bounds(0.0, 1.0, true, true)
            .build();

    utility::ConstrainedValue<double> penalty_coefficient_updating_balance =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_PENALTY_COEFFICIENT_UPDATING_BALANCE)
            .prefix("penalty")
            .name("penalty_coefficient_updating_balance")
            .bounds(0.0, 1.0, true, true)
            .build();

    utility::ConstrainedValue<double> initial_penalty_coefficient =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_INITIAL_PENALTY_COEFFICIENT)
            .prefix("penalty")
            .name("initial_penalty_coefficient")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<double> penalty_coefficient_relaxing_rate_min =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE_MIN)
            .prefix("penalty")
            .name("penalty_coefficient_relaxing_rate_min")
            .bounds(0.0, 1.0, false, true)
            .build();

    utility::ConstrainedValue<double> penalty_coefficient_relaxing_rate_max =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE_MAX)
            .prefix("penalty")
            .name("penalty_coefficient_relaxing_rate_max")
            .bounds(0.0, 1.0, false, true)
            .build();

    utility::ConstrainedValue<double>
        penalty_coefficient_relaxing_rate_increase_rate =
            utility::ConstrainedValue<double>::Builder(
                DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE_INCREASE_RATE)
                .prefix("penalty")
                .name("penalty_coefficient_relaxing_rate_increase_rate")
                .bounds(0.0, 1.0, true, true)
                .build();

    utility::ConstrainedValue<double>
        penalty_coefficient_relaxing_rate_decrease_rate =
            utility::ConstrainedValue<double>::Builder(
                DEFAULT_PENALTY_COEFFICIENT_RELAXING_RATE_DECREASE_RATE)
                .prefix("penalty")
                .name("penalty_coefficient_relaxing_rate_decrease_rate")
                .bounds(0.0, 1.0, false, true)
                .build();

    utility::ConstrainedValue<int> inner_stagnation_threshold =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_INNER_STAGNATION_THRESHOLD)
            .prefix("penalty")
            .name("inner_stagnation_threshold")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<int> outer_stagnation_threshold =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_OUTER_STAGNATION_THRESHOLD)
            .prefix("penalty")
            .name("outer_stagnation_threshold")
            .lower_bound(1, true)
            .build();

    bool is_enabled_inner_stagnation_breaker;
    bool is_enabled_group_penalty_coefficient;
    bool is_enabled_shrink_penalty_coefficient;

    /*************************************************************************/
    PenaltyOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    PenaltyOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->penalty_coefficient_relaxing_rate.reset();
        this->penalty_coefficient_tightening_rate.reset();
        this->penalty_coefficient_pullback_rate.reset();
        this->penalty_coefficient_updating_balance.reset();
        this->initial_penalty_coefficient.reset();
        this->penalty_coefficient_relaxing_rate_min.reset();
        this->penalty_coefficient_relaxing_rate_max.reset();
        this->penalty_coefficient_relaxing_rate_increase_rate.reset();
        this->penalty_coefficient_relaxing_rate_decrease_rate.reset();
        this->inner_stagnation_threshold.reset();
        this->outer_stagnation_threshold.reset();

        this->is_enabled_inner_stagnation_breaker  //
            = DEFAULT_IS_ENABLED_INNER_STAGNATION_BREAKER;

        this->is_enabled_group_penalty_coefficient  //
            = DEFAULT_IS_ENABLED_GROUP_PENALTY_COEFFICIENT;

        this->is_enabled_shrink_penalty_coefficient  //
            = DEFAULT_IS_ENABLED_SHRINK_PENALTY_COEFFICIENT;
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            this->penalty_coefficient_relaxing_rate.full_name() + ": " +  //
                utility::to_string(                                       //
                    this->penalty_coefficient_relaxing_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->penalty_coefficient_tightening_rate.full_name() + ": " +  //
                utility::to_string(                                         //
                    this->penalty_coefficient_tightening_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->penalty_coefficient_pullback_rate.full_name() + ": " +  //
                utility::to_string(                                       //
                    this->penalty_coefficient_pullback_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->penalty_coefficient_updating_balance.full_name() + ": " +  //
                utility::to_string(                                          //
                    this->penalty_coefficient_updating_balance.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->initial_penalty_coefficient.full_name() + ": " +  //
                utility::to_string(                                 //
                    this->initial_penalty_coefficient.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->penalty_coefficient_relaxing_rate_min.full_name() + ": " +  //
                utility::to_string(                                           //
                    this->penalty_coefficient_relaxing_rate_min.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->penalty_coefficient_relaxing_rate_max.full_name() + ": " +  //
                utility::to_string(                                           //
                    this->penalty_coefficient_relaxing_rate_max.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->penalty_coefficient_relaxing_rate_increase_rate.full_name() +
                ": " +               //
                utility::to_string(  //
                    this->penalty_coefficient_relaxing_rate_increase_rate
                        .value(),
                    "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->penalty_coefficient_relaxing_rate_decrease_rate.full_name() +
                ": " +               //
                utility::to_string(  //
                    this->penalty_coefficient_relaxing_rate_decrease_rate
                        .value(),
                    "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->inner_stagnation_threshold.full_name() + ": " +  //
                utility::to_string(                                //
                    this->inner_stagnation_threshold.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->outer_stagnation_threshold.full_name() + ": " +  //
                utility::to_string(                                //
                    this->outer_stagnation_threshold.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "penalty.is_enabled_inner_stagnation_breaker: " +  //
                utility::to_true_or_false(                     //
                    this->is_enabled_inner_stagnation_breaker),
            true);

        utility::print_with_label(  //
            " -- ",
            "penalty.is_enabled_group_penalty_coefficient: " +  //
                utility::to_true_or_false(                      //
                    this->is_enabled_group_penalty_coefficient),
            true);

        utility::print_with_label(  //
            " -- ",
            "penalty.is_enabled_shrink_penalty_coefficient: " +  //
                utility::to_true_or_false(                       //
                    this->is_enabled_shrink_penalty_coefficient),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject& a_OBJECT) {
        this->initialize();

        read_json(&this->penalty_coefficient_relaxing_rate, a_OBJECT);
        read_json(&this->penalty_coefficient_tightening_rate, a_OBJECT);
        read_json(&this->penalty_coefficient_pullback_rate, a_OBJECT);
        read_json(&this->penalty_coefficient_updating_balance, a_OBJECT);
        read_json(&this->initial_penalty_coefficient, a_OBJECT);
        read_json(&this->penalty_coefficient_relaxing_rate_min, a_OBJECT);
        read_json(&this->penalty_coefficient_relaxing_rate_max, a_OBJECT);
        read_json(&this->penalty_coefficient_relaxing_rate_increase_rate,
                  a_OBJECT);
        read_json(&this->penalty_coefficient_relaxing_rate_decrease_rate,
                  a_OBJECT);
        read_json(&this->inner_stagnation_threshold, a_OBJECT);
        read_json(&this->outer_stagnation_threshold, a_OBJECT);

        read_json(                                       //
            &this->is_enabled_inner_stagnation_breaker,  //
            "is_enabled_inner_stagnation_breaker", a_OBJECT);

        read_json(                                        //
            &this->is_enabled_group_penalty_coefficient,  //
            "is_enabled_group_penalty_coefficient", a_OBJECT);

        read_json(                                         //
            &this->is_enabled_shrink_penalty_coefficient,  //
            "is_enabled_shrink_penalty_coefficient", a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(                                 //
            this->penalty_coefficient_relaxing_rate.name(),  //
            this->penalty_coefficient_relaxing_rate.value());

        object.emplace_back(                                   //
            this->penalty_coefficient_tightening_rate.name(),  //
            this->penalty_coefficient_tightening_rate.value());

        object.emplace_back(                                 //
            this->penalty_coefficient_pullback_rate.name(),  //
            this->penalty_coefficient_pullback_rate.value());

        object.emplace_back(                                    //
            this->penalty_coefficient_updating_balance.name(),  //
            this->penalty_coefficient_updating_balance.value());

        object.emplace_back(                           //
            this->initial_penalty_coefficient.name(),  //
            this->initial_penalty_coefficient.value());

        object.emplace_back(                                     //
            this->penalty_coefficient_relaxing_rate_min.name(),  //
            this->penalty_coefficient_relaxing_rate_min.value());

        object.emplace_back(                                     //
            this->penalty_coefficient_relaxing_rate_max.name(),  //
            this->penalty_coefficient_relaxing_rate_max.value());

        object.emplace_back(                                               //
            this->penalty_coefficient_relaxing_rate_increase_rate.name(),  //
            this->penalty_coefficient_relaxing_rate_increase_rate.value());

        object.emplace_back(                                               //
            this->penalty_coefficient_relaxing_rate_decrease_rate.name(),  //
            this->penalty_coefficient_relaxing_rate_decrease_rate.value());

        object.emplace_back(                          //
            this->inner_stagnation_threshold.name(),  //
            this->inner_stagnation_threshold.value());

        object.emplace_back(                          //
            this->outer_stagnation_threshold.name(),  //
            this->outer_stagnation_threshold.value());

        object.emplace_back(                        //
            "is_enabled_inner_stagnation_breaker",  //
            this->is_enabled_inner_stagnation_breaker);

        object.emplace_back(                         //
            "is_enabled_group_penalty_coefficient",  //
            this->is_enabled_group_penalty_coefficient);

        object.emplace_back(                          //
            "is_enabled_shrink_penalty_coefficient",  //
            this->is_enabled_shrink_penalty_coefficient);

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
