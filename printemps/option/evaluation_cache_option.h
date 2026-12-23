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
    static constexpr bool    DEFAULT_IS_ENABLED                    = true;
    static constexpr int64_t DEFAULT_MAX_EDGE_COUNT                = 20000000;
    static constexpr double  DEFAULT_SURVIVAL_RATE_THRESHOLD       = 0.85;
    static constexpr double  DEFAULT_SCREENING_RATE_THRESHOLD      = 0.85;
    static constexpr double  DEFAULT_DENSE_VARIABLE_RATE_THRESHOLD = 0.50;

    bool is_enabled;

    utility::ConstrainedValue<int64_t> max_edge_count =
        utility::ConstrainedValue<int64_t>::Builder(DEFAULT_MAX_EDGE_COUNT)
            .prefix("evaluation_cache")
            .name("max_edge_count")
            .lower_bound(0, true)
            .build();

    utility::ConstrainedValue<double> survival_rate_threshold =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_SURVIVAL_RATE_THRESHOLD)
            .prefix("evaluation_cache")
            .name("survival_rate_threshold")
            .bounds(0.0, 1.0, true, true)
            .build();

    utility::ConstrainedValue<double> screening_rate_threshold =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_SCREENING_RATE_THRESHOLD)
            .prefix("evaluation_cache")
            .name("screening_rate_threshold")
            .bounds(0.0, 1.0, true, true)
            .build();

    utility::ConstrainedValue<double> dense_variable_rate_threshold =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_DENSE_VARIABLE_RATE_THRESHOLD)
            .prefix("evaluation_cache")
            .name("dense_variable_rate_threshold")
            .bounds(0.0, 1.0, true, true)
            .build();

    /*************************************************************************/
    EvaluationCacheOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    EvaluationCacheOption(const utility::json::JSONObject &a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled = DEFAULT_IS_ENABLED;
        this->max_edge_count.reset();
        this->survival_rate_threshold.reset();
        this->screening_rate_threshold.reset();
        this->dense_variable_rate_threshold.reset();
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "evaluation_cache.is_enabled: " +  //
                utility::to_true_or_false(     //
                    this->is_enabled),
            true);

        utility::print_with_label(  //
            " -- ",
            this->max_edge_count.full_name() + ": " +  //
                utility::to_string(                    //
                    this->max_edge_count.value(), "%lld"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->survival_rate_threshold.full_name() + ": " +  //
                utility::to_string(                             //
                    this->survival_rate_threshold.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->screening_rate_threshold.full_name() + ": " +  //
                utility::to_string(                              //
                    this->screening_rate_threshold.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->dense_variable_rate_threshold.full_name() + ": " +  //
                utility::to_string(                                   //
                    this->dense_variable_rate_threshold.value(), "%f"),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject &a_OBJECT) {
        this->initialize();
        read_json(              //
            &this->is_enabled,  //
            "is_enabled", a_OBJECT);

        read_json(&this->max_edge_count, a_OBJECT);
        read_json(&this->survival_rate_threshold, a_OBJECT);
        read_json(&this->screening_rate_threshold, a_OBJECT);
        read_json(&this->dense_variable_rate_threshold, a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(  //
            "is_enabled",     //
            this->is_enabled);

        object.emplace_back(              //
            this->max_edge_count.name(),  //
            this->max_edge_count.value());

        object.emplace_back(                       //
            this->survival_rate_threshold.name(),  //
            this->survival_rate_threshold.value());

        object.emplace_back(                        //
            this->screening_rate_threshold.name(),  //
            this->screening_rate_threshold.value());

        object.emplace_back(                             //
            this->dense_variable_rate_threshold.name(),  //
            this->dense_variable_rate_threshold.value());

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
