/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_LP_LP_READER_H__
#define PRINTEMPS_MIP_LP_LP_READER_H__

#include "lp_read_mode.h"

namespace printemps::mip::lp {
/*****************************************************************************/
class LPReader {
   private:
    struct VariableBoundFlags {
        bool has_explicit_lower = false;
        bool has_explicit_upper = false;
    };

    struct BoundValue {
        bool   is_inf = false;
        double value  = 0.0;  // +1 or -1 when is_inf is true
    };

    MIP                                 *m_mip_ptr;
    std::unordered_map<std::string, int> m_variable_map;
    std::unordered_set<std::string>      m_constraint_name_set;
    std::vector<VariableBoundFlags>      m_bound_flags;
    int                                  m_auto_constraint_index;

    /*************************************************************************/
    static inline bool is_space(const char a_CHAR) noexcept {
        return a_CHAR == ' ' || a_CHAR == '\t' || a_CHAR == '\r' ||
               a_CHAR == '\n';
    }

    /*************************************************************************/
    static inline std::string_view strip_comment_and_trim(
        const std::string_view &a_LINE) noexcept {
        const std::size_t COMMENT_POSITION = a_LINE.find('\\');
        std::string_view  view = (COMMENT_POSITION == std::string_view::npos)
                                     ? a_LINE
                                     : a_LINE.substr(0, COMMENT_POSITION);

        std::size_t start = 0;
        while (start < view.size() && is_space(view[start])) {
            start++;
        }
        std::size_t end = view.size();
        while (end > start && is_space(view[end - 1])) {
            end--;
        }
        return view.substr(start, end - start);
    }

    /*************************************************************************/
    static inline bool is_number_token(const std::string_view &a_TOKEN) {
        if (a_TOKEN.empty()) {
            return false;
        }
        const char FIRST = a_TOKEN[0];
        if (!((FIRST >= '0' && FIRST <= '9') || FIRST == '.' || FIRST == '+' ||
              FIRST == '-')) {
            return false;
        }
        if ((FIRST == '+' || FIRST == '-') && a_TOKEN.size() == 1) {
            return false;
        }
        if (FIRST == '.' && a_TOKEN.size() == 1) {
            return false;
        }

        char        stack_buffer[64];
        const char *begin = nullptr;
        std::string heap_buffer;
        if (a_TOKEN.size() < sizeof(stack_buffer)) {
            std::memcpy(stack_buffer, a_TOKEN.data(), a_TOKEN.size());
            stack_buffer[a_TOKEN.size()] = '\0';
            begin                        = stack_buffer;
        } else {
            heap_buffer.assign(a_TOKEN.data(), a_TOKEN.size());
            begin = heap_buffer.c_str();
        }
        char *end = nullptr;
        (void)std::strtod(begin, &end);
        return end == begin + a_TOKEN.size();
    }

    /*************************************************************************/
    static inline bool is_sense_token(
        const std::string_view &a_TOKEN) noexcept {
        return a_TOKEN == "<=" || a_TOKEN == "<" || a_TOKEN == ">=" ||
               a_TOKEN == ">" || a_TOKEN == "=" || a_TOKEN == "==";
    }

    /*************************************************************************/
    static inline bool is_inf_token(const std::string_view &a_TOKEN,
                                    double                 *a_sign_ptr) {
        if (a_TOKEN.empty()) {
            return false;
        }
        double           sign = 1.0;
        std::string_view body = a_TOKEN;
        if (body[0] == '+') {
            body = body.substr(1);
        } else if (body[0] == '-') {
            sign = -1.0;
            body = body.substr(1);
        }
        const std::string UPPER = utility::to_uppercase(body);
        if (UPPER == "INF" || UPPER == "INFINITY") {
            *a_sign_ptr = sign;
            return true;
        }
        return false;
    }

