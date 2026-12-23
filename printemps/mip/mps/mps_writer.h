/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_MPS_MPS_WRITER_H__
#define PRINTEMPS_MIP_MPS_MPS_WRITER_H__

namespace printemps::mip::mps {
/*****************************************************************************/
class MPSWriter {
   public:
    /*************************************************************************/
    static inline std::string to_string(const MIP& a_MIP) {
        std::ostringstream oss;

        const std::string MODEL_NAME =
            a_MIP.name.empty() ? "untitled" : utility::delete_space(a_MIP.name);
        const std::string OBJECTIVE_NAME =
            a_MIP.objective.name.empty()
                ? "obj"
                : utility::delete_space(a_MIP.objective.name);

        /*********************************************************************/
        // NAME & OBJSENSE
        /*********************************************************************/
        oss << "NAME          " << MODEL_NAME << '\n';
        oss << "OBJSENSE\n";
        oss << " " << (a_MIP.objective.is_minimization ? "MIN" : "MAX") << '\n';

        /*********************************************************************/
        // ROWS
        /*********************************************************************/
        oss << "ROWS\n";
        oss << " N  " << OBJECTIVE_NAME << '\n';
        for (const auto& constraint : a_MIP.constraints) {
            const std::string CONSTRAINT_NAME =
                utility::delete_space(constraint.name);
            switch (constraint.sense) {
                case MIPConstraintSense::Equal:
                    oss << " E  " << CONSTRAINT_NAME << '\n';
                    break;
                case MIPConstraintSense::Less:
                    oss << " L  " << CONSTRAINT_NAME << '\n';
                    break;
                case MIPConstraintSense::Greater:
                    oss << " G  " << CONSTRAINT_NAME << '\n';
                    break;
                default:
                    break;
            }
        }

        /*********************************************************************/
        // COLUMNS
        /*********************************************************************/
        const int NUMBER_OF_VARIABLES =
            static_cast<int>(a_MIP.variables.size());

        std::vector<std::vector<std::pair<std::string, double>>> column_entries(
            NUMBER_OF_VARIABLES);

        for (const auto& sensitivity : a_MIP.objective.sensitivities) {
            if (std::fabs(sensitivity.second) > constant::EPSILON_10) {
                column_entries[sensitivity.first].emplace_back(
                    OBJECTIVE_NAME, sensitivity.second);
            }
        }

        for (const auto& constraint : a_MIP.constraints) {
            const std::string CONSTRAINT_NAME =
                utility::delete_space(constraint.name);
            for (const auto& sensitivity : constraint.sensitivities) {
                if (std::fabs(sensitivity.second) > constant::EPSILON_10) {
                    column_entries[sensitivity.first].emplace_back(
                        CONSTRAINT_NAME, sensitivity.second);
                }
            }
        }

        oss << "COLUMNS\n";
        bool in_integer_section = false;
        int  marker_index       = 0;

        for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
            const auto& VARIABLE  = a_MIP.variables[i];
            const bool IS_INTEGER = (VARIABLE.type == MIPVariableType::Integer);

            if (IS_INTEGER && !in_integer_section) {
                oss << "    MARK" << std::setw(4) << std::setfill('0')
                    << marker_index++ << std::setfill(' ')
                    << "    'MARKER'    'INTORG'\n";
                in_integer_section = true;
            } else if (!IS_INTEGER && in_integer_section) {
                oss << "    MARK" << std::setw(4) << std::setfill('0')
                    << marker_index++ << std::setfill(' ')
                    << "    'MARKER'    'INTEND'\n";
                in_integer_section = false;
            }

            const std::string VARIABLE_NAME =
                utility::delete_space(VARIABLE.name);
            if (column_entries[i].empty()) {
                oss << "    " << VARIABLE_NAME << "    " << OBJECTIVE_NAME
                    << "    0\n";
            } else {
                for (const auto& entry : column_entries[i]) {
                    oss << "    " << VARIABLE_NAME << "    " << entry.first
                        << "    " << format_number(entry.second) << '\n';
                }
            }
        }

        if (in_integer_section) {
            oss << "    MARK" << std::setw(4) << std::setfill('0')
                << marker_index++ << std::setfill(' ')
                << "    'MARKER'    'INTEND'\n";
        }

