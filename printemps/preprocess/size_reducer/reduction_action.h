/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_REDUCTION_ACTION_H__
#define PRINTEMPS_PREPROCESS_REDUCTION_ACTION_H__

namespace printemps::preprocess {

/*****************************************************************************/
enum class ReductionActionType {
    DisableConstraint,
    FixVariable,
    TightenLowerBound,
    TightenUpperBound,
    Infeasible
};

/*****************************************************************************/
enum class ReductionReason {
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
struct ReductionAction {
    ReductionActionType                                   type;
    ReductionReason                                       reason;
    model_component::Variable<T_Variable, T_Expression>   *variable_ptr;
    model_component::Constraint<T_Variable, T_Expression> *constraint_ptr;
    T_Variable                                            value;
    T_Variable                                            previous_bound_value;

    /*************************************************************************/
    ReductionAction(void)
        : type(ReductionActionType::DisableConstraint),
          reason(ReductionReason::None),
          variable_ptr(nullptr),
          constraint_ptr(nullptr),
          value(0),
          previous_bound_value(0) {
    }

    /*************************************************************************/
    inline static ReductionAction<T_Variable, T_Expression> disable_constraint(
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr,
        const ReductionReason a_REASON = ReductionReason::None) {
        ReductionAction<T_Variable, T_Expression> action;
        action.type           = ReductionActionType::DisableConstraint;
        action.reason         = a_REASON;
        action.constraint_ptr = a_constraint_ptr;
        return action;
    }

    /*************************************************************************/
    inline static ReductionAction<T_Variable, T_Expression> fix_variable(
        model_component::Variable<T_Variable, T_Expression>   *a_variable_ptr,
        const T_Variable                                       a_VALUE,
        const ReductionReason                                  a_REASON =
            ReductionReason::None,
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr =
            nullptr) {
        ReductionAction<T_Variable, T_Expression> action;
        action.type           = ReductionActionType::FixVariable;
        action.reason         = a_REASON;
        action.variable_ptr   = a_variable_ptr;
        action.constraint_ptr = a_constraint_ptr;
        action.value          = a_VALUE;
        return action;
    }

    /*************************************************************************/
    inline static ReductionAction<T_Variable, T_Expression> tighten_lower_bound(
        model_component::Variable<T_Variable, T_Expression>   *a_variable_ptr,
        const T_Variable                                       a_VALUE,
        const T_Variable                                       a_PREVIOUS_BOUND_VALUE,
        const ReductionReason                                  a_REASON =
            ReductionReason::None,
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr =
            nullptr) {
        ReductionAction<T_Variable, T_Expression> action;
        action.type                 = ReductionActionType::TightenLowerBound;
        action.reason               = a_REASON;
        action.variable_ptr         = a_variable_ptr;
        action.constraint_ptr       = a_constraint_ptr;
        action.value                = a_VALUE;
        action.previous_bound_value = a_PREVIOUS_BOUND_VALUE;
        return action;
    }

    /*************************************************************************/
    inline static ReductionAction<T_Variable, T_Expression> tighten_upper_bound(
        model_component::Variable<T_Variable, T_Expression>   *a_variable_ptr,
        const T_Variable                                       a_VALUE,
        const T_Variable                                       a_PREVIOUS_BOUND_VALUE,
        const ReductionReason                                  a_REASON =
            ReductionReason::None,
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr =
            nullptr) {
        ReductionAction<T_Variable, T_Expression> action;
        action.type                 = ReductionActionType::TightenUpperBound;
        action.reason               = a_REASON;
        action.variable_ptr         = a_variable_ptr;
        action.constraint_ptr       = a_constraint_ptr;
        action.value                = a_VALUE;
        action.previous_bound_value = a_PREVIOUS_BOUND_VALUE;
        return action;
    }

    /*************************************************************************/
    inline static ReductionAction<T_Variable, T_Expression> infeasible(
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr =
            nullptr,
        const ReductionReason a_REASON = ReductionReason::None) {
        ReductionAction<T_Variable, T_Expression> action;
        action.type           = ReductionActionType::Infeasible;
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
