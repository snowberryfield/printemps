/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_PDLP_OPTION_H__
#define PRINTEMPS_OPTION_PDLP_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct PDLPOption {
    static constexpr bool                    DEFAULT_IS_ENABLED = false;
    static constexpr pdlp_target::PDLPTarget DEFAULT_TARGET =
        pdlp_target::Binary;
    static constexpr int    DEFAULT_ITERATION_MAX                     = 100000;
    static constexpr double DEFAULT_TIME_MAX                          = 120.0;
    static constexpr double DEFAULT_TOLERANCE                         = 1E-5;
    static constexpr double DEFAULT_STEP_SIZE_EXTEND_EXPONENT         = -0.6;
    static constexpr double DEFAULT_STEP_SIZE_REDUCE_EXPONENT         = -0.3;
    static constexpr double DEFAULT_RESTART_THRESHOLD_SUFFICIENT      = 0.1;
    static constexpr double DEFAULT_RESTART_THRESHOLD_NECESSARY       = 0.9;
    static constexpr double DEFAULT_RESTART_THRESHOLD_ARTIFICIAL      = 0.5;
    static constexpr int    DEFAULT_RESTART_CHECK_INTERVAL            = 10;
    static constexpr int    DEFAULT_CONVERGENCE_CHECK_INTERVAL        = 10;
    static constexpr int    DEFAULT_NUMBER_OF_RUIZ_SCALING            = 10;
    static constexpr bool   DEFAULT_IS_ENABLED_POCK_CHAMBOLLE_SCALING = true;
    static constexpr int    DEFAULT_LOG_INTERVAL                      = 10;

    bool                    is_enabled;
    pdlp_target::PDLPTarget target;

    utility::ConstrainedValue<int> iteration_max =
        utility::ConstrainedValue<int>::Builder(DEFAULT_ITERATION_MAX)
            .prefix("pdlp")
            .name("iteration_max")
            .lower_bound(0, true)
            .build();

    utility::ConstrainedValue<double> time_max =
        utility::ConstrainedValue<double>::Builder(DEFAULT_TIME_MAX)
            .prefix("pdlp")
            .name("time_max")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<double> tolerance =
        utility::ConstrainedValue<double>::Builder(DEFAULT_TOLERANCE)
            .prefix("pdlp")
            .name("tolerance")
            .lower_bound(0.0, false)
            .build();

    utility::ConstrainedValue<double> step_size_extend_exponent =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_STEP_SIZE_EXTEND_EXPONENT)
            .prefix("pdlp")
            .name("step_size_extend_exponent")
            .upper_bound(0.0, false)
            .build();

    utility::ConstrainedValue<double> step_size_reduce_exponent =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_STEP_SIZE_REDUCE_EXPONENT)
            .prefix("pdlp")
            .name("step_size_reduce_exponent")
            .upper_bound(0.0, false)
            .build();

    utility::ConstrainedValue<double> restart_threshold_sufficient =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_RESTART_THRESHOLD_SUFFICIENT)
            .prefix("pdlp")
            .name("restart_threshold_sufficient")
            .bounds(0.0, 1.0, false, false)
            .build();

    utility::ConstrainedValue<double> restart_threshold_necessary =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_RESTART_THRESHOLD_NECESSARY)
            .prefix("pdlp")
            .name("restart_threshold_necessary")
            .bounds(0.0, 1.0, false, false)
            .build();

    utility::ConstrainedValue<double> restart_threshold_artificial =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_RESTART_THRESHOLD_ARTIFICIAL)
            .prefix("pdlp")
            .name("restart_threshold_artificial")
            .bounds(0.0, 1.0, false, false)
            .build();

    utility::ConstrainedValue<int> restart_check_interval =
        utility::ConstrainedValue<int>::Builder(DEFAULT_RESTART_CHECK_INTERVAL)
            .prefix("pdlp")
            .name("restart_check_interval")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<int> convergence_check_interval =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_CONVERGENCE_CHECK_INTERVAL)
            .prefix("pdlp")
            .name("convergence_check_interval")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<int> number_of_ruiz_scaling =
        utility::ConstrainedValue<int>::Builder(DEFAULT_NUMBER_OF_RUIZ_SCALING)
            .prefix("pdlp")
            .name("number_of_ruiz_scaling")
            .lower_bound(0, true)
            .build();

    bool is_enabled_pock_chambolle_scaling;

    utility::ConstrainedValue<int> log_interval =
        utility::ConstrainedValue<int>::Builder(DEFAULT_LOG_INTERVAL)
            .prefix("pdlp")
            .name("log_interval")
            .lower_bound(1, true)
            .build();

    /*************************************************************************/
    PDLPOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    PDLPOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled = DEFAULT_IS_ENABLED;
        this->target     = DEFAULT_TARGET;
        this->iteration_max.reset();
        this->time_max.reset();
        this->tolerance.reset();
        this->step_size_extend_exponent.reset();
        this->step_size_reduce_exponent.reset();
        this->restart_threshold_sufficient.reset();
        this->restart_threshold_necessary.reset();
        this->restart_threshold_artificial.reset();
        this->restart_check_interval.reset();
        this->convergence_check_interval.reset();
        this->number_of_ruiz_scaling.reset();
        this->is_enabled_pock_chambolle_scaling =
            DEFAULT_IS_ENABLED_POCK_CHAMBOLLE_SCALING;
        this->log_interval.reset();
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "pdlp.is_enabled: " +           //
                utility::to_true_or_false(  //
                    this->is_enabled),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.target: " +  //
                pdlp_target::PDLPTargetInverseMap.at(this->target),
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
            this->tolerance.full_name() + ": " +  //
                utility::to_string(               //
                    this->tolerance.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->step_size_extend_exponent.full_name() + ": " +  //
                utility::to_string(                               //
                    this->step_size_extend_exponent.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->step_size_reduce_exponent.full_name() + ": " +  //
                utility::to_string(                               //
                    this->step_size_reduce_exponent.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->restart_threshold_sufficient.full_name() + ": " +  //
                utility::to_string(                                  //
                    this->restart_threshold_sufficient.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->restart_threshold_necessary.full_name() + ": " +  //
                utility::to_string(                                 //
                    this->restart_threshold_necessary.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->restart_threshold_artificial.full_name() + ": " +  //
                utility::to_string(                                  //
                    this->restart_threshold_artificial.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->restart_check_interval.full_name() + ": " +  //
                utility::to_string(                            //
                    this->restart_check_interval.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->convergence_check_interval.full_name() + ": " +  //
                utility::to_string(                                //
                    this->convergence_check_interval.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->number_of_ruiz_scaling.full_name() + ": " +  //
                utility::to_string(                            //
                    this->number_of_ruiz_scaling.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.is_enabled_pock_chambolle_scaling: " +  //
                utility::to_true_or_false(                //
                    this->is_enabled_pock_chambolle_scaling),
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

        read_json(          //
            &this->target,  //
            "target", a_OBJECT);

        read_json(&this->iteration_max, a_OBJECT);
        read_json(&this->time_max, a_OBJECT);
        read_json(&this->tolerance, a_OBJECT);
        read_json(&this->step_size_extend_exponent, a_OBJECT);
        read_json(&this->step_size_reduce_exponent, a_OBJECT);
        read_json(&this->restart_threshold_sufficient, a_OBJECT);
        read_json(&this->restart_threshold_necessary, a_OBJECT);
        read_json(&this->restart_threshold_artificial, a_OBJECT);
        read_json(&this->restart_check_interval, a_OBJECT);
        read_json(&this->convergence_check_interval, a_OBJECT);
        read_json(&this->number_of_ruiz_scaling, a_OBJECT);

        read_json(                                     //
            &this->is_enabled_pock_chambolle_scaling,  //
            "is_enabled_pock_chambolle_scaling", a_OBJECT);

        read_json(&this->log_interval, a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(  //
            "is_enabled",     //
            this->is_enabled);

        object.emplace_back(  //
            "target",         //
            pdlp_target::PDLPTargetInverseMap.at(this->target));

        object.emplace_back(             //
            this->iteration_max.name(),  //
            this->iteration_max.value());

        object.emplace_back(        //
            this->time_max.name(),  //
            this->time_max.value());

        object.emplace_back(         //
            this->tolerance.name(),  //
            this->tolerance.value());

        object.emplace_back(                         //
            this->step_size_extend_exponent.name(),  //
            this->step_size_extend_exponent.value());

        object.emplace_back(                         //
            this->step_size_reduce_exponent.name(),  //
            this->step_size_reduce_exponent.value());

        object.emplace_back(                            //
            this->restart_threshold_sufficient.name(),  //
            this->restart_threshold_sufficient.value());

        object.emplace_back(                           //
            this->restart_threshold_necessary.name(),  //
            this->restart_threshold_necessary.value());

        object.emplace_back(                            //
            this->restart_threshold_artificial.name(),  //
            this->restart_threshold_artificial.value());

        object.emplace_back(                      //
            this->restart_check_interval.name(),  //
            this->restart_check_interval.value());

        object.emplace_back(                          //
            this->convergence_check_interval.name(),  //
            this->convergence_check_interval.value());

        object.emplace_back(                      //
            this->number_of_ruiz_scaling.name(),  //
            this->number_of_ruiz_scaling.value());

        object.emplace_back(                      //
            "is_enabled_pock_chambolle_scaling",  //
            this->is_enabled_pock_chambolle_scaling);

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