        /*********************************************************************/
        // RHS
        /*********************************************************************/
        oss << "RHS\n";
        if (std::fabs(a_MIP.objective.constant) > constant::EPSILON_10) {
            oss << "    rhs    " << OBJECTIVE_NAME << "    "
                << format_number(-a_MIP.objective.constant) << '\n';
        }
        for (const auto& constraint : a_MIP.constraints) {
            const std::string CONSTRAINT_NAME =
                utility::delete_space(constraint.name);
            oss << "    rhs    " << CONSTRAINT_NAME << "    "
                << format_number(constraint.rhs) << '\n';
        }

        /*********************************************************************/
        // BOUNDS
        /*********************************************************************/
        oss << "BOUNDS\n";
        for (const auto& variable : a_MIP.variables) {
            const std::string VARIABLE_NAME =
                utility::delete_space(variable.name);

            if (variable.is_fixed) {
                const double FIXED_VALUE =
                    (variable.type == MIPVariableType::Integer)
                        ? static_cast<double>(variable.integer_fixed_value)
                        : variable.continuous_fixed_value;
                oss << " FX bnd       " << VARIABLE_NAME << "    "
                    << format_number(FIXED_VALUE) << '\n';
                continue;
            }

            if (variable.type == MIPVariableType::Integer) {
                const int LOWER_BOUND = variable.integer_lower_bound;
                const int UPPER_BOUND = variable.integer_upper_bound;

                if (LOWER_BOUND == 0 && UPPER_BOUND == 1) {
                    oss << " BV bnd       " << VARIABLE_NAME << '\n';
                } else if (LOWER_BOUND <= constant::INT_HALF_MIN &&
                           UPPER_BOUND >= constant::INT_HALF_MAX) {
                    oss << " FR bnd       " << VARIABLE_NAME << '\n';
                } else if (LOWER_BOUND <= constant::INT_HALF_MIN &&
                           UPPER_BOUND == 0) {
                    oss << " MI bnd       " << VARIABLE_NAME << '\n';
                } else if (LOWER_BOUND == 0 &&
                           UPPER_BOUND >= constant::INT_HALF_MAX) {
                    oss << " PL bnd       " << VARIABLE_NAME << '\n';
                } else {
                    if (LOWER_BOUND <= constant::INT_HALF_MIN) {
                        oss << " MI bnd       " << VARIABLE_NAME << '\n';
                    } else {
                        oss << " LI bnd       " << VARIABLE_NAME << "    "
                            << LOWER_BOUND << '\n';
                    }
                    if (UPPER_BOUND < constant::INT_HALF_MAX) {
                        oss << " UI bnd       " << VARIABLE_NAME << "    "
                            << UPPER_BOUND << '\n';
                    }
                }
            } else {
                const double LOWER_BOUND = variable.continuous_lower_bound;
                const double UPPER_BOUND = variable.continuous_upper_bound;
                const bool   HAS_LOWER_BOUND =
                    !std::isinf(LOWER_BOUND) && LOWER_BOUND > -HUGE_VAL;
                const bool HAS_UPPER_BOUND =
                    !std::isinf(UPPER_BOUND) && UPPER_BOUND < HUGE_VAL;

                if (!HAS_LOWER_BOUND && !HAS_UPPER_BOUND) {
                    oss << " FR bnd       " << VARIABLE_NAME << '\n';
                } else if (!HAS_LOWER_BOUND &&
                           std::fabs(UPPER_BOUND) < constant::EPSILON_10) {
                    oss << " MI bnd       " << VARIABLE_NAME << '\n';
                } else {
                    if (!HAS_LOWER_BOUND) {
                        oss << " MI bnd       " << VARIABLE_NAME << '\n';
                    } else if (std::fabs(LOWER_BOUND) >= constant::EPSILON_10) {
                        oss << " LO bnd       " << VARIABLE_NAME << "    "
                            << format_number(LOWER_BOUND) << '\n';
                    }
                    if (HAS_UPPER_BOUND) {
                        oss << " UP bnd       " << VARIABLE_NAME << "    "
                            << format_number(UPPER_BOUND) << '\n';
                    }
                }
            }
        }

        /*********************************************************************/
        // ENDATA
        /*********************************************************************/
        oss << "ENDATA\n";

        return oss.str();
    }

    /*************************************************************************/
    static inline void write(const std::string& a_FILE_NAME, const MIP& a_MIP) {
        std::ofstream ofs(a_FILE_NAME);
        if (!ofs) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Cannot open the specified MPS file for writing: " +
                    a_FILE_NAME));
        }
        ofs << to_string(a_MIP);
        ofs.close();
    }
};
}  // namespace printemps::mip::mps
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
