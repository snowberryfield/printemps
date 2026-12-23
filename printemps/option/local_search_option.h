/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_LOCAL_SEARCH_OPTION_H__
#define PRINTEMPS_OPTION_LOCAL_SEARCH_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct LocalSearchOption {
    static constexpr bool   DEFAULT_IS_ENABLED    = true;
    static constexpr int    DEFAULT_ITERATION_MAX = 10000;
    static constexpr double DEFAULT_TIME_MAX      = 120.0;
    static constexpr int    DEFAULT_LOG_INTERVAL  = 10;

    bool is_enabled;

    utility::ConstrainedValue<int> iteration_max =
        utility::ConstrainedValue<int>::Builder(DEFAULT_ITERATION_MAX)
            .prefix("local_search")
            .name("iteration_max")
            .lower_bound(0, true)
            .build();

    utility::ConstrainedValue<double> time_max =
        utility::ConstrainedValue<double>::Builder(DEFAULT_TIME_MAX)
            .prefix("local_search")
            .name("time_max")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<int> log_interval =
        utility::ConstrainedValue<int>::Builder(DEFAULT_LOG_INTERVAL)
            .prefix("local_search")
            .name("log_interval")
            .lower_bound(1, true)
            .build();

    /*************************************************************************/
    LocalSearchOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    LocalSearchOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled = DEFAULT_IS_ENABLED;
        this->iteration_max.reset();
        this->time_max.reset();
        this->log_interval.reset();
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "local_search.is_enabled: " +   //
                utility::to_true_or_false(  //
                    this->is_enabled),
            true);

        utility::print_with_label(  //
            " -- ",
            this->iteration_max.full_name() + ": " +  //
                utility::to_string(                   //
                    this->iteration_max.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->time_max.full_name() + ": " +  //
                utility::to_string(              //
                    this->time_max.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->log_interval.full_name() + ": " +  //
                utility::to_string(                  //
                    this->log_interval.value(), "%d"),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject& a_OBJECT) {
        this->initialize();

        read_json(              //
            &this->is_enabled,  //
            "is_enabled", a_OBJECT);

        read_json(&this->iteration_max, a_OBJECT);
        read_json(&this->time_max, a_OBJECT);
        read_json(&this->log_interval, a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(  //
            "is_enabled",     //
            this->is_enabled);

        object.emplace_back(             //
            this->iteration_max.name(),  //
            this->iteration_max.value());

        object.emplace_back(        //
            this->time_max.name(),  //
            this->time_max.value());

        object.emplace_back(            //
            this->log_interval.name(),  //
            this->log_interval.value());

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