    /*************************************************************************/
    /**
     * Tokenizes a single LP line (already stripped of comments) into tokens:
     * operators (+, -, :, <=, >=, ==, <, >), numbers (including scientific
     * notation like 1.5e-3), and identifiers.
     */
    static inline void tokenize_line(const std::string_view   &a_LINE,
                                     std::vector<std::string> *a_tokens_ptr) {
        const std::size_t SIZE     = a_LINE.size();
        std::size_t       position = 0;

        while (position < SIZE) {
            while (position < SIZE && is_space(a_LINE[position])) {
                position++;
            }
            if (position >= SIZE) {
                break;
            }

            const char CHARACTER = a_LINE[position];

            if (CHARACTER == ':' || CHARACTER == '+' || CHARACTER == '-') {
                a_tokens_ptr->emplace_back(1, CHARACTER);
                position++;
                continue;
            }

            if (CHARACTER == '<' || CHARACTER == '>' || CHARACTER == '=') {
                if (position + 1 < SIZE && a_LINE[position + 1] == '=') {
                    a_tokens_ptr->emplace_back(a_LINE.substr(position, 2));
                    position += 2;
                } else {
                    a_tokens_ptr->emplace_back(1, CHARACTER);
                    position++;
                }
                continue;
            }

            /**
             * Parse a numeric literal (starting with digit or '.' followed by
             * digit), carefully keeping scientific notation exponents like
             * 1e-5 or 2.3E+4 intact as a single token.
             */
            if ((CHARACTER >= '0' && CHARACTER <= '9') ||
                (CHARACTER == '.' && position + 1 < SIZE &&
                 a_LINE[position + 1] >= '0' && a_LINE[position + 1] <= '9')) {
                const std::size_t START = position;
                while (position < SIZE && a_LINE[position] >= '0' &&
                       a_LINE[position] <= '9') {
                    position++;
                }
                if (position < SIZE && a_LINE[position] == '.') {
                    position++;
                    while (position < SIZE && a_LINE[position] >= '0' &&
                           a_LINE[position] <= '9') {
                        position++;
                    }
                }
                if (position < SIZE &&
                    (a_LINE[position] == 'e' || a_LINE[position] == 'E')) {
                    std::size_t exponent_position = position + 1;
                    if (exponent_position < SIZE &&
                        (a_LINE[exponent_position] == '+' ||
                         a_LINE[exponent_position] == '-')) {
                        exponent_position++;
                    }
                    if (exponent_position < SIZE &&
                        a_LINE[exponent_position] >= '0' &&
                        a_LINE[exponent_position] <= '9') {
                        position = exponent_position;
                        while (position < SIZE && a_LINE[position] >= '0' &&
                               a_LINE[position] <= '9') {
                            position++;
                        }
                    }
                }
                a_tokens_ptr->emplace_back(
                    a_LINE.substr(START, position - START));
                continue;
            }

            /**
             * Identifier / keyword token: stops at whitespace or operator
             * characters.
             */
            const std::size_t START = position;
            while (position < SIZE && !is_space(a_LINE[position]) &&
                   a_LINE[position] != '+' && a_LINE[position] != '-' &&
                   a_LINE[position] != ':' && a_LINE[position] != '<' &&
                   a_LINE[position] != '>' && a_LINE[position] != '=') {
                position++;
            }
            a_tokens_ptr->emplace_back(a_LINE.substr(START, position - START));
        }
    }

