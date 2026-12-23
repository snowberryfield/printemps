/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_LP_LP_WRITER_H__
#define PRINTEMPS_MIP_LP_LP_WRITER_H__

namespace printemps::mip::lp {
/*****************************************************************************/
class LPWriter {
   private:
    /*************************************************************************/
    static inline void append_linear_terms(
        std::ostringstream&                        a_oss,
        const std::vector<std::pair<int, double>>& a_SENSITIVITIES,
        const std::vector<MIPVariable>& a_VARIABLES, const double a_CONSTANT,
        const std::size_t a_INITIAL_LINE_LENGTH) {
        std::size_t line_length = a_INITIAL_LINE_LENGTH;
        bool        is_first    = true;

        for (const auto& sensitivity : a_SENSITIVITIES) {
            const double COEFFICIENT = sensitivity.second;
            if (std::fabs(COEFFICIENT) < constant::EPSILON_10) {
                continue;
            }

            const std::string VARIABLE_NAME =
                utility::delete_space(a_VARIABLES[sensitivity.first].name);
            const double ABS_COEFFICIENT = std::fabs(COEFFICIENT);
            const bool   IS_ONE =
                std::fabs(ABS_COEFFICIENT - 1.0) < constant::EPSILON_10;

            std::string term;
            if (is_first) {
                if (COEFFICIENT < 0.0) {
                    term = IS_ONE ? ("- " + VARIABLE_NAME)
                                  : ("- " + format_number(ABS_COEFFICIENT) +
                                     " " + VARIABLE_NAME);
                } else {
                    term = IS_ONE ? VARIABLE_NAME
                                  : (format_number(ABS_COEFFICIENT) + " " +
                                     VARIABLE_NAME);
                }
                is_first = false;
            } else {
                const char SIGN = (COEFFICIENT < 0.0) ? '-' : '+';
                term = IS_ONE ? (std::string(" ") + SIGN + " " + VARIABLE_NAME)
                              : (std::string(" ") + SIGN + " " +
                                 format_number(ABS_COEFFICIENT) + " " +
                                 VARIABLE_NAME);
            }

            if (line_length + term.size() > 80 && line_length > 2) {
                a_oss << "\n ";
                line_length = 1;
            }
            a_oss << term;
            line_length += term.size();
        }

        if (std::fabs(a_CONSTANT) >= constant::EPSILON_10) {
            const double ABS_CONSTANT = std::fabs(a_CONSTANT);
            std::string  constant_term;
            if (is_first) {
                constant_term = (a_CONSTANT < 0.0)
                                    ? ("- " + format_number(ABS_CONSTANT))
                                    : format_number(ABS_CONSTANT);
                is_first      = false;
            } else {
                const char SIGN = (a_CONSTANT < 0.0) ? '-' : '+';
                constant_term =
                    std::string(" ") + SIGN + " " + format_number(ABS_CONSTANT);
            }
            if (line_length + constant_term.size() > 80 && line_length > 2) {
                a_oss << "\n ";
            }
            a_oss << constant_term;
        }

        if (is_first) {
            a_oss << "0";
        }
    }

