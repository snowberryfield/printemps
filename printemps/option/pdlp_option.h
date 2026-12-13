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
    bool                    is_enabled;
    pdlp_target::PDLPTarget target;
    int                     iteration_max;
    double                  time_max;
    double                  tolerance;
    double                  step_size_extend_exponent;
    double                  step_size_reduce_exponent;
    double                  restart_threshold_sufficient;
    double                  restart_threshold_necessary;
    double                  restart_threshold_artificial;
    int                     restart_check_interval;
    int                     convergence_check_interval;
    int                     number_of_ruiz_scaling;
    bool                    is_enabled_pock_chambolle_scaling;
    int                     log_interval;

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

    /*************************************************************************/
    PDLPOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    PDLPOption(const utility::json::JsonObject &a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    void initialize(void) {
        this->is_enabled                = DEFAULT_IS_ENABLED;
        this->target                    = DEFAULT_TARGET;
        this->iteration_max             = DEFAULT_ITERATION_MAX;
        this->time_max                  = DEFAULT_TIME_MAX;
        this->tolerance                 = DEFAULT_TOLERANCE;
        this->step_size_extend_exponent = DEFAULT_STEP_SIZE_EXTEND_EXPONENT;
        this->step_size_reduce_exponent = DEFAULT_STEP_SIZE_REDUCE_EXPONENT;
        this->restart_threshold_sufficient =
            DEFAULT_RESTART_THRESHOLD_SUFFICIENT;
        this->restart_threshold_necessary = DEFAULT_RESTART_THRESHOLD_NECESSARY;
        this->restart_threshold_artificial =
            DEFAULT_RESTART_THRESHOLD_ARTIFICIAL;
        this->restart_check_interval     = DEFAULT_RESTART_CHECK_INTERVAL;
        this->convergence_check_interval = DEFAULT_CONVERGENCE_CHECK_INTERVAL;
        this->number_of_ruiz_scaling     = DEFAULT_NUMBER_OF_RUIZ_SCALING;
        this->is_enabled_pock_chambolle_scaling =
            DEFAULT_IS_ENABLED_POCK_CHAMBOLLE_SCALING;
        this->log_interval = DEFAULT_LOG_INTERVAL;
    }

    /*************************************************************************/
    void print(void) const {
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
            "pdlp.iteration_max: " +  //
                utility::to_string(   //
                    this->iteration_max, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.time_max: " +      //
                utility::to_string(  //
                    this->time_max, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.tolerance: " +     //
                utility::to_string(  //
                    this->tolerance, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.step_size_extend_exponent: " +  //
                utility::to_string(               //
                    this->step_size_extend_exponent, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.step_size_reduce_exponent: " +  //
                utility::to_string(               //
                    this->step_size_reduce_exponent, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.restart_threshold_sufficient: " +  //
                utility::to_string(                  //
                    this->restart_threshold_sufficient, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.restart_threshold_necessary: " +  //
                utility::to_string(                 //
                    this->restart_threshold_necessary, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.restart_threshold_artificial: " +  //
                utility::to_string(                  //
                    this->restart_threshold_artificial, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.restart_check_interval: " +  //
                utility::to_string(            //
                    this->restart_check_interval, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.convergence_check_interval: " +  //
                utility::to_string(                //
                    this->convergence_check_interval, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.number_of_ruiz_scaling: " +  //
                utility::to_string(            //
                    this->number_of_ruiz_scaling, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.is_enabled_pock_chambolle_scaling: " +  //
                utility::to_true_or_false(                //
                    this->is_enabled_pock_chambolle_scaling),
            true);

        utility::print_with_label(  //
            " -- ",
            "pdlp.log_interval: " +  //
                utility::to_string(  //
                    this->log_interval, "%d"),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JsonObject &a_OBJECT) {
        this->initialize();

        read_json(              //
            &this->is_enabled,  //
            "is_enabled", a_OBJECT);

        read_json(          //
            &this->target,  //
            "target", a_OBJECT);

        read_json(                 //
            &this->iteration_max,  //
            "iteration_max", a_OBJECT);

        read_json(            //
            &this->time_max,  //
            "time_max", a_OBJECT);

        read_json(             //
            &this->tolerance,  //
            "tolerance", a_OBJECT);

        read_json(                             //
            &this->step_size_extend_exponent,  //
            "step_size_extend_exponent", a_OBJECT);

        read_json(                             //
            &this->step_size_reduce_exponent,  //
            "step_size_reduce_exponent", a_OBJECT);

        read_json(                                //
            &this->restart_threshold_sufficient,  //
            "restart_threshold_sufficient", a_OBJECT);

        read_json(                               //
            &this->restart_threshold_necessary,  //
            "restart_threshold_necessary", a_OBJECT);

        read_json(                                //
            &this->restart_threshold_artificial,  //
            "restart_threshold_artificial", a_OBJECT);

        read_json(                          //
            &this->restart_check_interval,  //
            "restart_check_interval", a_OBJECT);

        read_json(                              //
            &this->convergence_check_interval,  //
            "convergence_check_interval", a_OBJECT);

        read_json(                          //
            &this->number_of_ruiz_scaling,  //
            "number_of_ruiz_scaling", a_OBJECT);

        read_json(                                     //
            &this->is_enabled_pock_chambolle_scaling,  //
            "is_enabled_pock_chambolle_scaling", a_OBJECT);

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
            "target",         //
            pdlp_target::PDLPTargetInverseMap.at(this->target));

        object.emplace_back(  //
            "iteration_max",  //
            this->iteration_max);

        object.emplace_back(  //
            "time_max",       //
            this->time_max);

        object.emplace_back(  //
            "tolerance",      //
            this->tolerance);

        object.emplace_back(              //
            "step_size_extend_exponent",  //
            this->step_size_extend_exponent);

        object.emplace_back(              //
            "step_size_reduce_exponent",  //
            this->step_size_reduce_exponent);

        object.emplace_back(                 //
            "restart_threshold_sufficient",  //
            this->restart_threshold_sufficient);

        object.emplace_back(                //
            "restart_threshold_necessary",  //
            this->restart_threshold_necessary);

        object.emplace_back(                 //
            "restart_threshold_artificial",  //
            this->restart_threshold_artificial);

        object.emplace_back(           //
            "restart_check_interval",  //
            this->restart_check_interval);

        object.emplace_back(               //
            "convergence_check_interval",  //
            this->convergence_check_interval);

        object.emplace_back(           //
            "number_of_ruiz_scaling",  //
            this->number_of_ruiz_scaling);

        object.emplace_back(                      //
            "is_enabled_pock_chambolle_scaling",  //
            this->is_enabled_pock_chambolle_scaling);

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