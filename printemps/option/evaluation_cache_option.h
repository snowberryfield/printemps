/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_EVALUATION_CACHE_OPTION_H__
#define PRINTEMPS_OPTION_EVALUATION_CACHE_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct EvaluationCacheOption {
    bool    is_enabled;
    int64_t max_edge_count;
    double  survival_rate_threshold;
    double  screening_rate_threshold;
    double  dense_variable_rate_threshold;

    static constexpr bool    DEFAULT_IS_ENABLED                    = true;
    static constexpr int64_t DEFAULT_MAX_EDGE_COUNT                = 20000000;
    static constexpr double  DEFAULT_SURVIVAL_RATE_THRESHOLD       = 0.85;
    static constexpr double  DEFAULT_SCREENING_RATE_THRESHOLD      = 0.85;
    static constexpr double  DEFAULT_DENSE_VARIABLE_RATE_THRESHOLD = 0.50;

    /*************************************************************************/
    EvaluationCacheOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    EvaluationCacheOption(const utility::json::JSONObject &a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    void initialize(void) {
        this->is_enabled               = DEFAULT_IS_ENABLED;
        this->max_edge_count           = DEFAULT_MAX_EDGE_COUNT;
        this->survival_rate_threshold  = DEFAULT_SURVIVAL_RATE_THRESHOLD;
        this->screening_rate_threshold = DEFAULT_SCREENING_RATE_THRESHOLD;
        this->dense_variable_rate_threshold =
            DEFAULT_DENSE_VARIABLE_RATE_THRESHOLD;
    }

    /*************************************************************************/
    void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "evaluation_cache.is_enabled: " +  //
                utility::to_true_or_false(     //
                    this->is_enabled),
            true);

        utility::print_with_label(  //
            " -- ",
            "evaluation_cache.max_edge_count: " +  //
                utility::to_string(                //
                    this->max_edge_count, "%lld"),
            true);

        utility::print_with_label(  //
            " -- ",
            "evaluation_cache.survival_rate_threshold: " +  //
                utility::to_string(                         //
                    this->survival_rate_threshold, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "evaluation_cache.screening_rate_threshold: " +  //
                utility::to_string(                          //
                    this->screening_rate_threshold, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "evaluation_cache.dense_variable_rate_threshold: " +  //
                utility::to_string(                               //
                    this->dense_variable_rate_threshold, "%f"),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject &a_OBJECT) {
        this->initialize();
        read_json(              //
            &this->is_enabled,  //
            "is_enabled", a_OBJECT);

        read_json(                  //
            &this->max_edge_count,  //
            "max_edge_count", a_OBJECT);

        read_json(                           //
            &this->survival_rate_threshold,  //
            "survival_rate_threshold", a_OBJECT);

        read_json(                            //
            &this->screening_rate_threshold,  //
            "screening_rate_threshold", a_OBJECT);

        read_json(                                 //
            &this->dense_variable_rate_threshold,  //
            "dense_variable_rate_threshold", a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(  //
            "is_enabled",     //
            this->is_enabled);

        object.emplace_back(   //
            "max_edge_count",  //
            this->max_edge_count);

        object.emplace_back(            //
            "survival_rate_threshold",  //
            this->survival_rate_threshold);

        object.emplace_back(             //
            "screening_rate_threshold",  //
            this->screening_rate_threshold);

        object.emplace_back(                  //
            "dense_variable_rate_threshold",  //
            this->dense_variable_rate_threshold);

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