    /*************************************************************************/
    /**
     * Checks if the trimmed line begins with a section header keyword.
     * If so, sets *a_mode_ptr and *a_remainder_ptr (any trailing content on
     * the same line) and returns true.
     */
    static inline bool detect_section_header(
        const std::string_view &a_LINE, LPReadMode *a_mode_ptr,
        bool *a_is_minimization_ptr, std::string_view *a_remainder_ptr) {
        /**
         * Extract first word (stopping at whitespace or ':').
         */
        std::size_t first_end = 0;
        while (first_end < a_LINE.size() && !is_space(a_LINE[first_end]) &&
               a_LINE[first_end] != ':') {
            first_end++;
        }
        /**
         * If immediately followed by ':', it is a constraint/objective label,
         * not a section header (e.g. "min: x1 + x2 <= 5").
         */
        if (first_end < a_LINE.size() && a_LINE[first_end] == ':') {
            return false;
        }

        const std::string FIRST_UPPER =
            utility::to_uppercase(a_LINE.substr(0, first_end));

        auto rest_after = [&](std::size_t a_position) -> std::string_view {
            while (a_position < a_LINE.size() && is_space(a_LINE[a_position])) {
                a_position++;
            }
            return a_LINE.substr(a_position);
        };

        /**
         * Two-word section headers: "SUBJECT TO", "SUCH THAT".
         */
        if (FIRST_UPPER == "SUBJECT" || FIRST_UPPER == "SUCH") {
            const std::string_view REST       = rest_after(first_end);
            std::size_t            second_end = 0;
            while (second_end < REST.size() && !is_space(REST[second_end]) &&
                   REST[second_end] != ':') {
                second_end++;
            }
            const std::string SECOND_UPPER =
                utility::to_uppercase(REST.substr(0, second_end));
            if ((FIRST_UPPER == "SUBJECT" && SECOND_UPPER == "TO") ||
                (FIRST_UPPER == "SUCH" && SECOND_UPPER == "THAT")) {
                *a_mode_ptr               = LPReadMode::Constraints;
                std::size_t rest_position = second_end;
                while (rest_position < REST.size() &&
                       is_space(REST[rest_position])) {
                    rest_position++;
                }
                *a_remainder_ptr = REST.substr(rest_position);
                return true;
            }
        }

        if (FIRST_UPPER == "MINIMIZE" || FIRST_UPPER == "MINIMUM" ||
            FIRST_UPPER == "MIN") {
            *a_mode_ptr            = LPReadMode::Objective;
            *a_is_minimization_ptr = true;
            *a_remainder_ptr       = rest_after(first_end);
            return true;
        }

        if (FIRST_UPPER == "MAXIMIZE" || FIRST_UPPER == "MAXIMUM" ||
            FIRST_UPPER == "MAX") {
            *a_mode_ptr            = LPReadMode::Objective;
            *a_is_minimization_ptr = false;
            *a_remainder_ptr       = rest_after(first_end);
            return true;
        }

        if (FIRST_UPPER == "ST" || FIRST_UPPER == "ST." ||
            FIRST_UPPER == "S.T.") {
            *a_mode_ptr      = LPReadMode::Constraints;
            *a_remainder_ptr = rest_after(first_end);
            return true;
        }

        if (FIRST_UPPER == "BOUNDS" || FIRST_UPPER == "BOUND") {
            *a_mode_ptr      = LPReadMode::Bounds;
            *a_remainder_ptr = rest_after(first_end);
            return true;
        }

        if (FIRST_UPPER == "GENERAL" || FIRST_UPPER == "GENERALS" ||
            FIRST_UPPER == "GEN") {
            *a_mode_ptr      = LPReadMode::Generals;
            *a_remainder_ptr = rest_after(first_end);
            return true;
        }

        if (FIRST_UPPER == "BINARY" || FIRST_UPPER == "BINARIES" ||
            FIRST_UPPER == "BIN") {
            *a_mode_ptr      = LPReadMode::Binaries;
            *a_remainder_ptr = rest_after(first_end);
            return true;
        }

        if (FIRST_UPPER == "END") {
            *a_mode_ptr      = LPReadMode::End;
            *a_remainder_ptr = rest_after(first_end);
            return true;
        }

        if (FIRST_UPPER == "SEMI" || FIRST_UPPER == "SEMIS" ||
            FIRST_UPPER == "SEMI-CONTINUOUS" || FIRST_UPPER == "SOS" ||
            FIRST_UPPER == "INDICATORS") {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Unsupported LP section: " + FIRST_UPPER));
        }

        return false;
    }

    /*************************************************************************/
    inline int get_or_create_variable(const std::string &a_NAME) {
        auto it = m_variable_map.find(a_NAME);
        if (it != m_variable_map.end()) {
            return it->second;
        }
        const int INDEX = static_cast<int>(m_mip_ptr->variables.size());
        m_mip_ptr->variables.emplace_back();
        auto &variable = m_mip_ptr->variables.back();
        variable.type  = MIPVariableType::Continuous;
        variable.name  = a_NAME;
        m_mip_ptr->variable_names.emplace_back(a_NAME);
        m_bound_flags.emplace_back();
        m_variable_map.emplace(a_NAME, INDEX);
        return INDEX;
    }

    /*************************************************************************/
    inline std::string next_auto_constraint_name(void) {
        while (true) {
            std::string candidate =
                "c_" + std::to_string(m_auto_constraint_index++);
            if (m_constraint_name_set.find(candidate) ==
                m_constraint_name_set.end()) {
                return candidate;
            }
        }
    }

