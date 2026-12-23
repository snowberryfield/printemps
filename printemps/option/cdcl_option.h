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

    bool is_enabled;

    utility::ConstrainedValue<int> iteration_max =
        utility::ConstrainedValue<int>::Builder(DEFAULT_ITERATION_MAX)
            .prefix("cdcl")
            .name("iteration_max")
            .lower_bound(0, true)
            .build();

    utility::ConstrainedValue<double> time_max =
        utility::ConstrainedValue<double>::Builder(DEFAULT_TIME_MAX)
            .prefix("cdcl")
            .name("time_max")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<int> log_interval =
        utility::ConstrainedValue<int>::Builder(DEFAULT_LOG_INTERVAL)
            .prefix("cdcl")
            .name("log_interval")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<int> conflict_max =
        utility::ConstrainedValue<int>::Builder(DEFAULT_CONFLICT_MAX)
            .prefix("cdcl")
            .name("conflict_max")
            .build();

    bool                               is_enabled_restart;
    cdcl_restart_mode::CDCLRestartMode restart_mode;

    utility::ConstrainedValue<int> initial_conflict_limit =
        utility::ConstrainedValue<int>::Builder(DEFAULT_INITIAL_CONFLICT_LIMIT)
            .prefix("cdcl")
            .name("initial_conflict_limit")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<double> restart_exponential_increase_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_RESTART_EXPONENTIAL_INCREASE_RATE)
            .prefix("cdcl")
            .name("restart_exponential_increase_rate")
            .lower_bound(1.0, false)
            .build();

    utility::ConstrainedValue<int> restart_adaptive_window =
        utility::ConstrainedValue<int>::Builder(DEFAULT_RESTART_ADAPTIVE_WINDOW)
            .prefix("cdcl")
            .name("restart_adaptive_window")
            .lower_bound(1, true)
            .build();

    utility::ConstrainedValue<double>
        restart_adaptive_literal_block_distance_ratio_threshold =
            utility::ConstrainedValue<double>::Builder(
                DEFAULT_RESTART_ADAPTIVE_LITERAL_BLOCK_DISTANCE_RATIO_THRESHOLD)
                .prefix("cdcl")
                .name("restart_adaptive_literal_block_distance_ratio_threshold")
                .lower_bound(0.0, false)
                .build();

    bool is_enabled_learned_constraint_reduction;

    utility::ConstrainedValue<int> learned_constraint_capacity =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_LEARNED_CONSTRAINT_CAPACITY)
            .prefix("cdcl")
            .name("learned_constraint_capacity")
            .lower_bound(0, true)
            .build();

    utility::ConstrainedValue<double> learned_constraint_reduction_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_LEARNED_CONSTRAINT_REDUCTION_RATE)
            .prefix("cdcl")
            .name("learned_constraint_reduction_rate")
            .bounds(0.0, 1.0, true, true)
            .build();

    utility::ConstrainedValue<int> literal_block_distance_protection_threshold =
        utility::ConstrainedValue<int>::Builder(
            DEFAULT_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD)
            .prefix("cdcl")
            .name("literal_block_distance_protection_threshold")
            .lower_bound(0, true)
            .build();

    utility::ConstrainedValue<double> variable_activity_decay_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_VARIABLE_ACTIVITY_DECAY_RATE)
            .prefix("cdcl")
            .name("variable_activity_decay_rate")
            .bounds(0.0, 1.0, false, false)
            .build();

    utility::ConstrainedValue<double> variable_activity_feedback_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_VARIABLE_ACTIVITY_FEEDBACK_RATE)
            .prefix("cdcl")
            .name("variable_activity_feedback_rate")
            .lower_bound(0.0, true)
            .build();

    bool is_enabled_phase_saving;
    bool is_enabled_clause_minimization;

    utility::ConstrainedValue<double> random_variable_selection_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_RANDOM_VARIABLE_SELECTION_RATE)
            .prefix("cdcl")
            .name("random_variable_selection_rate")
            .bounds(0.0, 1.0, true, true)
            .build();

    utility::ConstrainedValue<double> initial_activity_noise_ratio =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_INITIAL_ACTIVITY_NOISE_RATIO)
            .prefix("cdcl")
            .name("initial_activity_noise_ratio")
            .lower_bound(0.0, true)
            .build();

    utility::ConstrainedValue<double> initial_phase_perturbation_rate =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_INITIAL_PHASE_PERTURBATION_RATE)
            .prefix("cdcl")
            .name("initial_phase_perturbation_rate")
            .bounds(0.0, 1.0, true, true)
            .build();

    bool is_enabled_evaluate_full_solutions;
    bool is_enabled_pure_slack_variable_relaxation;
    bool is_enabled_dual_bound_constraint;

    /*************************************************************************/
    CDCLOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    CDCLOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled = DEFAULT_IS_ENABLED;
        this->iteration_max.reset();
        this->time_max.reset();
        this->log_interval.reset();
        this->conflict_max.reset();

        this->is_enabled_restart = DEFAULT_IS_ENABLED_RESTART;
        this->restart_mode       = DEFAULT_RESTART_MODE;
        this->initial_conflict_limit.reset();
        this->restart_exponential_increase_rate.reset();
        this->restart_adaptive_window.reset();
        this->restart_adaptive_literal_block_distance_ratio_threshold.reset();

        this->is_enabled_learned_constraint_reduction =
            DEFAULT_IS_ENABLED_LEARNED_CONSTRAINT_REDUCTION;
        this->learned_constraint_capacity.reset();
        this->learned_constraint_reduction_rate.reset();
        this->literal_block_distance_protection_threshold.reset();

        this->variable_activity_decay_rate.reset();
        this->variable_activity_feedback_rate.reset();
        this->is_enabled_phase_saving = DEFAULT_IS_ENABLED_PHASE_SAVING;
        this->is_enabled_clause_minimization =
            DEFAULT_IS_ENABLED_CLAUSE_MINIMIZATION;

        this->random_variable_selection_rate.reset();
        this->initial_activity_noise_ratio.reset();
        this->initial_phase_perturbation_rate.reset();

        this->is_enabled_evaluate_full_solutions =
            DEFAULT_IS_ENABLED_EVALUATE_FULL_SOLUTIONS;
        this->is_enabled_pure_slack_variable_relaxation =
            DEFAULT_IS_ENABLED_PURE_SLACK_VARIABLE_RELAXATION;
        this->is_enabled_dual_bound_constraint =
            DEFAULT_IS_ENABLED_DUAL_BOUND_CONSTRAINT;
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "cdcl.is_enabled: " +           //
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

        utility::print_with_label(  //
            " -- ",
            this->conflict_max.full_name() + ": " +  //
                utility::to_string(                  //
                    this->conflict_max.value(), "%d"),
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
            this->initial_conflict_limit.full_name() + ": " +  //
                utility::to_string(                            //
                    this->initial_conflict_limit.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->restart_exponential_increase_rate.full_name() + ": " +  //
                utility::to_string(                                       //
                    this->restart_exponential_increase_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->restart_adaptive_window.full_name() + ": " +  //
                utility::to_string(                             //
                    this->restart_adaptive_window.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->restart_adaptive_literal_block_distance_ratio_threshold
                    .full_name() +
                ": " +               //
                utility::to_string(  //
                    this->restart_adaptive_literal_block_distance_ratio_threshold
                        .value(),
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
            this->learned_constraint_capacity.full_name() + ": " +  //
                utility::to_string(                                 //
                    this->learned_constraint_capacity.value(), "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->learned_constraint_reduction_rate.full_name() + ": " +  //
                utility::to_string(                                       //
                    this->learned_constraint_reduction_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->literal_block_distance_protection_threshold.full_name() +
                ": " +               //
                utility::to_string(  //
                    this->literal_block_distance_protection_threshold.value(),
                    "%d"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->variable_activity_decay_rate.full_name() + ": " +  //
                utility::to_string(                                  //
                    this->variable_activity_decay_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->variable_activity_feedback_rate.full_name() + ": " +  //
                utility::to_string(                                     //
                    this->variable_activity_feedback_rate.value(), "%f"),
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
            this->random_variable_selection_rate.full_name() + ": " +  //
                utility::to_string(                                    //
                    this->random_variable_selection_rate.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->initial_activity_noise_ratio.full_name() + ": " +  //
                utility::to_string(                                  //
                    this->initial_activity_noise_ratio.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->initial_phase_perturbation_rate.full_name() + ": " +  //
                utility::to_string(                                     //
                    this->initial_phase_perturbation_rate.value(), "%f"),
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
    inline void setup(const utility::json::JSONObject& a_OBJECT) {
        this->initialize();

        read_json(&this->is_enabled, "is_enabled", a_OBJECT);
        read_json(&this->iteration_max, a_OBJECT);
        read_json(&this->time_max, a_OBJECT);
        read_json(&this->log_interval, a_OBJECT);
        read_json(&this->conflict_max, a_OBJECT);

        read_json(&this->is_enabled_restart, "is_enabled_restart", a_OBJECT);
        read_json(&this->restart_mode, "restart_mode", a_OBJECT);
        read_json(&this->initial_conflict_limit, a_OBJECT);
        read_json(&this->restart_exponential_increase_rate, a_OBJECT);
        read_json(&this->restart_adaptive_window, a_OBJECT);
        read_json(
            &this->restart_adaptive_literal_block_distance_ratio_threshold,
            a_OBJECT);

        read_json(&this->is_enabled_learned_constraint_reduction,
                  "is_enabled_learned_constraint_reduction", a_OBJECT);
        read_json(&this->learned_constraint_capacity, a_OBJECT);
        read_json(&this->learned_constraint_reduction_rate, a_OBJECT);
        read_json(&this->literal_block_distance_protection_threshold, a_OBJECT);

        read_json(&this->variable_activity_decay_rate, a_OBJECT);
        read_json(&this->variable_activity_feedback_rate, a_OBJECT);
        read_json(&this->is_enabled_phase_saving, "is_enabled_phase_saving",
                  a_OBJECT);
        read_json(&this->is_enabled_clause_minimization,
                  "is_enabled_clause_minimization", a_OBJECT);

        read_json(&this->random_variable_selection_rate, a_OBJECT);
        read_json(&this->initial_activity_noise_ratio, a_OBJECT);
        read_json(&this->initial_phase_perturbation_rate, a_OBJECT);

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
        object.emplace_back(this->iteration_max.name(),
                            this->iteration_max.value());
        object.emplace_back(this->time_max.name(), this->time_max.value());
        object.emplace_back(this->log_interval.name(),
                            this->log_interval.value());
        object.emplace_back(this->conflict_max.name(),
                            this->conflict_max.value());

        object.emplace_back("is_enabled_restart", this->is_enabled_restart);
        object.emplace_back("restart_mode",
                            cdcl_restart_mode::CDCLRestartModeInverseMap.at(
                                this->restart_mode));
        object.emplace_back(this->initial_conflict_limit.name(),
                            this->initial_conflict_limit.value());
        object.emplace_back(this->restart_exponential_increase_rate.name(),
                            this->restart_exponential_increase_rate.value());
        object.emplace_back(this->restart_adaptive_window.name(),
                            this->restart_adaptive_window.value());
        object.emplace_back(
            this->restart_adaptive_literal_block_distance_ratio_threshold
                .name(),
            this->restart_adaptive_literal_block_distance_ratio_threshold
                .value());

        object.emplace_back("is_enabled_learned_constraint_reduction",
                            this->is_enabled_learned_constraint_reduction);
        object.emplace_back(this->learned_constraint_capacity.name(),
                            this->learned_constraint_capacity.value());
        object.emplace_back(this->learned_constraint_reduction_rate.name(),
                            this->learned_constraint_reduction_rate.value());
        object.emplace_back(
            this->literal_block_distance_protection_threshold.name(),
            this->literal_block_distance_protection_threshold.value());

        object.emplace_back(this->variable_activity_decay_rate.name(),
                            this->variable_activity_decay_rate.value());
        object.emplace_back(this->variable_activity_feedback_rate.name(),
                            this->variable_activity_feedback_rate.value());
        object.emplace_back("is_enabled_phase_saving",
                            this->is_enabled_phase_saving);
        object.emplace_back("is_enabled_clause_minimization",
                            this->is_enabled_clause_minimization);

        object.emplace_back(this->random_variable_selection_rate.name(),
                            this->random_variable_selection_rate.value());
        object.emplace_back(this->initial_activity_noise_ratio.name(),
                            this->initial_activity_noise_ratio.value());
        object.emplace_back(this->initial_phase_perturbation_rate.name(),
                            this->initial_phase_perturbation_rate.value());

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
