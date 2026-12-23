/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_REDUCTION_MESSAGE_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_REDUCTION_MESSAGE_H__

namespace printemps::preprocess::problem_reduction_message {
/*****************************************************************************/
template <class T_Variable>
inline std::string variable_fixed(const std::string& a_VARIABLE_NAME,
                                  const T_Variable   a_VALUE,
                                  const std::string& a_LABEL) {
    return "Fix variable: " + a_VARIABLE_NAME + " = " +
           std::to_string(a_VALUE) + " (" + a_LABEL + ")";
}

/*************************************************************************/
template <class T_Variable>
inline std::string variable_fixed(const std::string& a_VARIABLE_NAME,
                                  const T_Variable   a_VALUE,
                                  const std::string& a_LABEL,
                                  const std::string& a_CONSTRAINT_NAME) {
    std::string message = "Fix variable: " + a_VARIABLE_NAME + " = " +
                          std::to_string(a_VALUE) + " (" + a_LABEL;
    if (!a_CONSTRAINT_NAME.empty()) {
        message += ", constraint: " + a_CONSTRAINT_NAME;
    }
    message += ")";
    return message;
}

/*****************************************************************************/
inline std::string constraint_removed(const std::string& a_CONSTRAINT_NAME,
                                      const std::string& a_LABEL) {
    return "Remove constraint: " + a_CONSTRAINT_NAME + " (" + a_LABEL + ")";
}

/*****************************************************************************/
inline std::string constraints_removed(
    const std::string& a_FIRST_CONSTRAINT_NAME,
    const std::string& a_SECOND_CONSTRAINT_NAME, const std::string& a_LABEL) {
    return "Remove constraints: " + a_FIRST_CONSTRAINT_NAME + ", " +
           a_SECOND_CONSTRAINT_NAME + " (" + a_LABEL + ")";
}

/*****************************************************************************/
template <class T_Variable>
inline std::string bound_tightened(const std::string& a_VARIABLE_NAME,
                                   const bool         a_IS_LOWER_BOUND,
                                   const T_Variable   a_PREVIOUS_BOUND,
                                   const T_Variable   a_NEW_BOUND,
                                   const std::string& a_LABEL) {
    const std::string BOUND_NAME =
        a_IS_LOWER_BOUND ? "lower bound: " : "upper bound: ";
    return "Tighten variable " + BOUND_NAME + a_VARIABLE_NAME + " from " +
           std::to_string(a_PREVIOUS_BOUND) + " to " +
           std::to_string(a_NEW_BOUND) + " (" + a_LABEL + ")";
}

/*************************************************************************/
template <class T_Variable>
inline std::string bound_tightened(const std::string& a_VARIABLE_NAME,
                                   const bool         a_IS_LOWER_BOUND,
                                   const T_Variable   a_PREVIOUS_BOUND,
                                   const T_Variable   a_NEW_BOUND,
                                   const std::string& a_LABEL,
                                   const std::string& a_CONSTRAINT_NAME) {
    const std::string BOUND_NAME =
        a_IS_LOWER_BOUND ? "lower bound: " : "upper bound: ";
    std::string message = "Tighten variable " + BOUND_NAME + a_VARIABLE_NAME +
                          " from " + std::to_string(a_PREVIOUS_BOUND) + " to " +
                          std::to_string(a_NEW_BOUND) + " (" + a_LABEL;
    if (!a_CONSTRAINT_NAME.empty()) {
        message += ", constraint: " + a_CONSTRAINT_NAME;
    }
    message += ")";
    return message;
}

}  // namespace printemps::preprocess::problem_reduction_message
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
