/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLUTION_SOLUTION_ARCHIVE_H__
#define PRINTEMPS_SOLUTION_SOLUTION_ARCHIVE_H__

namespace printemps::solution {
/*****************************************************************************/
enum class SortMode { Off, Ascending, Descending };

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class SolutionArchive {
   private:
    int      m_max_size;
    SortMode m_sort_mode;
    std::vector<SparseSolution<T_Variable, T_Expression>>  //
        m_solutions;

    std::string m_name;
    int         m_number_of_variables;
    int         m_number_of_constraints;

    bool m_has_feasible_solution;

   public:
    /*************************************************************************/
    SolutionArchive(void) {
        this->initialize();
    }

    /*************************************************************************/
    SolutionArchive(const int          a_MAX_SIZE,             //
                    const SortMode     a_SORT_MODE,            //
                    const std::string& a_NAME,                 //
                    const int          a_NUMBER_OF_VARIABLES,  //
                    const int          a_NUMBER_OF_CONSTRAINTS) {
        this->setup(a_MAX_SIZE,             //
                    a_SORT_MODE,            //
                    a_NAME,                 //
                    a_NUMBER_OF_VARIABLES,  //
                    a_NUMBER_OF_CONSTRAINTS);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_max_size  = 0;
        m_sort_mode = SortMode::Off;
        m_solutions.clear();
        m_name                  = "";
        m_number_of_variables   = 0;
        m_number_of_constraints = 0;
        m_has_feasible_solution = false;
    }

    /*************************************************************************/
    inline void setup(const int          a_MAX_SIZE,             //
                      const SortMode     a_SORT_MODE,            //
                      const std::string& a_NAME,                 //
                      const int          a_NUMBER_OF_VARIABLES,  //
                      const int          a_NUMBER_OF_CONSTRAINTS) {
        m_max_size  = a_MAX_SIZE;
        m_sort_mode = a_SORT_MODE;
        m_solutions.clear();
        m_name                  = a_NAME;
        m_number_of_variables   = a_NUMBER_OF_VARIABLES;
        m_number_of_constraints = a_NUMBER_OF_CONSTRAINTS;
    }

    /*************************************************************************/
    inline void push(
        const SparseSolution<T_Variable, T_Expression>& a_SOLUTION) {
        std::vector<SparseSolution<T_Variable, T_Expression>> solutions = {
            a_SOLUTION};
        this->push(solutions);
    }

    /*************************************************************************/
    inline void push(
        const std::vector<SparseSolution<T_Variable, T_Expression>>&
            a_SOLUTIONS) {
        auto& solutions = m_solutions;
        solutions.insert(solutions.end(), a_SOLUTIONS.begin(),
                         a_SOLUTIONS.end());

        switch (m_sort_mode) {
            case SortMode::Ascending: {
                std::stable_sort(solutions.begin(), solutions.end(),
                                 [](const auto& a_LHS, const auto& a_RHS) {
                                     return a_LHS.objective < a_RHS.objective;
                                 });
                break;
            }
            case SortMode::Descending: {
                std::stable_sort(solutions.begin(), solutions.end(),
                                 [](const auto& a_LHS, const auto& a_RHS) {
                                     return a_LHS.objective > a_RHS.objective;
                                 });
                break;
            }
            default: {
                /** nothing to do */
            }
        }

        std::vector<SparseSolution<T_Variable, T_Expression>> unique_solutions;
        unique_solutions.reserve(solutions.size());
        for (auto&& sol : solutions) {
            bool is_duplicate = false;
            for (const auto& existing : unique_solutions) {
                if (!existing.dense_variables.empty() &&
                    existing.dense_variables.size() ==
                        sol.dense_variables.size()) {
                    if (existing.dense_variables == sol.dense_variables) {
                        is_duplicate = true;
                        break;
                    }
                } else if (existing.variables == sol.variables) {
                    is_duplicate = true;
                    break;
                }
            }
            if (!is_duplicate) {
                unique_solutions.push_back(std::move(sol));
            }
        }
        solutions = std::move(unique_solutions);

        const int SOLUTIONS_SIZE = static_cast<int>(solutions.size());
        if (m_max_size > 0 && SOLUTIONS_SIZE > m_max_size) {
            if (m_sort_mode == SortMode::Ascending ||
                m_sort_mode == SortMode::Descending) {
                solutions.resize(m_max_size);
            } else {
                solutions.erase(
                    solutions.begin(),
                    solutions.begin() + SOLUTIONS_SIZE - m_max_size);
            }
        }
    }

    /*************************************************************************/
    inline void remove_infeasible_solutions(void) {
        m_solutions.erase(std::remove_if(m_solutions.begin(), m_solutions.end(),
                                         [](const auto& a_SOLUTION) {
                                             return !a_SOLUTION.is_feasible;
                                         }),
                          m_solutions.end());
    }

    /*************************************************************************/
    inline int size(void) const {
        return m_solutions.size();
    }

    /*************************************************************************/
    inline int max_size(void) const {
        return m_max_size;
    }

    /*************************************************************************/
    inline SortMode sort_mode(void) const {
        return m_sort_mode;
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
    inline const std::vector<SparseSolution<T_Variable, T_Expression>>&
    solutions(void) const {
        return m_solutions;
    }

    /*************************************************************************/
    inline bool update_has_feasible_solution(void) {
        for (const auto& solution : m_solutions) {
            if (solution.is_feasible) {
                m_has_feasible_solution = true;
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool update_has_feasible_solution(
        const std::vector<SparseSolution<T_Variable, T_Expression>>&
            a_SOLUTIONS) {
        for (const auto& solution : a_SOLUTIONS) {
            if (solution.is_feasible) {
                m_has_feasible_solution = true;
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_feasible_solution(void) const {
        return m_has_feasible_solution;
    }

    /*************************************************************************/
    inline void write_solutions_json(const std::string& a_FILE_NAME) const {
        utility::json::JSONObject object;

        // Summary
        object.emplace_back("version", constant::VERSION);
        object.emplace_back("name", m_name);
        object.emplace_back("number_of_variables", m_number_of_variables);
        object.emplace_back("number_of_constraints", m_number_of_constraints);

        /// Solutions
        utility::json::JSONArray solution_array;

        for (const auto& solution : m_solutions) {
            utility::json::JSONObject solution_object;
            solution_object.emplace_back("is_feasible", solution.is_feasible);
            solution_object.emplace_back("objective", solution.objective);
            solution_object.emplace_back("total_violation",
                                         solution.total_violation);

            utility::json::JSONObject variable_object;

            for (const auto& variable : solution.variables) {
                variable_object.emplace_back(variable.first, variable.second);
            }
            solution_object.emplace_back("variables", variable_object);
            solution_array.emplace_back(solution_object);
        }
        object.emplace_back("solutions", solution_array);
        utility::json::write_json_object(object, a_FILE_NAME);
    }
};
}  // namespace printemps::solution

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
