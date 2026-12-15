/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_HANDLER_COMPONENT_CREATOR_H__
#define PRINTEMPS_MODEL_HANDLER_COMPONENT_CREATOR_H__

namespace printemps::model_handler {
/*****************************************************************************/
struct ComponentCreatorConstant {
    /**
     * Since the addresses of created variables, expressions, and constraints
     * must not be reallocated, addresses for them are reserved beforehand, and
     * the number of their defintions cannot  exceed the following limits.
     */
    static constexpr int MAX_NUMBER_OF_VARIABLE_PROXIES   = 100;
    static constexpr int MAX_NUMBER_OF_EXPRESSION_PROXIES = 100;
    static constexpr int MAX_NUMBER_OF_CONSTRAINT_PROXIES = 100;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class ComponentCreator {
   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

    /*************************************************************************/
    inline void validate_component_creation(
        const std::string &a_NAME, const int a_PROXY_INDEX,
        const int a_MAX_PROXIES, const char *a_COMPONENT_LABEL,
        const std::vector<std::string> &a_EXISTING_NAMES) const {
        if (utility::has_space(a_NAME)) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                std::string("The name of ") + a_COMPONENT_LABEL +
                    " must not contain spaces."));
        }
        if (std::find(a_EXISTING_NAMES.begin(), a_EXISTING_NAMES.end(),
                      a_NAME) != a_EXISTING_NAMES.end()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                std::string("The ") + a_COMPONENT_LABEL + " name '" + a_NAME +
                    "' is already defined."));
        }
        if (a_PROXY_INDEX >= a_MAX_PROXIES) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                std::string("The number of ") + a_COMPONENT_LABEL +
                    " definitions must be equal to or less than " +
                    std::to_string(a_MAX_PROXIES) + "."));
        }
    }

    /*************************************************************************/
    static inline std::string make_unique_name(
        const std::string              &a_BASE_NAME,
        const std::vector<std::string> &a_EXISTING_NAMES) {
        if (std::find(a_EXISTING_NAMES.begin(), a_EXISTING_NAMES.end(),
                      a_BASE_NAME) == a_EXISTING_NAMES.end()) {
            return a_BASE_NAME;
        }
        int suffix = 1;
        while (true) {
            const std::string CANDIDATE =
                a_BASE_NAME + "_" + std::to_string(suffix);
            if (std::find(a_EXISTING_NAMES.begin(), a_EXISTING_NAMES.end(),
                          CANDIDATE) == a_EXISTING_NAMES.end()) {
                return CANDIDATE;
            }
            suffix++;
        }
    }

   public:
    /*************************************************************************/
    inline std::string make_unique_expression_name(
        const std::string &a_BASE_NAME) const {
        return make_unique_name(a_BASE_NAME, m_model_ptr->m_expression_names);
    }

    /*************************************************************************/
    inline std::string make_unique_constraint_name(
        const std::string &a_BASE_NAME) const {
        return make_unique_name(a_BASE_NAME, m_model_ptr->m_constraint_names);
    }
    /*************************************************************************/
    ComponentCreator(void) {
        this->initialize();
    }

    /*************************************************************************/
    ComponentCreator(model::Model<T_Variable, T_Expression> *a_model_ptr) {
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
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variable(const std::string &a_NAME) {
        auto     &model       = *m_model_ptr;
        const int PROXY_INDEX = model.m_variable_proxies.size();
        this->validate_component_creation(
            a_NAME, PROXY_INDEX,
            ComponentCreatorConstant::MAX_NUMBER_OF_VARIABLE_PROXIES,
            "variable", model.m_variable_names);

        model.m_variable_proxies.emplace_back(
            model_component::VariableProxy<
                T_Variable, T_Expression>::create_instance(PROXY_INDEX));
        model.m_variable_names.push_back(a_NAME);

        return model.m_variable_proxies.back();
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variable(const std::string &a_NAME,         //
                    const T_Variable   a_LOWER_BOUND,  //
                    const T_Variable   a_UPPER_BOUND) {
        auto &model          = *m_model_ptr;
        auto &variable_proxy = this->create_variable(a_NAME);
        variable_proxy.set_bound(a_LOWER_BOUND, a_UPPER_BOUND);

        return model.m_variable_proxies.back();
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variables(const std::string &a_NAME,  //
                     const int          a_NUMBER_OF_ELEMENTS) {
        auto     &model       = *m_model_ptr;
        const int PROXY_INDEX = model.m_variable_proxies.size();
        this->validate_component_creation(
            a_NAME, PROXY_INDEX,
            ComponentCreatorConstant::MAX_NUMBER_OF_VARIABLE_PROXIES,
            "variable", model.m_variable_names);

        model.m_variable_proxies.emplace_back(
            model_component::VariableProxy<T_Variable, T_Expression>::
                create_instance(PROXY_INDEX, a_NUMBER_OF_ELEMENTS));
        model.m_variable_names.push_back(a_NAME);

        return model.m_variable_proxies.back();
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variables(const std::string &a_NAME,                //
                     const int          a_NUMBER_OF_ELEMENTS,  //
                     const T_Variable   a_LOWER_BOUND,         //
                     const T_Variable   a_UPPER_BOUND) {
        auto &variable_proxy =
            this->create_variables(a_NAME, a_NUMBER_OF_ELEMENTS);
        variable_proxy.set_bound(a_LOWER_BOUND, a_UPPER_BOUND);

        auto &model = *m_model_ptr;
        return model.m_variable_proxies.back();
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variables(const std::string      &a_NAME,  //
                     const std::vector<int> &a_SHAPE) {
        auto     &model       = *m_model_ptr;
        const int PROXY_INDEX = model.m_variable_proxies.size();
        this->validate_component_creation(
            a_NAME, PROXY_INDEX,
            ComponentCreatorConstant::MAX_NUMBER_OF_VARIABLE_PROXIES,
            "variable", model.m_variable_names);

        model.m_variable_proxies.emplace_back(
            model_component::VariableProxy<
                T_Variable, T_Expression>::create_instance(PROXY_INDEX,
                                                           a_SHAPE));
        model.m_variable_names.push_back(a_NAME);

        return model.m_variable_proxies.back();
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variables(const std::string      &a_NAME,         //
                     const std::vector<int> &a_SHAPE,        //
                     const T_Variable        a_LOWER_BOUND,  //
                     const T_Variable        a_UPPER_BOUND) {
        auto &variable_proxy = this->create_variables(a_NAME, a_SHAPE);
        variable_proxy.set_bound(a_LOWER_BOUND, a_UPPER_BOUND);

        auto &model = *m_model_ptr;
        return model.m_variable_proxies.back();
    }

    /*************************************************************************/
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expression(const std::string &a_NAME) {
        auto     &model       = *m_model_ptr;
        const int PROXY_INDEX = model.m_expression_proxies.size();
        this->validate_component_creation(
            a_NAME, PROXY_INDEX,
            ComponentCreatorConstant::MAX_NUMBER_OF_EXPRESSION_PROXIES,
            "expression", model.m_expression_names);

        model.m_expression_proxies.emplace_back(
            model_component::ExpressionProxy<
                T_Variable, T_Expression>::create_instance(PROXY_INDEX));
        model.m_expression_names.push_back(a_NAME);

        return model.m_expression_proxies.back();
    }

    /*************************************************************************/
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expressions(const std::string &a_NAME,  //
                       int                a_NUMBER_OF_ELEMENTS) {
        auto     &model       = *m_model_ptr;
        const int PROXY_INDEX = model.m_expression_proxies.size();
        this->validate_component_creation(
            a_NAME, PROXY_INDEX,
            ComponentCreatorConstant::MAX_NUMBER_OF_EXPRESSION_PROXIES,
            "expression", model.m_expression_names);

        model.m_expression_proxies.emplace_back(
            model_component::ExpressionProxy<T_Variable, T_Expression>::
                create_instance(PROXY_INDEX, a_NUMBER_OF_ELEMENTS));
        model.m_expression_names.push_back(a_NAME);

        return model.m_expression_proxies.back();
    }

    /*************************************************************************/
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expressions(const std::string      &a_NAME,  //
                       const std::vector<int> &a_SHAPE) {
        auto     &model       = *m_model_ptr;
        const int PROXY_INDEX = model.m_expression_proxies.size();
        this->validate_component_creation(
            a_NAME, PROXY_INDEX,
            ComponentCreatorConstant::MAX_NUMBER_OF_EXPRESSION_PROXIES,
            "expression", model.m_expression_names);

        model.m_expression_proxies.emplace_back(
            model_component::ExpressionProxy<
                T_Variable, T_Expression>::create_instance(PROXY_INDEX,
                                                           a_SHAPE));
        model.m_expression_names.push_back(a_NAME);

        return model.m_expression_proxies.back();
    }

    /*************************************************************************/
    template <template <class, class> class T_ExpressionLike>
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expression(
        const std::string                                &a_NAME,  //
        const T_ExpressionLike<T_Variable, T_Expression> &a_EXPRESSION_LIKE) {
        auto &expression_proxy = this->create_expression(a_NAME);
        expression_proxy       = a_EXPRESSION_LIKE.to_expression();
        return expression_proxy;
    }

    /*************************************************************************/
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expression(
        const std::string &a_NAME,  //
        const model_component::Expression<T_Variable, T_Expression>
            &a_EXPRESSION) {
        auto &expression_proxy = this->create_expression(a_NAME);
        expression_proxy       = a_EXPRESSION;
        return expression_proxy;
    }

    /*************************************************************************/
    inline model_component::ConstraintProxy<T_Variable, T_Expression> &
    create_constraint(const std::string &a_NAME) {
        auto     &model       = *m_model_ptr;
        const int PROXY_INDEX = model.m_constraint_proxies.size();
        this->validate_component_creation(
            a_NAME, PROXY_INDEX,
            ComponentCreatorConstant::MAX_NUMBER_OF_CONSTRAINT_PROXIES,
            "constraint", model.m_constraint_names);

        model.m_constraint_proxies.emplace_back(
            model_component::ConstraintProxy<
                T_Variable, T_Expression>::create_instance(PROXY_INDEX));
        model.m_constraint_names.push_back(a_NAME);

        return model.m_constraint_proxies.back();
    }

    /*************************************************************************/
    inline model_component::ConstraintProxy<T_Variable, T_Expression> &
    create_constraints(const std::string &a_NAME,  //
                       int                a_NUMBER_OF_ELEMENTS) {
        auto     &model       = *m_model_ptr;
        const int PROXY_INDEX = model.m_constraint_proxies.size();
        this->validate_component_creation(
            a_NAME, PROXY_INDEX,
            ComponentCreatorConstant::MAX_NUMBER_OF_CONSTRAINT_PROXIES,
            "constraint", model.m_constraint_names);

        model.m_constraint_proxies.emplace_back(
            model_component::ConstraintProxy<T_Variable, T_Expression>::
                create_instance(PROXY_INDEX, a_NUMBER_OF_ELEMENTS));
        model.m_constraint_names.push_back(a_NAME);

        return model.m_constraint_proxies.back();
    }

    /*************************************************************************/
    inline model_component::ConstraintProxy<T_Variable, T_Expression> &
    create_constraints(const std::string      &a_NAME,  //
                       const std::vector<int> &a_SHAPE) {
        auto     &model       = *m_model_ptr;
        const int PROXY_INDEX = model.m_constraint_proxies.size();
        this->validate_component_creation(
            a_NAME, PROXY_INDEX,
            ComponentCreatorConstant::MAX_NUMBER_OF_CONSTRAINT_PROXIES,
            "constraint", model.m_constraint_names);

        model.m_constraint_proxies.emplace_back(
            model_component::ConstraintProxy<
                T_Variable, T_Expression>::create_instance(PROXY_INDEX,
                                                           a_SHAPE));
        model.m_constraint_names.push_back(a_NAME);

        return model.m_constraint_proxies.back();
    }

    /*************************************************************************/
    inline model_component::ConstraintProxy<T_Variable, T_Expression> &
    create_constraint(
        const std::string &a_NAME,  //
        const model_component::Constraint<T_Variable, T_Expression>
            &a_CONSTRAINT) {
        auto &constraint_proxy = this->create_constraint(a_NAME);
        constraint_proxy       = a_CONSTRAINT;
        return constraint_proxy;
    }

    /*************************************************************************/
    template <template <class, class> class T_ExpressionLike>
    inline void minimize(
        const T_ExpressionLike<T_Variable, T_Expression> &a_EXPRESSION_LIKE) {
        auto objective = model_component::Objective<T_Variable, T_Expression>::
            create_instance(a_EXPRESSION_LIKE.to_expression());

        auto &model                  = *m_model_ptr;
        model.m_objective            = objective;
        model.m_is_defined_objective = true;
        model.m_is_minimization      = true;
        model.m_sign                 = 1.0;
    }

    /*************************************************************************/
    inline void minimize(
        const model_component::Expression<T_Variable, T_Expression>
            &a_EXPRESSION) {
        auto objective = model_component::Objective<
            T_Variable, T_Expression>::create_instance(a_EXPRESSION);

        auto &model                  = *m_model_ptr;
        model.m_objective            = objective;
        model.m_is_defined_objective = true;
        model.m_is_minimization      = true;
        model.m_sign                 = 1.0;
    }

    /*************************************************************************/
    template <template <class, class> class T_ExpressionLike>
    inline void maximize(
        const T_ExpressionLike<T_Variable, T_Expression> &a_EXPRESSION_LIKE) {
        auto objective = model_component::Objective<T_Variable, T_Expression>::
            create_instance(a_EXPRESSION_LIKE.to_expression());

        auto &model                  = *m_model_ptr;
        model.m_objective            = objective;
        model.m_is_defined_objective = true;
        model.m_is_minimization      = false;
        model.m_sign                 = -1.0;
    }

    /*************************************************************************/
    inline void maximize(
        const model_component::Expression<T_Variable, T_Expression>
            &a_EXPRESSION) {
        auto objective = model_component::Objective<
            T_Variable, T_Expression>::create_instance(a_EXPRESSION);

        auto &model                  = *m_model_ptr;
        model.m_objective            = objective;
        model.m_is_defined_objective = true;
        model.m_is_minimization      = false;
        model.m_sign                 = -1.0;
    }
};
}  // namespace printemps::model_handler
#endif
/*****************************************************************************/
// END
/*****************************************************************************/