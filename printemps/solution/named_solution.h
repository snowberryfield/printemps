/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLUTION_NAMED_SOLUTION_H__
#define PRINTEMPS_SOLUTION_NAMED_SOLUTION_H__

#include "../solver/termination_status.h"

namespace printemps::solution {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class NamedSolution {
    friend class model::Model<T_Variable, T_Expression>;
    friend class model_handler::StateExporter<T_Variable, T_Expression>;

   private:
    std::unordered_map<std::string, multi_array::ValueProxy<T_Variable>>
        m_variable_value_proxies;
    std::unordered_map<std::string, multi_array::ValueProxy<T_Expression>>
        m_expression_value_proxies;
    std::unordered_map<std::string, multi_array::ValueProxy<T_Expression>>
        m_constraint_value_proxies;
    std::unordered_map<std::string, multi_array::ValueProxy<T_Expression>>
        m_violation_value_proxies;

    std::string               m_name;
    int                       m_number_of_variables;
    int                       m_number_of_constraints;
    T_Expression              m_objective;
    T_Expression              m_total_violation;
    double                    m_global_augmented_objective;
    bool                      m_is_feasible;
    solver::TerminationStatus m_termination_status;
    bool                      m_is_proven_infeasible;

   public:
    /*************************************************************************/
    NamedSolution(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_variable_value_proxies.clear();
        m_expression_value_proxies.clear();
        m_constraint_value_proxies.clear();
        m_violation_value_proxies.clear();

        m_name                       = "";
        m_number_of_variables        = 0;
        m_number_of_constraints      = 0;
        m_objective                  = 0;
        m_total_violation            = 0;
        m_global_augmented_objective = 0.0;
        m_is_feasible                = false;
        m_termination_status         = solver::TerminationStatus::UNKNOWN;
        m_is_proven_infeasible       = false;
    }

    /*************************************************************************/
    inline void print_variable_values(void) const {
        print_values(m_variable_value_proxies, "variable");
    }

    /*************************************************************************/
    inline void print_expression_values(void) const {
        print_values(m_expression_value_proxies, "expression");
    }

    /*************************************************************************/
    inline void print_constraint_values(void) const {
        print_values(m_constraint_value_proxies, "constraint");
    }

    /*************************************************************************/
    inline void print_violation_values(void) const {
        print_values(m_violation_value_proxies, "violation");
    }

    /*************************************************************************/
    inline void write_json_by_name(const std::string& a_FILE_NAME) const {
        utility::json::JSONObject object;

        // Summary
        object.emplace_back("version", constant::VERSION);
        object.emplace_back("name", m_name);
        object.emplace_back("number_of_variables", m_number_of_variables);
        object.emplace_back("number_of_constraints", m_number_of_constraints);
        object.emplace_back("is_found_feasible_solution", m_is_feasible);
        object.emplace_back(
            "termination_status",
            solver::TerminationStatusInverseMap.at(m_termination_status));

        if (m_is_proven_infeasible) {
            object.emplace_back("objective", std::any());
            object.emplace_back("total_violation", std::any());
            object.emplace_back("variables", std::any());
            object.emplace_back("expressions", std::any());
            object.emplace_back("constraints", std::any());
            object.emplace_back("violations", std::any());
        } else {
            object.emplace_back("objective", m_objective);
            object.emplace_back("total_violation", m_total_violation);

            /// Decision variables
            object.emplace_back(
                "variables",  //
                multi_array::create_json_object(m_variable_value_proxies));

            /// Expressions
            object.emplace_back(
                "expressions",  //
                multi_array::create_json_object(m_expression_value_proxies));

            /// Constraints
            object.emplace_back(
                "constraints",  //
                multi_array::create_json_object(m_constraint_value_proxies));

            /// Violations
            object.emplace_back(
                "violations",  //
                multi_array::create_json_object(m_violation_value_proxies));
        }

        utility::json::write_json_object(object, a_FILE_NAME);
    }