    /*************************************************************************/
    static inline void check_not_quadratic(const std::string &a_TOKEN) {
        if (a_TOKEN == "[" || a_TOKEN == "]") {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Quadratic terms are not supported in LP files."));
        }
    }

    /*************************************************************************/
    /**
     * Parses a linear expression from a_TOKENS starting at *a_position_ptr
     * until either end-of-tokens or a sense operator is encountered.
     * Accumulates duplicate variable coefficients while preserving first-seen
     * order.
     */
    inline void parse_linear_expression(
        const std::vector<std::string> &a_TOKENS, std::size_t *a_position_ptr,
        const bool                           a_STOP_AT_SENSE,
        std::vector<std::pair<int, double>> *a_sensitivities_ptr,
        double                              *a_constant_ptr) {
        std::unordered_map<int, std::size_t> variable_to_slot;
        a_sensitivities_ptr->clear();
        *a_constant_ptr = 0.0;

        auto add_term = [&](const int    a_VARIABLE_ID,
                            const double a_COEFFICIENT) {
            auto it = variable_to_slot.find(a_VARIABLE_ID);
            if (it != variable_to_slot.end()) {
                (*a_sensitivities_ptr)[it->second].second += a_COEFFICIENT;
            } else {
                variable_to_slot.emplace(a_VARIABLE_ID,
                                         a_sensitivities_ptr->size());
                a_sensitivities_ptr->emplace_back(a_VARIABLE_ID, a_COEFFICIENT);
            }
        };

        std::size_t      &position = *a_position_ptr;
        const std::size_t SIZE     = a_TOKENS.size();

        double current_sign = 1.0;
        bool   expect_term  = true;

        while (position < SIZE) {
            const auto &TOKEN = a_TOKENS[position];
            check_not_quadratic(TOKEN);

            if (a_STOP_AT_SENSE && is_sense_token(TOKEN)) {
                break;
            }

            if (TOKEN == "+") {
                current_sign = 1.0;
                expect_term  = true;
                position++;
                continue;
            }

            if (TOKEN == "-") {
                current_sign = -1.0;
                expect_term  = true;
                position++;
                continue;
            }

            if (!expect_term) {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Unexpected token in LP linear expression: " + TOKEN));
            }

            if (is_number_token(TOKEN)) {
                const double VALUE = parse_double(TOKEN, "LP");
                position++;
                /**
                 * If followed by an identifier (not +, -, or sense), this
                 * number is a coefficient for that variable; otherwise it is a
                 * constant term.
                 */
                if (position < SIZE && a_TOKENS[position] != "+" &&
                    a_TOKENS[position] != "-" &&
                    !(a_STOP_AT_SENSE && is_sense_token(a_TOKENS[position]))) {
                    check_not_quadratic(a_TOKENS[position]);
                    if (is_number_token(a_TOKENS[position]) ||
                        a_TOKENS[position] == ":") {
                        throw std::runtime_error(utility::format_error_location(
                            __FILE__, __LINE__, __func__,
                            "Expected variable name after coefficient in LP "
                            "expression, got: " +
                                a_TOKENS[position]));
                    }
                    const int VARIABLE_ID =
                        this->get_or_create_variable(a_TOKENS[position]);
                    add_term(VARIABLE_ID, current_sign * VALUE);
                    position++;
                } else {
                    *a_constant_ptr += current_sign * VALUE;
                }
            } else {
                if (TOKEN == ":") {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Unexpected ':' in LP linear expression."));
                }
                const int VARIABLE_ID = this->get_or_create_variable(TOKEN);
                add_term(VARIABLE_ID, current_sign * 1.0);
                position++;
            }

            current_sign = 1.0;
            expect_term  = false;
        }

        /**
         * Remove near-zero terms resulting from cancellation.
         */
        a_sensitivities_ptr->erase(
            std::remove_if(
                a_sensitivities_ptr->begin(), a_sensitivities_ptr->end(),
                [](const auto &a_PAIR) {
                    return std::fabs(a_PAIR.second) < constant::EPSILON_10;
                }),
            a_sensitivities_ptr->end());
    }