   public:
    /*************************************************************************/
    static inline std::string to_string(const MIP& a_MIP) {
        std::ostringstream oss;

        if (!a_MIP.name.empty()) {
            oss << "\\ Problem name: " << a_MIP.name << '\n';
        }

        /*********************************************************************/
        // Objective
        /*********************************************************************/
        oss << (a_MIP.objective.is_minimization ? "Minimize\n" : "Maximize\n");

        const std::string OBJECTIVE_PREFIX =
            a_MIP.objective.name.empty()
                ? " "
                : (" " + utility::delete_space(a_MIP.objective.name) + ": ");
        oss << OBJECTIVE_PREFIX;
        append_linear_terms(oss, a_MIP.objective.sensitivities, a_MIP.variables,
                            a_MIP.objective.constant, OBJECTIVE_PREFIX.size());
        oss << '\n';

        /*********************************************************************/
        // Subject To
        /*********************************************************************/
        oss << "Subject To\n";
        for (const auto& constraint : a_MIP.constraints) {
            const std::string PREFIX =
                constraint.name.empty()
                    ? " "
                    : (" " + utility::delete_space(constraint.name) + ": ");
            oss << PREFIX;
            append_linear_terms(oss, constraint.sensitivities, a_MIP.variables,
                                0.0, PREFIX.size());

            switch (constraint.sense) {
                case MIPConstraintSense::Less:
                    oss << " <= ";
                    break;
                case MIPConstraintSense::Equal:
                    oss << " = ";
                    break;
                case MIPConstraintSense::Greater:
                    oss << " >= ";
                    break;
                default:
                    break;
            }
            oss << format_number(constraint.rhs) << '\n';
        }

        /*********************************************************************/
        // Track which variables appear in objective or constraints
        /*********************************************************************/
        const int NUMBER_OF_VARIABLES =
            static_cast<int>(a_MIP.variables.size());
        std::vector<bool> is_referenced(NUMBER_OF_VARIABLES, false);
        for (const auto& sensitivity : a_MIP.objective.sensitivities) {
            if (std::fabs(sensitivity.second) >= constant::EPSILON_10) {
                is_referenced[sensitivity.first] = true;
            }
        }
        for (const auto& constraint : a_MIP.constraints) {
            for (const auto& sensitivity : constraint.sensitivities) {
                if (std::fabs(sensitivity.second) >= constant::EPSILON_10) {
                    is_referenced[sensitivity.first] = true;
                }
            }
        }

        /*********************************************************************/
        // Bounds, Generals, Binaries
        /*********************************************************************/
        std::vector<std::string> bound_lines;
        std::vector<std::string> general_variables;
        std::vector<std::string> binary_variables;

        for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
            const auto&       VARIABLE = a_MIP.variables[i];
            const std::string VARIABLE_NAME =
                utility::delete_space(VARIABLE.name);

            if (VARIABLE.is_fixed) {
                const double FIXED_VALUE =
                    (VARIABLE.type == MIPVariableType::Integer)
                        ? static_cast<double>(VARIABLE.integer_fixed_value)
                        : VARIABLE.continuous_fixed_value;
                bound_lines.emplace_back(" " + VARIABLE_NAME + " = " +
                                         format_number(FIXED_VALUE));
                if (VARIABLE.type == MIPVariableType::Integer) {
                    general_variables.emplace_back(VARIABLE_NAME);
                }
                continue;
            }

            if (VARIABLE.type == MIPVariableType::Integer) {
                const int LOWER_BOUND = VARIABLE.integer_lower_bound;
                const int UPPER_BOUND = VARIABLE.integer_upper_bound;

                if (LOWER_BOUND == 0 && UPPER_BOUND == 1) {
                    binary_variables.emplace_back(VARIABLE_NAME);
                    continue;
                }

                general_variables.emplace_back(VARIABLE_NAME);

                const bool IS_LOWER_BOUND_INF =
                    (LOWER_BOUND <= constant::INT_HALF_MIN);
                const bool IS_UPPER_BOUND_INF =
                    (UPPER_BOUND >= constant::INT_HALF_MAX);

                if (IS_LOWER_BOUND_INF && IS_UPPER_BOUND_INF) {
                    bound_lines.emplace_back(" " + VARIABLE_NAME + " free");
                } else if (IS_LOWER_BOUND_INF) {
                    bound_lines.emplace_back(
                        " -inf <= " + VARIABLE_NAME +
                        " <= " + std::to_string(UPPER_BOUND));
                } else if (IS_UPPER_BOUND_INF) {
                    if (LOWER_BOUND != 0) {
                        bound_lines.emplace_back(" " +
                                                 std::to_string(LOWER_BOUND) +
                                                 " <= " + VARIABLE_NAME);
                    }
                } else {
                    bound_lines.emplace_back(" " + std::to_string(LOWER_BOUND) +
                                             " <= " + VARIABLE_NAME + " <= " +
                                             std::to_string(UPPER_BOUND));
                }
            } else {
                const double LOWER_BOUND = VARIABLE.continuous_lower_bound;
                const double UPPER_BOUND = VARIABLE.continuous_upper_bound;
                const bool   IS_LOWER_BOUND_INF =
                    std::isinf(LOWER_BOUND) || LOWER_BOUND <= -HUGE_VAL;
                const bool IS_UPPER_BOUND_INF =
                    std::isinf(UPPER_BOUND) || UPPER_BOUND >= HUGE_VAL;

                if (IS_LOWER_BOUND_INF && IS_UPPER_BOUND_INF) {
                    bound_lines.emplace_back(" " + VARIABLE_NAME + " free");
                } else if (IS_LOWER_BOUND_INF) {
                    bound_lines.emplace_back(
                        " -inf <= " + VARIABLE_NAME +
                        " <= " + format_number(UPPER_BOUND));
                } else if (IS_UPPER_BOUND_INF) {
                    if (std::fabs(LOWER_BOUND) >= constant::EPSILON_10 ||
                        !is_referenced[i]) {
                        bound_lines.emplace_back(" " +
                                                 format_number(LOWER_BOUND) +
                                                 " <= " + VARIABLE_NAME);
                    }
                } else {
                    bound_lines.emplace_back(" " + format_number(LOWER_BOUND) +
                                             " <= " + VARIABLE_NAME + " <= " +
                                             format_number(UPPER_BOUND));
                }
            }
        }

        if (!bound_lines.empty()) {
            oss << "Bounds\n";
            for (const auto& line : bound_lines) {
                oss << line << '\n';
            }
        }

        if (!general_variables.empty()) {
            oss << "Generals\n";
            std::size_t line_length = 0;
            for (const auto& name : general_variables) {
                if (line_length + name.size() + 1 > 80 && line_length > 0) {
                    oss << '\n';
                    line_length = 0;
                }
                oss << ' ' << name;
                line_length += name.size() + 1;
            }
            oss << '\n';
        }

        if (!binary_variables.empty()) {
            oss << "Binaries\n";
            std::size_t line_length = 0;
            for (const auto& name : binary_variables) {
                if (line_length + name.size() + 1 > 80 && line_length > 0) {
                    oss << '\n';
                    line_length = 0;
                }
                oss << ' ' << name;
                line_length += name.size() + 1;
            }
            oss << '\n';
        }

        /*********************************************************************/
        // End
        /*********************************************************************/
        oss << "End\n";

        return oss.str();
    }

    /*************************************************************************/
    static inline void write(const std::string& a_FILE_NAME, const MIP& a_MIP) {
        std::ofstream ofs(a_FILE_NAME);
        if (!ofs) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Cannot open the specified LP file for writing: " +
                    a_FILE_NAME));
        }
        ofs << to_string(a_MIP);
        ofs.close();
    }
};
}  // namespace printemps::mip::lp
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
