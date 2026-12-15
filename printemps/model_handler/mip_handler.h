/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_HANDLER_MIP_HANDLER_H__
#define PRINTEMPS_MODEL_HANDLER_MIP_HANDLER_H__

namespace printemps::model_handler {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class MIPHandler {
   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    MIPHandler(void) {
        this->initialize();
    }

    /*************************************************************************/
    explicit MIPHandler(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(
        model::Model<T_Variable, T_Expression> *a_model_ptr) noexcept {
        this->initialize();
        m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    void import(const mip::MIP &a_MIP, const bool a_ACCEPT_CONTINUOUS) {
        auto &model = *m_model_ptr;

        const int NUMBER_OF_VARIABLES =
            static_cast<int>(a_MIP.variables.size());
        auto &variable_proxy = model.component_creator().create_variables(
            "variables", NUMBER_OF_VARIABLES);

        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            variable_ptrs(NUMBER_OF_VARIABLES);

        /**
         * Set up variables.
         */
        for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
            const auto &VARIABLE      = a_MIP.variables[i];
            const auto &VARIABLE_NAME = VARIABLE.name;

            if (VARIABLE.type == mip::MIPVariableType::Continuous) {
                if (a_ACCEPT_CONTINUOUS) {
                    utility::print_warning(
                        "The continuous variable " + VARIABLE_NAME +
                            " will be regarded as an integer variable.",
                        true);
                } else {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "The MIP file includes continuous variables. "
                        "Use --accept-continuous (or set "
                        "accept_continuous_variables = true) to treat them as "
                        "integer variables."));
                }
            }

            variable_proxy(i).set_bound(VARIABLE.integer_lower_bound,
                                        VARIABLE.integer_upper_bound);

            if (VARIABLE.is_fixed) {
                variable_proxy(i).fix_by(VARIABLE.integer_fixed_value);
            }

            variable_proxy(i).set_name(VARIABLE_NAME);
            variable_ptrs[i] = &variable_proxy(i);
        }

        /**
         * Set up constraints.
         */
        const int NUMBER_OF_CONSTRAINTS =
            static_cast<int>(a_MIP.constraints.size());
        auto &constraint_proxy = model.component_creator().create_constraints(
            "constraints", NUMBER_OF_CONSTRAINTS);

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            const auto &CONSTRAINT      = a_MIP.constraints[i];
            const auto &CONSTRAINT_NAME = CONSTRAINT.name;
            auto        expression =
                model_component::Expression<T_Variable,
                                            T_Expression>::create_instance();

            std::unordered_map<
                model_component::Variable<T_Variable, T_Expression> *,
                T_Expression>
                expression_sensitivities;
            expression_sensitivities.reserve(CONSTRAINT.sensitivities.size());
            for (const auto &sensitivity : CONSTRAINT.sensitivities) {
                const int          VARIABLE_ID = sensitivity.first;
                const T_Expression COEFFICIENT =
                    static_cast<T_Expression>(sensitivity.second);
                expression_sensitivities[variable_ptrs[VARIABLE_ID]] +=
                    COEFFICIENT;
            }
            expression.set_sensitivities(expression_sensitivities);

            switch (CONSTRAINT.sense) {
                case mip::MIPConstraintSense::Less: {
                    constraint_proxy(i) = (expression <= CONSTRAINT.rhs);
                    break;
                }

                case mip::MIPConstraintSense::Equal: {
                    constraint_proxy(i) = (expression == CONSTRAINT.rhs);
                    break;
                }

                case mip::MIPConstraintSense::Greater: {
                    constraint_proxy(i) = (expression >= CONSTRAINT.rhs);
                    break;
                }
            }
            constraint_proxy(i).set_name(CONSTRAINT_NAME);
        }

