/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_REDUCTION_ACTION_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_REDUCTION_ACTION_H__

namespace printemps::preprocess {

/*****************************************************************************/
enum class ProblemReductionActionType {
    DisableConstraint,
    FixVariable,
    TightenLowerBound,
    TightenUpperBound,
    Infeasible
};

/*****************************************************************************/
enum class ProblemReductionReason {
    None,
    InsensitiveZeroSensitivity,
    InsensitiveObjectiveBound,
    InactiveBinaryZero,
    InactiveBinaryOne,
    RedundantConstraint,
    TightenLowerBound,
    TightenUpperBound,
    ImplicitFixedVariable,
    DuplicatedConstraint,
    ImplicitEqualityConstraint,
    RedundantSetConstraint,
    RedundantSetVariable,
    PrecedenceFixedVariable,
    SmallGroupFixedVariable
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct ProblemReductionAction {
    ProblemReductionActionType                            type;
    ProblemReductionReason                                reason;
    model_component::Variable<T_Variable, T_Expression>   *variable_ptr;
    model_component::Constraint<T_Variable, T_Expression> *constraint_ptr;
    T_Variable                                            value;
    T_Variable                                            previous_bound_value;

    /*************************************************************************/
    ProblemReductionAction(void)
        : type(ProblemReductionActionType::DisableConstraint),
          reason(ProblemReductionReason::None),
          variable_ptr(nullptr),
          constraint_ptr(nullptr),
          value(0),
          previous_bound_value(0) {
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression>
    disable_constraint(
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr,
        const ProblemReductionReason                          a_REASON) {
        ProblemReductionAction<T_Variable, T_Expression> action;
        action.type           = ProblemReductionActionType::DisableConstraint;
        action.reason         = a_REASON;
        action.constraint_ptr = a_constraint_ptr;
        return action;
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression> fix_variable(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const T_Variable                                     a_VALUE,
        const ProblemReductionReason                         a_REASON) {
        return fix_variable(a_variable_ptr, a_VALUE, a_REASON, nullptr);
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression> fix_variable(
        model_component::Variable<T_Variable, T_Expression>   *a_variable_ptr,
        const T_Variable                                       a_VALUE,
        const ProblemReductionReason                           a_REASON,
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr) {
        ProblemReductionAction<T_Variable, T_Expression> action;
        action.type           = ProblemReductionActionType::FixVariable;
        action.reason         = a_REASON;
        action.variable_ptr   = a_variable_ptr;
        action.constraint_ptr = a_constraint_ptr;
        action.value          = a_VALUE;
        return action;
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression>
    tighten_lower_bound(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const T_Variable                                     a_VALUE,
        const T_Variable                                     a_PREVIOUS_BOUND_VALUE,
        const ProblemReductionReason                         a_REASON) {
        return tighten_lower_bound(a_variable_ptr, a_VALUE,
                                   a_PREVIOUS_BOUND_VALUE, a_REASON, nullptr);
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression>
    tighten_lower_bound(
        model_component::Variable<T_Variable, T_Expression>   *a_variable_ptr,
        const T_Variable                                       a_VALUE,
        const T_Variable                                       a_PREVIOUS_BOUND_VALUE,
        const ProblemReductionReason                           a_REASON,
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr) {
        ProblemReductionAction<T_Variable, T_Expression> action;
        action.type                 = ProblemReductionActionType::TightenLowerBound;
        action.reason               = a_REASON;
        action.variable_ptr         = a_variable_ptr;
        action.constraint_ptr       = a_constraint_ptr;
        action.value                = a_VALUE;
        action.previous_bound_value = a_PREVIOUS_BOUND_VALUE;
        return action;
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression>
    tighten_upper_bound(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const T_Variable                                     a_VALUE,
        const T_Variable                                     a_PREVIOUS_BOUND_VALUE,
        const ProblemReductionReason                         a_REASON) {
        return tighten_upper_bound(a_variable_ptr, a_VALUE,
                                   a_PREVIOUS_BOUND_VALUE, a_REASON, nullptr);
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression>
    tighten_upper_bound(
        model_component::Variable<T_Variable, T_Expression>   *a_variable_ptr,
        const T_Variable                                       a_VALUE,
        const T_Variable                                       a_PREVIOUS_BOUND_VALUE,
        const ProblemReductionReason                           a_REASON,
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr) {
        ProblemReductionAction<T_Variable, T_Expression> action;
        action.type                 = ProblemReductionActionType::TightenUpperBound;
        action.reason               = a_REASON;
        action.variable_ptr         = a_variable_ptr;
        action.constraint_ptr       = a_constraint_ptr;
        action.value                = a_VALUE;
        action.previous_bound_value = a_PREVIOUS_BOUND_VALUE;
        return action;
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression> infeasible(
        void) {
        return infeasible(nullptr, ProblemReductionReason::None);
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression> infeasible(
        const ProblemReductionReason a_REASON) {
        return infeasible(nullptr, a_REASON);
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression> infeasible(
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr) {
        return infeasible(a_constraint_ptr, ProblemReductionReason::None);
    }

    /*************************************************************************/
    inline static ProblemReductionAction<T_Variable, T_Expression> infeasible(
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr,
        const ProblemReductionReason                           a_REASON) {
        ProblemReductionAction<T_Variable, T_Expression> action;
        action.type           = ProblemReductionActionType::Infeasible;
        action.reason         = a_REASON;
        action.constraint_ptr = a_constraint_ptr;
        return action;
    }
};

}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
