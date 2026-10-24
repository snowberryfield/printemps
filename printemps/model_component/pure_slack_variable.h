/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_COMPONENT_PURE_SLACK_VARIABLE_H__
#define PRINTEMPS_MODEL_COMPONENT_PURE_SLACK_VARIABLE_H__

namespace printemps::model_component {
/*****************************************************************************/
enum class PureSlackType {
    None,
    UpperRelaxation,
    LowerRelaxation
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Variable;

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct PureSlackVariable {
    Variable<T_Variable, T_Expression> *variable_ptr;
    PureSlackType                       slack_type;
    T_Variable                          safe_value;

    /*************************************************************************/
    PureSlackVariable(void) {
        this->initialize();
    }

    /*************************************************************************/
    PureSlackVariable(
        Variable<T_Variable, T_Expression> *a_variable_ptr,
        const PureSlackType                 a_SLACK_TYPE = PureSlackType::None,
        const T_Variable                    a_SAFE_VALUE = 0) {
        this->setup(a_variable_ptr, a_SLACK_TYPE, a_SAFE_VALUE);
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        this->variable_ptr = nullptr;
        this->slack_type   = PureSlackType::None;
        this->safe_value   = 0;
    }

    /*************************************************************************/
    inline void setup(
        Variable<T_Variable, T_Expression> *a_variable_ptr,
        const PureSlackType                 a_SLACK_TYPE = PureSlackType::None,
        const T_Variable                    a_SAFE_VALUE = 0) noexcept {
        this->initialize();
        this->variable_ptr = a_variable_ptr;
        this->slack_type   = a_SLACK_TYPE;
        this->safe_value   = a_SAFE_VALUE;
    }
};

}  // namespace printemps::model_component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
