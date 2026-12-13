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
    bool   is_enabled;
    int    iteration_max;
    double time_max;
    int    log_interval;

    static constexpr bool   DEFAULT_IS_ENABLED    = true;
    static constexpr int    DEFAULT_ITERATION_MAX = 10000;
    static constexpr double DEFAULT_TIME_MAX      = 120.0;
    static constexpr int    DEFAULT_LOG_INTERVAL  = 10;

    /*************************************************************************/
    LocalSearchOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    LocalSearchOption(const utility::json::JsonObject &a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    void initialize(void) {
        this->is_enabled    = DEFAULT_IS_ENABLED;
        this->iteration_max = DEFAULT_ITERATION_MAX;
        this->time_max      = DEFAULT_TIME_MAX;
        this->log_interval  = DEFAULT_LOG_INTERVAL;
    }

    /*************************************************************************/
    void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "local_search.is_enabled: " +   //
                utility::to_true_or_false(  //
                    this->is_enabled),
            true);

        utility::print_with_label(  //
            " -- ",
            "local_search.iteration_max: " +  //
                utility::to_string(           //
                    this->iteration_max, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "local_search.time_max: " +  //
                utility::to_string(      //
                    this->time_max, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "local_search.log_interval: " +  //
                utility::to_string(          //
                    this->log_interval, "%d"),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JsonObject &a_OBJECT) {
        this->initialize();

        read_json(              //
            &this->is_enabled,  //
            "is_enabled", a_OBJECT);

        read_json(                 //
            &this->iteration_max,  //
            "iteration_max", a_OBJECT);

        read_json(            //
            &this->time_max,  //
            "time_max", a_OBJECT);

        read_json(                //
            &this->log_interval,  //
            "log_interval", a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JsonObject to_json(void) const {
        utility::json::JsonObject object;
        object.emplace_back(  //
            "is_enabled",     //
            this->is_enabled);

        object.emplace_back(  //
            "iteration_max",  //
            this->iteration_max);

        object.emplace_back(  //
            "time_max",       //
            this->time_max);

        object.emplace_back(  //
            "log_interval",   //
            this->log_interval);

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/