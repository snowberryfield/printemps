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
    bool is_enabled_move_evaluation_parallelization;
    bool is_enabled_cdcl_parallelization;
    bool is_enabled_preprocess_parallelization;

    int number_of_threads_move_evaluation;
    int number_of_threads_cdcl;
    int number_of_threads_preprocess;

    bool   is_enabled_thread_count_optimization;
    double thread_count_optimization_decay_factor;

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

    /*************************************************************************/
    ParallelOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    ParallelOption(const utility::json::JsonObject &a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    void initialize(void) {
        this->is_enabled_move_evaluation_parallelization  //
            = DEFAULT_IS_ENABLED_MOVE_EVALUATION_PARALLELIZATION;

        this->is_enabled_cdcl_parallelization  //
            = DEFAULT_IS_ENABLED_CDCL_PARALLELIZATION;

        this->is_enabled_preprocess_parallelization  //
            = DEFAULT_IS_ENABLED_PREPROCESS_PARALLELIZATION;

        this->number_of_threads_move_evaluation  //
            = DEFAULT_NUMBER_OF_THREADS_MOVE_EVALUATION;

        this->number_of_threads_cdcl  //
            = DEFAULT_NUMBER_OF_THREADS_CDCL;

        this->number_of_threads_preprocess  //
            = DEFAULT_NUMBER_OF_THREADS_PREPROCESS;

        this->is_enabled_thread_count_optimization  //
            = DEFAULT_IS_ENABLED_THREAD_COUNT_OPTIMIZATION;

        this->thread_count_optimization_decay_factor  //
            = DEFAULT_THREAD_COUNT_OPTIMIZATION_DECAY_FACTOR;
    }

    /*************************************************************************/
    void print(void) const {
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
            "parallel.number_of_threads_move_evaluation: " +  //
                utility::to_string(                           //
                    this->number_of_threads_move_evaluation, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "parallel.number_of_threads_cdcl: " +  //
                utility::to_string(                //
                    this->number_of_threads_cdcl, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "parallel.number_of_threads_preprocess: " +  //
                utility::to_string(                      //
                    this->number_of_threads_preprocess, "%d"),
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
            "parallel.thread_count_optimization_decay_factor: " +  //
                utility::to_string(                                //
                    this->thread_count_optimization_decay_factor, "%f"),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JsonObject &a_OBJECT) {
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

        read_json(                                     //
            &this->number_of_threads_move_evaluation,  //
            "number_of_threads_move_evaluation",       //
            a_OBJECT);

        read_json(                          //
            &this->number_of_threads_cdcl,  //
            "number_of_threads_cdcl",       //
            a_OBJECT);

        read_json(                                //
            &this->number_of_threads_preprocess,  //
            "number_of_threads_preprocess",       //
            a_OBJECT);

        read_json(                                        //
            &this->is_enabled_thread_count_optimization,  //
            "is_enabled_thread_count_optimization",       //
            a_OBJECT);

        read_json(                                          //
            &this->thread_count_optimization_decay_factor,  //
            "thread_count_optimization_decay_factor",       //
            a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JsonObject to_json(void) const {
        utility::json::JsonObject object;
        object.emplace_back(                               //
            "is_enabled_move_evaluation_parallelization",  //
            this->is_enabled_move_evaluation_parallelization);

        object.emplace_back(                    //
            "is_enabled_cdcl_parallelization",  //
            this->is_enabled_cdcl_parallelization);

        object.emplace_back(                          //
            "is_enabled_preprocess_parallelization",  //
            this->is_enabled_preprocess_parallelization);

        object.emplace_back(                      //
            "number_of_threads_move_evaluation",  //
            this->number_of_threads_move_evaluation);

        object.emplace_back(           //
            "number_of_threads_cdcl",  //
            this->number_of_threads_cdcl);

        object.emplace_back(                 //
            "number_of_threads_preprocess",  //
            this->number_of_threads_preprocess);

        object.emplace_back(                         //
            "is_enabled_thread_count_optimization",  //
            this->is_enabled_thread_count_optimization);

        object.emplace_back(                           //
            "thread_count_optimization_decay_factor",  //
            this->thread_count_optimization_decay_factor);

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/