    /*************************************************************************/
    inline void parse_objective_tokens(
        const std::vector<std::string> &a_TOKENS) {
        if (a_TOKENS.empty()) {
            return;
        }

        std::size_t position = 0;
        if (a_TOKENS.size() >= 2 && a_TOKENS[1] == ":") {
            m_mip_ptr->objective.name = a_TOKENS[0];
            position                  = 2;
        }

        double constant = 0.0;
        this->parse_linear_expression(a_TOKENS, &position, false,
                                      &m_mip_ptr->objective.sensitivities,
                                      &constant);
        m_mip_ptr->objective.constant = constant;
    }

    /*************************************************************************/
    inline void parse_constraint_tokens(
        const std::vector<std::string> &a_TOKENS) {
        std::size_t       position = 0;
        const std::size_t SIZE     = a_TOKENS.size();

        while (position < SIZE) {
            std::string constraint_name;
            if (position + 1 < SIZE && a_TOKENS[position + 1] == ":") {
                constraint_name = a_TOKENS[position];
                position += 2;
            } else {
                constraint_name = this->next_auto_constraint_name();
            }

            std::vector<std::pair<int, double>> sensitivities;
            double                              lhs_constant = 0.0;
            this->parse_linear_expression(a_TOKENS, &position, true,
                                          &sensitivities, &lhs_constant);

            if (position >= SIZE || !is_sense_token(a_TOKENS[position])) {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Missing comparison operator in LP constraint: " +
                        constraint_name));
            }

            const std::string &SENSE_TOKEN = a_TOKENS[position++];
            MIPConstraintSense sense       = MIPConstraintSense::Less;
            if (SENSE_TOKEN == "<=" || SENSE_TOKEN == "<") {
                sense = MIPConstraintSense::Less;
            } else if (SENSE_TOKEN == ">=" || SENSE_TOKEN == ">") {
                sense = MIPConstraintSense::Greater;
            } else if (SENSE_TOKEN == "=" || SENSE_TOKEN == "==") {
                sense = MIPConstraintSense::Equal;
            }

            if (position >= SIZE) {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Missing RHS value in LP constraint: " + constraint_name));
            }

            double rhs_sign = 1.0;
            if (a_TOKENS[position] == "+") {
                position++;
            } else if (a_TOKENS[position] == "-") {
                rhs_sign = -1.0;
                position++;
            }

            if (position >= SIZE || !is_number_token(a_TOKENS[position])) {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Invalid RHS value in LP constraint: " + constraint_name));
            }

            const double RHS_VALUE =
                rhs_sign * parse_double(a_TOKENS[position++], "LP") -
                lhs_constant;

            m_mip_ptr->constraints.emplace_back();
            auto &constraint         = m_mip_ptr->constraints.back();
            constraint.name          = constraint_name;
            constraint.sense         = sense;
            constraint.sensitivities = std::move(sensitivities);
            constraint.rhs           = RHS_VALUE;

