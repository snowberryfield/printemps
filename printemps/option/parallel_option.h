/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_PARALLEL_OPTION_H__
#define PRINTEMPS_OPTION_PARALLEL_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct ParallelOption {
    static constexpr bool  //
        DEFAULT_IS_ENABLED_MOVE_EVALUATION_PARALLELIZATION = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_CDCL_PARALLELIZATION = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_PREPROCESS_PARALLELIZATION = true;

    static constexpr int                                 //
        DEFAULT_NUMBER_OF_THREADS_MOVE_EVALUATION = -1;  // Adjust to max
    static constexpr int                                 //
        DEFAULT_NUMBER_OF_THREADS_CDCL = 4;         // Max 4, clipped to max
    static constexpr int                            //
        DEFAULT_NUMBER_OF_THREADS_PREPROCESS = -1;  // Adjust to max

    static constexpr bool  //
        DEFAULT_IS_ENABLED_THREAD_COUNT_OPTIMIZATION = true;
    static constexpr double  //
        DEFAULT_THREAD_COUNT_OPTIMIZATION_DECAY_FACTOR = 0.5;

    bool is_enabled_move_evaluation_parallelization;
    bool is_enabled_cdcl_parallelization;
    bool is_enabled_preprocess_parallelization;

    utility::ConstrainedValue<int> number_of_threads_move_evaluation =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_NUMBER_OF_THREADS_MOVE_EVALUATION)
            .prefix("parallel")
            .name("number_of_threads_move_evaluation")
            .lower_bound(-1, true)
            .forbidden_value(0)
            .build();

    utility::ConstrainedValue<int> number_of_threads_cdcl =
        utility::ConstrainedValue<int>::Builder(DEFAULT_NUMBER_OF_THREADS_CDCL)
            .prefix("parallel")
            .name("number_of_threads_cdcl")
            .lower_bound(-1, true)
            .forbidden_value(0)
            .build();

    utility::ConstrainedValue<int> number_of_threads_preprocess =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_NUMBER_OF_THREADS_PREPROCESS)
            .prefix("parallel")
            .name("number_of_threads_preprocess")
            .lower_bound(-1, true)
            .forbidden_value(0)
            .build();

    bool is_enabled_thread_count_optimization;

    utility::ConstrainedValue<double> thread_count_optimization_decay_factor =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_THREAD_COUNT_OPTIMIZATION_DECAY_FACTOR)
            .prefix("parallel")
            .name("thread_count_optimization_decay_factor")
            .bounds(0.0, 1.0, true, true)
            .build();

    /*************************************************************************/
    ParallelOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    ParallelOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled_move_evaluation_parallelization  //
            = DEFAULT_IS_ENABLED_MOVE_EVALUATION_PARALLELIZATION;

        this->is_enabled_cdcl_parallelization  //
            = DEFAULT_IS_ENABLED_CDCL_PARALLELIZATION;

        this->is_enabled_preprocess_parallelization  //
            = DEFAULT_IS_ENABLED_PREPROCESS_PARALLELIZATION;

        this->number_of_threads_move_evaluation.reset();
        this->number_of_threads_cdcl.reset();
        this->number_of_threads_preprocess.reset();

        this->is_enabled_thread_count_optimization  //
            = DEFAULT_IS_ENABLED_THREAD_COUNT_OPTIMIZATION;

        this->thread_count_optimization_decay_factor.reset();
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "parallel.is_enabled_move_evaluation_parallelization: " +  //
                utility::to_true_or_false(                             //
                    this->is_enabled_move_evaluation_parallelization),
            true);

        utility::print_with_label(  //
            " -- ",
            "parallel.is_enabled_cdcl_parallelization: " +  //
                utility::to_true_or_false(                  //
                    this->is_enabled_cdcl_parallelization),
            true);

        utility::print_with_label(  //
            " -- ",
            "parallel.is_enabled_preprocess_parallelization: " +  //
                utility::to_true_or_false(                        //
                    this->is_enabled_preprocess_parallelization),
            true);

        utility::print_with_label(  //
            " -- ",
            this->number_of_threads_move_evaluation.full_name() + ": " +  //
                utility::to_string(                                       //
                    this->number_of_threads_move_evaluation.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->number_of_threads_cdcl.full_name() + ": " +  //
                utility::to_string(                            //
                    this->number_of_threads_cdcl.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->number_of_threads_preprocess.full_name() + ": " +  //
                utility::to_string(                                  //
                    this->number_of_threads_preprocess.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "parallel.is_enabled_thread_count_optimization:"
            " " +                           //
                utility::to_true_or_false(  //
                    this->is_enabled_thread_count_optimization),
            true);

        utility::print_with_label(  //
            " -- ",
            this->thread_count_optimization_decay_factor.full_name() +
                ": " +               //
                utility::to_string(  //
                    this->thread_count_optimization_decay_factor.value(), "%f"),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject& a_OBJECT) {
        this->initialize();

        read_json(                                              //
            &this->is_enabled_move_evaluation_parallelization,  //
            "is_enabled_move_evaluation_parallelization",       //
            a_OBJECT);

        read_json(                                   //
            &this->is_enabled_cdcl_parallelization,  //
            "is_enabled_cdcl_parallelization",       //
            a_OBJECT);

        read_json(                                         //
            &this->is_enabled_preprocess_parallelization,  //
            "is_enabled_preprocess_parallelization",       //
            a_OBJECT);

        read_json(&this->number_of_threads_move_evaluation, a_OBJECT);
        read_json(&this->number_of_threads_cdcl, a_OBJECT);
        read_json(&this->number_of_threads_preprocess, a_OBJECT);

        read_json(                                        //
            &this->is_enabled_thread_count_optimization,  //
            "is_enabled_thread_count_optimization",       //
            a_OBJECT);

        read_json(&this->thread_count_optimization_decay_factor, a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(                               //
            "is_enabled_move_evaluation_parallelization",  //
            this->is_enabled_move_evaluation_parallelization);

        object.emplace_back(                    //
            "is_enabled_cdcl_parallelization",  //
            this->is_enabled_cdcl_parallelization);

        object.emplace_back(                          //
            "is_enabled_preprocess_parallelization",  //
            this->is_enabled_preprocess_parallelization);

        object.emplace_back(                                 //
            this->number_of_threads_move_evaluation.name(),  //
            this->number_of_threads_move_evaluation.value());

        object.emplace_back(                      //
            this->number_of_threads_cdcl.name(),  //
            this->number_of_threads_cdcl.value());

        object.emplace_back(                            //
            this->number_of_threads_preprocess.name(),  //
            this->number_of_threads_preprocess.value());

        object.emplace_back(                         //
            "is_enabled_thread_count_optimization",  //
            this->is_enabled_thread_count_optimization);

        object.emplace_back(                                      //
            this->thread_count_optimization_decay_factor.name(),  //
            this->thread_count_optimization_decay_factor.value());

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