        /**
         * Set up the objective function.
         */
        auto objective =
            model_component::Expression<T_Variable,
                                        T_Expression>::create_instance();
        std::unordered_map<
            model_component::Variable<T_Variable, T_Expression> *, T_Expression>
            objective_sensitivities;
        objective_sensitivities.reserve(a_MIP.objective.sensitivities.size());
        for (const auto &sensitivity : a_MIP.objective.sensitivities) {
            const int          VARIABLE_ID = sensitivity.first;
            const T_Expression COEFFICIENT =
                static_cast<T_Expression>(sensitivity.second);
            objective_sensitivities[variable_ptrs[VARIABLE_ID]] += COEFFICIENT;
        }
        objective.set_sensitivities(objective_sensitivities);
        if (std::fabs(a_MIP.objective.constant) >= constant::EPSILON_10) {
            objective += static_cast<T_Expression>(a_MIP.objective.constant);
        }

        if (a_MIP.objective.is_minimization) {
            model.minimize(objective);
        } else {
            model.maximize(objective);
        }
    }

    /*************************************************************************/
    mip::MIP export_mip(
        const bool a_INCLUDE_DISABLED_CONSTRAINTS = false) const {
        auto &model = *m_model_ptr;

        /**
         * Ensure unique names for all variables and constraints.
         */
        model.builder().setup_unique_names();

        mip::MIP mip_data;
        mip_data.name                      = model.name();
        mip_data.objective.is_minimization = model.is_minimization();
        mip_data.objective.name            = "obj";

        /**
         * Export variables and map variable pointers to indices.
         */
        std::unordered_map<
            const model_component::Variable<T_Variable, T_Expression> *, int>
            variable_ptr_to_index;

        for (const auto &proxy : model.variable_proxies()) {
            for (const auto &variable : proxy.flat_indexed_variables()) {
                const int INDEX = static_cast<int>(mip_data.variables.size());
                variable_ptr_to_index.emplace(&variable, INDEX);

                mip_data.variables.emplace_back();
                auto &mip_variable = mip_data.variables.back();
                mip_variable.type  = mip::MIPVariableType::Integer;
                mip_variable.name  = utility::delete_space(variable.name());

                mip_variable.is_bound_defined    = true;
                mip_variable.integer_lower_bound = variable.lower_bound();
                mip_variable.integer_upper_bound = variable.upper_bound();
                mip_variable.continuous_lower_bound =
                    static_cast<double>(variable.lower_bound());
                mip_variable.continuous_upper_bound =
                    static_cast<double>(variable.upper_bound());
                mip_variable.is_bounded =
                    (variable.lower_bound() > constant::INT_HALF_MIN &&
                     variable.upper_bound() < constant::INT_HALF_MAX);

                if (variable.is_fixed()) {
                    mip_variable.is_fixed            = true;
                    mip_variable.integer_fixed_value = variable.value();
                    mip_variable.continuous_fixed_value =
                        static_cast<double>(variable.value());
                    mip_variable.integer_lower_bound = variable.value();
                    mip_variable.integer_upper_bound = variable.value();
                    mip_variable.continuous_lower_bound =
                        static_cast<double>(variable.value());
                    mip_variable.continuous_upper_bound =
                        static_cast<double>(variable.value());
                }

                mip_data.variable_names.emplace_back(mip_variable.name);
            }
        }

        /**
         * Export objective function (sorted by variable index for
         * deterministic output).
         */
        const auto &OBJ_EXPRESSION = model.objective().expression();
        mip_data.objective.constant =
            static_cast<double>(OBJ_EXPRESSION.constant_value());

        for (const auto &sensitivity : OBJ_EXPRESSION.sensitivities()) {
            const double COEFFICIENT = static_cast<double>(sensitivity.second);
            if (std::fabs(COEFFICIENT) < constant::EPSILON_10) {
                continue;
            }
            auto it = variable_ptr_to_index.find(sensitivity.first);
            if (it != variable_ptr_to_index.end()) {
                mip_data.objective.sensitivities.emplace_back(it->second,
                                                              COEFFICIENT);
            }
        }
        std::sort(mip_data.objective.sensitivities.begin(),
                  mip_data.objective.sensitivities.end(),
                  [](const auto &a_FIRST, const auto &a_SECOND) {
                      return a_FIRST.first < a_SECOND.first;
                  });

        /**
         * Export constraints. Active constraints and selection constraints
         * (which are disabled internally during preprocessing but remain
         * mathematically required) are included by default.
         */
        for (const auto &proxy : model.constraint_proxies()) {
            for (const auto &constraint : proxy.flat_indexed_constraints()) {
                if (!a_INCLUDE_DISABLED_CONSTRAINTS &&
                    !constraint.is_enabled() && !constraint.is_selection()) {
                    continue;
                }

                mip_data.constraints.emplace_back();
                auto &mip_constraint = mip_data.constraints.back();
                mip_constraint.name  = utility::delete_space(constraint.name());

                switch (constraint.sense()) {
                    case model_component::ConstraintSense::Less:
                        mip_constraint.sense = mip::MIPConstraintSense::Less;
                        break;
                    case model_component::ConstraintSense::Equal:
                        mip_constraint.sense = mip::MIPConstraintSense::Equal;
                        break;
                    case model_component::ConstraintSense::Greater:
                        mip_constraint.sense = mip::MIPConstraintSense::Greater;
                        break;
                    default:
                        break;
                }

                const auto &EXPRESSION = constraint.expression();
                mip_constraint.rhs =
                    static_cast<double>(-EXPRESSION.constant_value());

                for (const auto &sensitivity : EXPRESSION.sensitivities()) {
                    const double COEFFICIENT =
                        static_cast<double>(sensitivity.second);
                    if (std::fabs(COEFFICIENT) < constant::EPSILON_10) {
                        continue;
                    }
                    auto it = variable_ptr_to_index.find(sensitivity.first);
                    if (it != variable_ptr_to_index.end()) {
                        mip_constraint.sensitivities.emplace_back(it->second,
                                                                  COEFFICIENT);
                    }
                }
                std::sort(mip_constraint.sensitivities.begin(),
                          mip_constraint.sensitivities.end(),
                          [](const auto &a_FIRST, const auto &a_SECOND) {
                              return a_FIRST.first < a_SECOND.first;
                          });

                mip_data.constraint_names.emplace_back(mip_constraint.name);
            }
        }

        mip_data.setup_variable_name_to_index_map();
        mip_data.setup_constraint_name_to_index_map();

        return mip_data;
    }

    /*************************************************************************/
    inline std::string create_mps_string(
        const bool a_INCLUDE_DISABLED_CONSTRAINTS = false) const {
        return this->export_mip(a_INCLUDE_DISABLED_CONSTRAINTS).to_mps_string();
    }

    /*************************************************************************/
    inline std::string create_lp_string(
        const bool a_INCLUDE_DISABLED_CONSTRAINTS = false) const {
        return this->export_mip(a_INCLUDE_DISABLED_CONSTRAINTS).to_lp_string();
    }

    /*************************************************************************/
    inline void write_mps(
        const std::string &a_FILE_NAME,
        const bool         a_INCLUDE_DISABLED_CONSTRAINTS = false) const {
        this->export_mip(a_INCLUDE_DISABLED_CONSTRAINTS).write_mps(a_FILE_NAME);
    }

    /*************************************************************************/
    inline void write_lp(
        const std::string &a_FILE_NAME,
        const bool         a_INCLUDE_DISABLED_CONSTRAINTS = false) const {
        this->export_mip(a_INCLUDE_DISABLED_CONSTRAINTS).write_lp(a_FILE_NAME);
    }

    /*************************************************************************/
    inline void write(const std::string &a_FILE_NAME,
                      const bool a_INCLUDE_DISABLED_CONSTRAINTS = false) const {
        this->export_mip(a_INCLUDE_DISABLED_CONSTRAINTS).write(a_FILE_NAME);
    }
};
}  // namespace printemps::model_handler
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
