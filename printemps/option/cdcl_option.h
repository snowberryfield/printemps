/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_CDCL_OPTION_H__
#define PRINTEMPS_OPTION_CDCL_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct CDCLOption {
    bool   is_enabled;
    int    iteration_max;
    double time_max;
    int    log_interval;
    int    conflict_max;

    bool                               is_enabled_restart;
    cdcl_restart_mode::CDCLRestartMode restart_mode;
    int                                initial_conflict_limit;
    double                             restart_exponential_increase_rate;
    int                                restart_adaptive_window;
    double restart_adaptive_literal_block_distance_ratio_threshold;

    bool   is_enabled_learned_constraint_reduction;
    int    learned_constraint_capacity;
    double learned_constraint_reduction_rate;
    int    literal_block_distance_protection_threshold;

    double variable_activity_decay_rate;
    double variable_activity_feedback_rate;
    bool   is_enabled_phase_saving;
    bool   is_enabled_clause_minimization;

    double random_variable_selection_rate;
    double initial_activity_noise_ratio;
    double initial_phase_perturbation_rate;

    bool is_enabled_evaluate_full_solutions;
    bool is_enabled_pure_slack_variable_relaxation;
    bool is_enabled_dual_bound_constraint;

    static constexpr bool   DEFAULT_IS_ENABLED    = true;
    static constexpr int    DEFAULT_ITERATION_MAX = 100000000;
    static constexpr double DEFAULT_TIME_MAX      = 10.0;
    static constexpr int    DEFAULT_LOG_INTERVAL  = 1000;
    static constexpr int    DEFAULT_CONFLICT_MAX  = -1;

    static constexpr bool DEFAULT_IS_ENABLED_RESTART = true;
    static constexpr cdcl_restart_mode::CDCLRestartMode DEFAULT_RESTART_MODE =
        cdcl_restart_mode::CDCLRestartMode::Luby;
    static constexpr int    DEFAULT_INITIAL_CONFLICT_LIMIT            = 100;
    static constexpr double DEFAULT_RESTART_EXPONENTIAL_INCREASE_RATE = 1.5;
    static constexpr int    DEFAULT_RESTART_ADAPTIVE_WINDOW           = 50;
    static constexpr double
        DEFAULT_RESTART_ADAPTIVE_LITERAL_BLOCK_DISTANCE_RATIO_THRESHOLD = 1.25;

    static constexpr bool DEFAULT_IS_ENABLED_LEARNED_CONSTRAINT_REDUCTION =
        true;
    static constexpr int    DEFAULT_LEARNED_CONSTRAINT_CAPACITY       = 8000;
    static constexpr double DEFAULT_LEARNED_CONSTRAINT_REDUCTION_RATE = 0.5;
    static constexpr int DEFAULT_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD =
        2;

    static constexpr double DEFAULT_VARIABLE_ACTIVITY_DECAY_RATE    = 0.85;
    static constexpr double DEFAULT_VARIABLE_ACTIVITY_FEEDBACK_RATE = 0.0;
    static constexpr bool   DEFAULT_IS_ENABLED_PHASE_SAVING         = true;
    static constexpr bool   DEFAULT_IS_ENABLED_CLAUSE_MINIMIZATION  = true;

    static constexpr double DEFAULT_RANDOM_VARIABLE_SELECTION_RATE  = 0.0;
    static constexpr double DEFAULT_INITIAL_ACTIVITY_NOISE_RATIO    = 0.0;
    static constexpr double DEFAULT_INITIAL_PHASE_PERTURBATION_RATE = 0.0;

    static constexpr bool DEFAULT_IS_ENABLED_EVALUATE_FULL_SOLUTIONS = false;
    static constexpr bool DEFAULT_IS_ENABLED_PURE_SLACK_VARIABLE_RELAXATION =
        true;
    static constexpr bool DEFAULT_IS_ENABLED_DUAL_BOUND_CONSTRAINT = false;

    /*************************************************************************/
    CDCLOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    CDCLOption(const utility::json::JSONObject &a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    void initialize(void) {
        this->is_enabled    = DEFAULT_IS_ENABLED;
        this->iteration_max = DEFAULT_ITERATION_MAX;
        this->time_max      = DEFAULT_TIME_MAX;
        this->log_interval  = DEFAULT_LOG_INTERVAL;
        this->conflict_max  = DEFAULT_CONFLICT_MAX;

        this->is_enabled_restart     = DEFAULT_IS_ENABLED_RESTART;
        this->restart_mode           = DEFAULT_RESTART_MODE;
        this->initial_conflict_limit = DEFAULT_INITIAL_CONFLICT_LIMIT;
        this->restart_exponential_increase_rate =
            DEFAULT_RESTART_EXPONENTIAL_INCREASE_RATE;
        this->restart_adaptive_window = DEFAULT_RESTART_ADAPTIVE_WINDOW;
        this->restart_adaptive_literal_block_distance_ratio_threshold =
            DEFAULT_RESTART_ADAPTIVE_LITERAL_BLOCK_DISTANCE_RATIO_THRESHOLD;

        this->is_enabled_learned_constraint_reduction =
            DEFAULT_IS_ENABLED_LEARNED_CONSTRAINT_REDUCTION;
        this->learned_constraint_capacity = DEFAULT_LEARNED_CONSTRAINT_CAPACITY;
        this->learned_constraint_reduction_rate =
            DEFAULT_LEARNED_CONSTRAINT_REDUCTION_RATE;
        this->literal_block_distance_protection_threshold =
            DEFAULT_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD;

        this->variable_activity_decay_rate =
            DEFAULT_VARIABLE_ACTIVITY_DECAY_RATE;
        this->variable_activity_feedback_rate =
            DEFAULT_VARIABLE_ACTIVITY_FEEDBACK_RATE;
        this->is_enabled_phase_saving = DEFAULT_IS_ENABLED_PHASE_SAVING;
        this->is_enabled_clause_minimization =
            DEFAULT_IS_ENABLED_CLAUSE_MINIMIZATION;

        this->random_variable_selection_rate =
            DEFAULT_RANDOM_VARIABLE_SELECTION_RATE;
        this->initial_activity_noise_ratio =
            DEFAULT_INITIAL_ACTIVITY_NOISE_RATIO;
        this->initial_phase_perturbation_rate =
            DEFAULT_INITIAL_PHASE_PERTURBATION_RATE;

        this->is_enabled_evaluate_full_solutions =
            DEFAULT_IS_ENABLED_EVALUATE_FULL_SOLUTIONS;
        this->is_enabled_pure_slack_variable_relaxation =
            DEFAULT_IS_ENABLED_PURE_SLACK_VARIABLE_RELAXATION;
        this->is_enabled_dual_bound_constraint =
            DEFAULT_IS_ENABLED_DUAL_BOUND_CONSTRAINT;
    }

    /*************************************************************************/
    void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "cdcl.is_enabled: " +           //
                utility::to_true_or_false(  //
                    this->is_enabled),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.iteration_max: " +  //
                utility::to_string(   //
                    this->iteration_max, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.time_max: " +      //
                utility::to_string(  //
                    this->time_max, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.log_interval: " +  //
                utility::to_string(  //
                    this->log_interval, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.conflict_max: " +  //
                utility::to_string(  //
                    this->conflict_max, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.is_enabled_restart: " +   //
                utility::to_true_or_false(  //
                    this->is_enabled_restart),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.restart_mode: " +  //
                cdcl_restart_mode::CDCLRestartModeInverseMap.at(
                    this->restart_mode),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.initial_conflict_limit: " +  //
                utility::to_string(            //
                    this->initial_conflict_limit, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.restart_exponential_increase_rate: " +  //
                utility::to_string(                       //
                    this->restart_exponential_increase_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.restart_adaptive_window: " +  //
                utility::to_string(             //
                    this->restart_adaptive_window, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.restart_adaptive_literal_block_distance_ratio_threshold: "
            "" +                     //
                utility::to_string(  //
                    this->restart_adaptive_literal_block_distance_ratio_threshold,
                    "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.is_enabled_learned_constraint_reduction: " +  //
                utility::to_true_or_false(                      //
                    this->is_enabled_learned_constraint_reduction),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.learned_constraint_capacity: " +  //
                utility::to_string(                 //
                    this->learned_constraint_capacity, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.learned_constraint_reduction_rate: " +  //
                utility::to_string(                       //
                    this->learned_constraint_reduction_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.literal_block_distance_protection_threshold: " +  //
                utility::to_string(                                 //
                    this->literal_block_distance_protection_threshold, "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.variable_activity_decay_rate: " +  //
                utility::to_string(                  //
                    this->variable_activity_decay_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.variable_activity_feedback_rate: " +  //
                utility::to_string(                     //
                    this->variable_activity_feedback_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.is_enabled_phase_saving: " +  //
                utility::to_true_or_false(      //
                    this->is_enabled_phase_saving),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.is_enabled_clause_minimization: " +  //
                utility::to_true_or_false(             //
                    this->is_enabled_clause_minimization),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.random_variable_selection_rate: " +  //
                utility::to_string(                    //
                    this->random_variable_selection_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.initial_activity_noise_ratio: " +  //
                utility::to_string(                  //
                    this->initial_activity_noise_ratio, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.initial_phase_perturbation_rate: " +  //
                utility::to_string(                     //
                    this->initial_phase_perturbation_rate, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.is_enabled_evaluate_full_solutions: " +  //
                utility::to_true_or_false(                 //
                    this->is_enabled_evaluate_full_solutions),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.is_enabled_pure_slack_variable_relaxation: " +  //
                utility::to_true_or_false(                        //
                    this->is_enabled_pure_slack_variable_relaxation),
            true);

        utility::print_with_label(  //
            " -- ",
            "cdcl.is_enabled_dual_bound_constraint: " +  //
                utility::to_true_or_false(               //
                    this->is_enabled_dual_bound_constraint),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject &a_OBJECT) {
        this->initialize();

        read_json(&this->is_enabled, "is_enabled", a_OBJECT);
        read_json(&this->iteration_max, "iteration_max", a_OBJECT);
        read_json(&this->time_max, "time_max", a_OBJECT);
        read_json(&this->log_interval, "log_interval", a_OBJECT);
        read_json(&this->conflict_max, "conflict_max", a_OBJECT);

        read_json(&this->is_enabled_restart, "is_enabled_restart", a_OBJECT);
        read_json(&this->restart_mode, "restart_mode", a_OBJECT);
        read_json(&this->initial_conflict_limit, "initial_conflict_limit",
                  a_OBJECT);
        read_json(&this->restart_exponential_increase_rate,
                  "restart_exponential_increase_rate", a_OBJECT);
        read_json(&this->restart_adaptive_window, "restart_adaptive_window",
                  a_OBJECT);
        read_json(
            &this->restart_adaptive_literal_block_distance_ratio_threshold,
            "restart_adaptive_literal_block_distance_ratio_threshold",
            a_OBJECT);

        read_json(&this->is_enabled_learned_constraint_reduction,
                  "is_enabled_learned_constraint_reduction", a_OBJECT);
        read_json(&this->learned_constraint_capacity,
                  "learned_constraint_capacity", a_OBJECT);
        read_json(&this->learned_constraint_reduction_rate,
                  "learned_constraint_reduction_rate", a_OBJECT);
        read_json(&this->literal_block_distance_protection_threshold,
                  "literal_block_distance_protection_threshold", a_OBJECT);

        read_json(&this->variable_activity_decay_rate,
                  "variable_activity_decay_rate", a_OBJECT);
        read_json(&this->variable_activity_feedback_rate,
                  "variable_activity_feedback_rate", a_OBJECT);
        read_json(&this->is_enabled_phase_saving, "is_enabled_phase_saving",
                  a_OBJECT);
        read_json(&this->is_enabled_clause_minimization,
                  "is_enabled_clause_minimization", a_OBJECT);

        read_json(&this->random_variable_selection_rate,
                  "random_variable_selection_rate", a_OBJECT);
        read_json(&this->initial_activity_noise_ratio,
                  "initial_activity_noise_ratio", a_OBJECT);
        read_json(&this->initial_phase_perturbation_rate,
                  "initial_phase_perturbation_rate", a_OBJECT);

        read_json(&this->is_enabled_evaluate_full_solutions,
                  "is_enabled_evaluate_full_solutions", a_OBJECT);
        read_json(&this->is_enabled_pure_slack_variable_relaxation,
                  "is_enabled_pure_slack_variable_relaxation", a_OBJECT);
        read_json(&this->is_enabled_dual_bound_constraint,
                  "is_enabled_dual_bound_constraint", a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back("is_enabled", this->is_enabled);
        object.emplace_back("iteration_max", this->iteration_max);
        object.emplace_back("time_max", this->time_max);
        object.emplace_back("log_interval", this->log_interval);
        object.emplace_back("conflict_max", this->conflict_max);

        object.emplace_back("is_enabled_restart", this->is_enabled_restart);
        object.emplace_back("restart_mode",
                            cdcl_restart_mode::CDCLRestartModeInverseMap.at(
                                this->restart_mode));
        object.emplace_back("initial_conflict_limit",
                            this->initial_conflict_limit);
        object.emplace_back("restart_exponential_increase_rate",
                            this->restart_exponential_increase_rate);
        object.emplace_back("restart_adaptive_window",
                            this->restart_adaptive_window);
        object.emplace_back(
            "restart_adaptive_literal_block_distance_ratio_threshold",
            this->restart_adaptive_literal_block_distance_ratio_threshold);

        object.emplace_back("is_enabled_learned_constraint_reduction",
                            this->is_enabled_learned_constraint_reduction);
        object.emplace_back("learned_constraint_capacity",
                            this->learned_constraint_capacity);
        object.emplace_back("learned_constraint_reduction_rate",
                            this->learned_constraint_reduction_rate);
        object.emplace_back("literal_block_distance_protection_threshold",
                            this->literal_block_distance_protection_threshold);

        object.emplace_back("variable_activity_decay_rate",
                            this->variable_activity_decay_rate);
        object.emplace_back("variable_activity_feedback_rate",
                            this->variable_activity_feedback_rate);
        object.emplace_back("is_enabled_phase_saving",
                            this->is_enabled_phase_saving);
        object.emplace_back("is_enabled_clause_minimization",
                            this->is_enabled_clause_minimization);

        object.emplace_back("random_variable_selection_rate",
                            this->random_variable_selection_rate);
        object.emplace_back("initial_activity_noise_ratio",
                            this->initial_activity_noise_ratio);
        object.emplace_back("initial_phase_perturbation_rate",
                            this->initial_phase_perturbation_rate);

        object.emplace_back("is_enabled_evaluate_full_solutions",
                            this->is_enabled_evaluate_full_solutions);
        object.emplace_back("is_enabled_pure_slack_variable_relaxation",
                            this->is_enabled_pure_slack_variable_relaxation);
        object.emplace_back("is_enabled_dual_bound_constraint",
                            this->is_enabled_dual_bound_constraint);

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