            m_mip_ptr->constraint_names.emplace_back(constraint_name);
            m_constraint_name_set.insert(constraint_name);
        }
    }

    /*************************************************************************/
    static inline bool parse_bound_value(
        const std::vector<std::string> &a_TOKENS, std::size_t *a_position_ptr,
        BoundValue *a_output_ptr) {
        std::size_t       position = *a_position_ptr;
        const std::size_t SIZE     = a_TOKENS.size();
        if (position >= SIZE) {
            return false;
        }

        double sign = 1.0;
        if (a_TOKENS[position] == "+") {
            position++;
        } else if (a_TOKENS[position] == "-") {
            sign = -1.0;
            position++;
        }
        if (position >= SIZE) {
            return false;
        }

        double inf_sign = 1.0;
        if (is_inf_token(a_TOKENS[position], &inf_sign)) {
            a_output_ptr->is_inf = true;
            a_output_ptr->value  = sign * inf_sign;
            *a_position_ptr      = position + 1;
            return true;
        }

        if (is_number_token(a_TOKENS[position])) {
            a_output_ptr->is_inf = false;
            a_output_ptr->value = sign * parse_double(a_TOKENS[position], "LP");
            *a_position_ptr     = position + 1;
            return true;
        }

        return false;
    }

    /*************************************************************************/
    inline void apply_lower_bound(const int         a_VARIABLE_ID,
                                  const BoundValue &a_VALUE) {
        auto &variable            = m_mip_ptr->variables[a_VARIABLE_ID];
        variable.is_bound_defined = true;
        m_bound_flags[a_VARIABLE_ID].has_explicit_lower = true;
        if (a_VALUE.is_inf) {
            if (a_VALUE.value < 0) {
                variable.integer_lower_bound    = constant::INT_HALF_MIN;
                variable.continuous_lower_bound = -HUGE_VAL;
            } else {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Lower bound cannot be +inf for variable: " +
                        variable.name));
            }
        } else {
            variable.integer_lower_bound    = static_cast<int>(a_VALUE.value);
            variable.continuous_lower_bound = a_VALUE.value;
        }
    }

    /*************************************************************************/
    inline void apply_upper_bound(const int         a_VARIABLE_ID,
                                  const BoundValue &a_VALUE) {
        auto &variable            = m_mip_ptr->variables[a_VARIABLE_ID];
        variable.is_bound_defined = true;
        m_bound_flags[a_VARIABLE_ID].has_explicit_upper = true;
        if (a_VALUE.is_inf) {
            if (a_VALUE.value > 0) {
                variable.integer_upper_bound    = constant::INT_HALF_MAX;
                variable.continuous_upper_bound = HUGE_VAL;
            } else {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Upper bound cannot be -inf for variable: " +
                        variable.name));
            }
        } else {
            variable.integer_upper_bound    = static_cast<int>(a_VALUE.value);
            variable.continuous_upper_bound = a_VALUE.value;
        }
    }

    /*************************************************************************/
    inline void apply_fixed_bound(const int         a_VARIABLE_ID,
                                  const BoundValue &a_VALUE) {
        if (a_VALUE.is_inf) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Variable cannot be fixed to infinity."));
        }
        auto &variable            = m_mip_ptr->variables[a_VARIABLE_ID];
        variable.is_bound_defined = true;
        variable.is_fixed         = true;
        m_bound_flags[a_VARIABLE_ID].has_explicit_lower = true;
        m_bound_flags[a_VARIABLE_ID].has_explicit_upper = true;
        const int INTEGER_VALUE         = static_cast<int>(a_VALUE.value);
        variable.integer_fixed_value    = INTEGER_VALUE;
        variable.continuous_fixed_value = a_VALUE.value;
        variable.integer_lower_bound    = INTEGER_VALUE;
        variable.integer_upper_bound    = INTEGER_VALUE;
        variable.continuous_lower_bound = a_VALUE.value;
        variable.continuous_upper_bound = a_VALUE.value;
    }

    /*************************************************************************/
    inline void parse_bound_line(const std::string_view &a_LINE) {
        std::vector<std::string> tokens;
        tokenize_line(a_LINE, &tokens);
        if (tokens.empty()) {
            return;
        }

        /**
         * Case 1: "<variable> free"
         */
        if (tokens.size() == 2 && utility::to_uppercase(tokens[1]) == "FREE") {
            const int VARIABLE_ID     = this->get_or_create_variable(tokens[0]);
            auto     &variable        = m_mip_ptr->variables[VARIABLE_ID];
            variable.is_bound_defined = true;
            variable.integer_lower_bound    = constant::INT_HALF_MIN;
            variable.integer_upper_bound    = constant::INT_HALF_MAX;
            variable.continuous_lower_bound = -HUGE_VAL;
            variable.continuous_upper_bound = HUGE_VAL;
            m_bound_flags[VARIABLE_ID].has_explicit_lower = true;
            m_bound_flags[VARIABLE_ID].has_explicit_upper = true;
            return;
        }

        /**
         * General cases:
         *  (a) <value1> <operator1> <variable> [<operator2> <value2>]
         *  (b) <variable> <operator1> <value1>
         */
        std::size_t position = 0;
        BoundValue  first_value;
        if (parse_bound_value(tokens, &position, &first_value)) {
            if (position >= tokens.size() ||
                !is_sense_token(tokens[position])) {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Invalid bound syntax in LP file: " + std::string(a_LINE)));
            }
            const std::string FIRST_OPERATOR = tokens[position++];
            if (position >= tokens.size()) {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Missing variable name in LP bound: " +
                        std::string(a_LINE)));
            }
            const int VARIABLE_ID =
                this->get_or_create_variable(tokens[position++]);

            if (FIRST_OPERATOR == "<=" || FIRST_OPERATOR == "<") {
                this->apply_lower_bound(VARIABLE_ID, first_value);
            } else if (FIRST_OPERATOR == ">=" || FIRST_OPERATOR == ">") {
                this->apply_upper_bound(VARIABLE_ID, first_value);
            } else if (FIRST_OPERATOR == "=" || FIRST_OPERATOR == "==") {
                this->apply_fixed_bound(VARIABLE_ID, first_value);
            }

            if (position < tokens.size()) {
                if (!is_sense_token(tokens[position])) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Invalid second operator in LP bound: " +
                            std::string(a_LINE)));
                }
                const std::string SECOND_OPERATOR = tokens[position++];
                BoundValue        second_value;
                if (!parse_bound_value(tokens, &position, &second_value) ||
                    position != tokens.size()) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Invalid upper/lower bound value in LP bound: " +
                            std::string(a_LINE)));
                }
                if (SECOND_OPERATOR == "<=" || SECOND_OPERATOR == "<") {
                    this->apply_upper_bound(VARIABLE_ID, second_value);
                } else if (SECOND_OPERATOR == ">=" || SECOND_OPERATOR == ">") {
                    this->apply_lower_bound(VARIABLE_ID, second_value);
                } else if (SECOND_OPERATOR == "=" || SECOND_OPERATOR == "==") {
                    this->apply_fixed_bound(VARIABLE_ID, second_value);
                }
            }
            return;
        }

        /**
         * Case (b): <variable> <operator1> <value1>
         */
        const int VARIABLE_ID =
            this->get_or_create_variable(tokens[position++]);
        if (position >= tokens.size() || !is_sense_token(tokens[position])) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Invalid bound syntax in LP file: " + std::string(a_LINE)));
        }
        const std::string FIRST_OPERATOR = tokens[position++];
        BoundValue        value;
        if (!parse_bound_value(tokens, &position, &value) ||
            position != tokens.size()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Invalid bound value in LP file: " + std::string(a_LINE)));
        }
        if (FIRST_OPERATOR == "<=" || FIRST_OPERATOR == "<") {
            this->apply_upper_bound(VARIABLE_ID, value);
        } else if (FIRST_OPERATOR == ">=" || FIRST_OPERATOR == ">") {
            this->apply_lower_bound(VARIABLE_ID, value);
        } else if (FIRST_OPERATOR == "=" || FIRST_OPERATOR == "==") {
            this->apply_fixed_bound(VARIABLE_ID, value);
        }
    }

   public:
    /*************************************************************************/
    LPReader(void) {
        this->initialize();
    }

    /*************************************************************************/
    explicit LPReader(MIP *a_mip_ptr) {
        this->setup(a_mip_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        m_mip_ptr = nullptr;
        m_variable_map.clear();
        m_constraint_name_set.clear();
        m_bound_flags.clear();
        m_auto_constraint_index = 0;
    }

    /*************************************************************************/
    inline void setup(MIP *a_mip_ptr) noexcept {
        this->initialize();
        m_mip_ptr = a_mip_ptr;
    }

    /*************************************************************************/
    inline void read_string(const std::string_view &a_CONTENT) {
        m_mip_ptr->initialize();
        m_variable_map.clear();
        m_constraint_name_set.clear();
        m_bound_flags.clear();
        m_auto_constraint_index = 0;

        LPReadMode               mode          = LPReadMode::Initial;
        bool                     has_objective = false;
        bool                     has_end       = false;
        std::vector<std::string> objective_tokens;
        std::vector<std::string> constraint_tokens;
        std::vector<std::string> bound_lines;
        std::vector<std::string> general_names;
        std::vector<std::string> binary_names;

        std::size_t       position = 0;
        const std::size_t SIZE     = a_CONTENT.size();

        while (position < SIZE) {
            std::size_t line_end = position;
            while (line_end < SIZE && a_CONTENT[line_end] != '\n' &&
                   a_CONTENT[line_end] != '\r') {
                line_end++;
            }

            std::string_view line_view = strip_comment_and_trim(
                a_CONTENT.substr(position, line_end - position));

            position = line_end;
            while (position < SIZE && (a_CONTENT[position] == '\n' ||
                                       a_CONTENT[position] == '\r')) {
                position++;
            }

            if (line_view.empty()) {
                continue;
            }

            LPReadMode next_mode       = mode;
            bool       is_minimization = m_mip_ptr->objective.is_minimization;
            std::string_view remainder;
            if (detect_section_header(line_view, &next_mode, &is_minimization,
                                      &remainder)) {
                mode = next_mode;
                if (mode == LPReadMode::Objective) {
                    has_objective                        = true;
                    m_mip_ptr->objective.is_minimization = is_minimization;
                } else if (mode == LPReadMode::End) {
                    has_end = true;
                    break;
                }
                if (remainder.empty()) {
                    continue;
                }
                line_view = remainder;
            }

            switch (mode) {
                case LPReadMode::Objective: {
                    tokenize_line(line_view, &objective_tokens);
                    break;
                }
                case LPReadMode::Constraints: {
                    tokenize_line(line_view, &constraint_tokens);
                    break;
                }
                case LPReadMode::Bounds: {
                    bound_lines.emplace_back(line_view);
                    break;
                }
                case LPReadMode::Generals: {
                    std::vector<std::string> line_tokens;
                    tokenize_line(line_view, &line_tokens);
                    for (auto &token : line_tokens) {
                        general_names.emplace_back(std::move(token));
                    }
                    break;
                }
                case LPReadMode::Binaries: {
                    std::vector<std::string> line_tokens;
                    tokenize_line(line_view, &line_tokens);
                    for (auto &token : line_tokens) {
                        binary_names.emplace_back(std::move(token));
                    }
                    break;
                }
                default: {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Unexpected content before objective section in LP "
                        "file: " +
                            std::string(line_view)));
                }
            }
        }

        if (!has_objective) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The LP file is missing an objective section "
                "(Minimize/Maximize)."));
        }

        if (!has_end) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The LP file is missing the End marker."));
        }

        this->parse_objective_tokens(objective_tokens);
        this->parse_constraint_tokens(constraint_tokens);

        for (const auto &line : bound_lines) {
            this->parse_bound_line(line);
        }

        for (const auto &name : general_names) {
            const int VARIABLE_ID = this->get_or_create_variable(name);
            m_mip_ptr->variables[VARIABLE_ID].type = MIPVariableType::Integer;
        }

        for (const auto &name : binary_names) {
            const int VARIABLE_ID     = this->get_or_create_variable(name);
            auto     &variable        = m_mip_ptr->variables[VARIABLE_ID];
            variable.type             = MIPVariableType::Integer;
            variable.is_bound_defined = true;
            if (!variable.is_fixed) {
                if (!m_bound_flags[VARIABLE_ID].has_explicit_lower) {
                    variable.integer_lower_bound    = 0;
                    variable.continuous_lower_bound = 0.0;
                }
                if (!m_bound_flags[VARIABLE_ID].has_explicit_upper) {
                    variable.integer_upper_bound    = 1;
                    variable.continuous_upper_bound = 1.0;
                }
            }
        }

        /**
         * Update is_bounded flag consistently.
         */
        for (auto &variable : m_mip_ptr->variables) {
            if (variable.type == MIPVariableType::Integer) {
                variable.is_bounded =
                    (variable.integer_lower_bound > constant::INT_HALF_MIN &&
                     variable.integer_upper_bound < constant::INT_HALF_MAX);
            } else {
                variable.is_bounded =
                    (!std::isinf(variable.continuous_lower_bound) &&
                     !std::isinf(variable.continuous_upper_bound));
            }
        }

        m_mip_ptr->setup_variable_name_to_index_map();
        m_mip_ptr->setup_constraint_name_to_index_map();
    }

    /*************************************************************************/
    inline void read(const std::string &a_FILE_NAME) {
        const std::string CONTENT = read_file_to_string(a_FILE_NAME, "LP");
        this->read_string(CONTENT);
    }

    /*************************************************************************/
    static inline void read(const std::string &a_FILE_NAME, MIP *a_mip_ptr) {
        LPReader reader(a_mip_ptr);
        reader.read(a_FILE_NAME);
    }

    /*************************************************************************/
    static inline void read_string(const std::string_view &a_CONTENT,
                                   MIP                    *a_mip_ptr) {
        LPReader reader(a_mip_ptr);
        reader.read_string(a_CONTENT);
    }
};
}  // namespace printemps::mip::lp
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
