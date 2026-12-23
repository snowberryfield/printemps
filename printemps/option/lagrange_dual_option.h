/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_LAGRANGE_DUAL_OPTION_H__
#define PRINTEMPS_OPTION_LAGRANGE_DUAL_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct LagrangeDualOption {
    static constexpr bool   DEFAULT_IS_ENABLED            = false;
    static constexpr int    DEFAULT_ITERATION_MAX         = 10000;
    static constexpr double DEFAULT_TIME_MAX              = 120.0;
    static constexpr double DEFAULT_STEP_SIZE_EXTEND_RATE = 1.05;
    static constexpr double DEFAULT_STEP_SIZE_REDUCE_RATE = 0.95;
    static constexpr double DEFAULT_TOLERANCE             = 1E-5;
    static constexpr int    DEFAULT_QUEUE_SIZE            = 100;
    static constexpr int    DEFAULT_LOG_INTERVAL          = 10;

    bool is_enabled;

    utility::ConstrainedValue<int> iteration_max =
        utility::ConstrainedValue<int>::Builder(DEFAULT_ITERATION_MAX)
            .prefix("lagrange_dual")
            .name("iteration_max")
            .lower_bound(0, true)
            .build();

    utility::ConstrainedValue<double> time_max =
        utility::ConstrainedValue<double>::Builder(DEFAULT_TIME_MAX)
            .prefix("lagrange_dual")
            .name("time_max")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<double> step_size_extend_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_STEP_SIZE_EXTEND_RATE)
            .prefix("lagrange_dual")
            .name("step_size_extend_rate")
            .lower_bound(1.0, true)
            .build();

    utility::ConstrainedValue<double> step_size_reduce_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_STEP_SIZE_REDUCE_RATE)
            .prefix("lagrange_dual")
            .name("step_size_reduce_rate")
            .bounds(0.0, 1.0, false, true)
            .build();

    utility::ConstrainedValue<double> tolerance =
        utility::ConstrainedValue<double>::Builder(DEFAULT_TOLERANCE)
            .prefix("lagrange_dual")
            .name("tolerance")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<int> queue_size =
        utility::ConstrainedValue<int>::Builder(DEFAULT_QUEUE_SIZE)
            .prefix("lagrange_dual")
            .name("queue_size")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<int> log_interval =
        utility::ConstrainedValue<int>::Builder(DEFAULT_LOG_INTERVAL)
            .prefix("lagrange_dual")
            .name("log_interval")
            .lower_bound(1, true)
            .build();

    /*************************************************************************/
    LagrangeDualOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    LagrangeDualOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled = DEFAULT_IS_ENABLED;
        this->iteration_max.reset();
        this->time_max.reset();
        this->step_size_extend_rate.reset();
        this->step_size_reduce_rate.reset();
        this->tolerance.reset();
        this->queue_size.reset();
        this->log_interval.reset();
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "lagrange_dual.is_enabled: " +  //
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
            this->step_size_extend_rate.full_name() + ": " +  //
                utility::to_string(                           //
                    this->step_size_extend_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->step_size_reduce_rate.full_name() + ": " +  //
                utility::to_string(                           //
                    this->step_size_reduce_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->tolerance.full_name() + ": " +  //
                utility::to_string(               //
                    this->tolerance.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->queue_size.full_name() + ": " +  //
                utility::to_string(                //
                    this->queue_size.value(), "%d"),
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
        read_json(&this->step_size_extend_rate, a_OBJECT);
        read_json(&this->step_size_reduce_rate, a_OBJECT);
        read_json(&this->tolerance, a_OBJECT);
        read_json(&this->queue_size, a_OBJECT);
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

        object.emplace_back(                     //
            this->step_size_extend_rate.name(),  //
            this->step_size_extend_rate.value());

        object.emplace_back(                     //
            this->step_size_reduce_rate.name(),  //
            this->step_size_reduce_rate.value());

        object.emplace_back(         //
            this->tolerance.name(),  //
            this->tolerance.value());

        object.emplace_back(          //
            this->queue_size.name(),  //
            this->queue_size.value());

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