    /*************************************************************************/
    inline void write_json_by_array(const std::string& a_FILE_NAME) const {
        utility::json::JSONObject object;

        // Summary
        object.emplace_back("version", constant::VERSION);
        object.emplace_back("name", m_name);
        object.emplace_back("number_of_variables", m_number_of_variables);
        object.emplace_back("number_of_constraints", m_number_of_constraints);
        object.emplace_back("is_found_feasible_solution", m_is_feasible);
        object.emplace_back(
            "termination_status",
            solver::TerminationStatusInverseMap.at(m_termination_status));

        if (m_is_proven_infeasible) {
            object.emplace_back("objective", std::any());
            object.emplace_back("total_violation", std::any());
            object.emplace_back("variables", std::any());
            object.emplace_back("expressions", std::any());
            object.emplace_back("constraints", std::any());
            object.emplace_back("violations", std::any());
        } else {
            object.emplace_back("objective", m_objective);
            object.emplace_back("total_violation", m_total_violation);

            /// Decision variables
            object.emplace_back(
                "variables",  //
                multi_array::create_json_array(m_variable_value_proxies));

            /// Expressions
            object.emplace_back(
                "expressions",  //
                multi_array::create_json_array(m_expression_value_proxies));

            /// Constraints
            object.emplace_back(
                "constraints",  //
                multi_array::create_json_array(m_constraint_value_proxies));

            /// Violations
            object.emplace_back(
                "violations",  //
                multi_array::create_json_array(m_violation_value_proxies));
        }

        utility::json::write_json_object(object, a_FILE_NAME);
    }

    /*************************************************************************/
    inline void write_solution(const std::string& a_FILE_NAME) const {
        std::ofstream ofs(a_FILE_NAME.c_str());

        if (m_is_proven_infeasible) {
            ofs << "=infeasible=\n";
            ofs.close();
            return;
        }

        if (m_is_feasible) {
            ofs << "=obj= " << utility::to_string(m_objective, "%.10e") << '\n';
        } else {
            ofs << "=infeas=\n";
        }
        for (const auto& item : m_variable_value_proxies) {
            const auto& PROXY              = item.second;
            int         number_of_elements = PROXY.number_of_elements();
            for (int i = 0; i < number_of_elements; i++) {
                ofs << PROXY.flat_indexed_names(i) << " "
                    << PROXY.flat_indexed_values(i) << '\n';
            }
        }

        ofs.close();
    }

    /*************************************************************************/
    inline const std::unordered_map<std::string,
                                    multi_array::ValueProxy<T_Variable>>&
    variables(void) const {
        return m_variable_value_proxies;
    }

    /*************************************************************************/
    inline const multi_array::ValueProxy<T_Variable>& variables(
        const std::string& a_NAME) const {
        return m_variable_value_proxies.at(a_NAME);
    }

    /*************************************************************************/
    inline const std::unordered_map<std::string,
                                    multi_array::ValueProxy<T_Expression>>&
    expressions(void) const {
        return m_expression_value_proxies;
    }

    /*************************************************************************/
    inline const multi_array::ValueProxy<T_Expression>& expressions(
        const std::string& a_NAME) const {
        return m_expression_value_proxies.at(a_NAME);
    }

    /*************************************************************************/
    inline const std::unordered_map<std::string,
                                    multi_array::ValueProxy<T_Expression>>&
    constraints(void) const {
        return m_constraint_value_proxies;
    }

    /*************************************************************************/
    inline const multi_array::ValueProxy<T_Expression>& constraints(
        const std::string& a_NAME) const {
        return m_constraint_value_proxies.at(a_NAME);
    }

    /*************************************************************************/
    inline const std::unordered_map<std::string,
                                    multi_array::ValueProxy<T_Expression>>&
    violations(void) const {
        return m_violation_value_proxies;
    }

    /*************************************************************************/
    inline const multi_array::ValueProxy<T_Expression>& violations(
        const std::string& a_NAME) const {
        return m_violation_value_proxies.at(a_NAME);
    }

    /*************************************************************************/
    inline const std::string& name(void) const {
        return m_name;
    }

    /*************************************************************************/
    inline int number_of_variables(void) const {
        return m_number_of_variables;
    }

    /*************************************************************************/
    inline int number_of_constraints(void) const {
        return m_number_of_constraints;
    }

    /*************************************************************************/
    inline T_Expression objective(void) const {
        return m_objective;
    }

    /*************************************************************************/
    inline T_Expression total_violation(void) const {
        return m_total_violation;
    }

    /*************************************************************************/
    inline bool is_feasible(void) const {
        return m_is_feasible;
    }

    /*************************************************************************/
    inline solver::TerminationStatus termination_status(void) const noexcept {
        return m_termination_status;
    }

    /*************************************************************************/
    inline void set_termination_status(
        const solver::TerminationStatus a_TERMINATION_STATUS) noexcept {
        m_termination_status = a_TERMINATION_STATUS;
    }

    /*************************************************************************/
    inline bool is_proven_infeasible(void) const {
        return m_is_proven_infeasible;
    }

    /*************************************************************************/
    inline void set_is_proven_infeasible(const bool a_IS_PROVEN_INFEASIBLE) {
        m_is_proven_infeasible = a_IS_PROVEN_INFEASIBLE;
    }
};
using IPNamedSolution = NamedSolution<int, double>;
}  // namespace printemps::solution
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
