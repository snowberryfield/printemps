/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
#ifndef PRINTEMPS_MODEL_COMPONENT_VARIABLE_H__
#define PRINTEMPS_MODEL_COMPONENT_VARIABLE_H__

#include <cassert>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>
#include "pure_slack_variable.h"

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct Move;
}  // namespace printemps::neighborhood

namespace printemps::model_component {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Expression;

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Constraint;

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct ConstraintCompact;

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct Selection;

/*****************************************************************************/
struct VariableConstant {
    static constexpr int INITIAL_LOCAL_LAST_UPDATE_ITERATION = -1000;
};

/*****************************************************************************/
struct VariableFlag {
    static constexpr std::uint32_t HAS_BOUNDS                         = 1u << 0;
    static constexpr std::uint32_t IS_FIXED                           = 1u << 1;
    static constexpr std::uint32_t IS_OBJECTIVE_IMPROVABLE            = 1u << 2;
    static constexpr std::uint32_t IS_FEASIBILITY_IMPROVABLE          = 1u << 3;
    static constexpr std::uint32_t HAS_LOWER_BOUND_MARGIN             = 1u << 4;
    static constexpr std::uint32_t HAS_UPPER_BOUND_MARGIN             = 1u << 5;
    static constexpr std::uint32_t IS_ALL_ONE_CONSTRAINT_COEFFICIENTS = 1u << 6;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct VariableExtension {
    /// Multi-array shape metadata (COLD)
    int              proxy_index;
    int              flat_index;
    std::vector<int> multi_dimensional_index;
    std::string      name;

    /// Index and status tracking metadata (COLD)
    int objective_improvable_variable_position;
    int global_last_update_iteration;

    /// Constraint buffers (read-only during search)
    std::vector<ConstraintCompact<T_Variable, T_Expression>*>
        constraint_compact_ptrs;
    std::vector<
        std::pair<ConstraintCompact<T_Variable, T_Expression>*, T_Expression>>
        constraint_sensitivities_compact;

    /// Modeling, preprocessing, and slack data (COLD)
    VariableType                         type;
    Selection<T_Variable, T_Expression>* selection_ptr;

    std::vector<std::pair<Constraint<T_Variable, T_Expression>*, T_Expression>>
                                                       constraint_sensitivities;
    std::vector<Constraint<T_Variable, T_Expression>*> related_constraint_ptrs;
    Expression<T_Variable, T_Expression>*              dependent_expression_ptr;

    std::uint64_t hash;

    PureSlackType pure_slack_type;
    T_Variable    pure_slack_safe_value;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class alignas(64) Variable {
    /**
     * [Access controls for special member functions]
     *  -- Default constructor : default, private
     *  -- Copy constructor    : delete, (private)
     *  -- Copy assignment     : delete, (private)
     *  -- Move constructor    : default, public
     *  -- Move assignment     : default, public
     */

   private:
    // =========================================================================
    //  HOT BLOCK: Neighborhood evaluation and tabu checks (Offset 0-39: 40B)
    // =========================================================================
    T_Variable    m_value;
    int           m_local_last_update_iteration;
    int           m_number_of_constraints;
    std::uint32_t m_flags;
    void*         m_constraint_data_ptr;
    T_Expression  m_objective_sensitivity;
    double        m_lagrangian_coefficient;

    // =========================================================================
    //  WARM / COLD POINTER: State tracking (Offset 40-63: 24B)
    // =========================================================================
    int                                                          m_global_index;
    int                                                          m_padding;
    T_Variable                                                   m_lower_bound;
    T_Variable                                                   m_upper_bound;
    std::unique_ptr<VariableExtension<T_Variable, T_Expression>> m_extension;

    /*************************************************************************/
    /// Default constructor
    Variable(void) {
        this->initialize();
    }

    /*************************************************************************/
    /// Copy constructor
    Variable(const Variable<T_Variable, T_Expression>&) = delete;

    /*************************************************************************/
    /// Copy assignment
    Variable<T_Variable, T_Expression>& operator=(
        const Variable<T_Variable, T_Expression>&) = delete;

   public:
    /*************************************************************************/
    /// Move constructor
    Variable(Variable<T_Variable, T_Expression>&&) = default;

    /*************************************************************************/
    /// Move assignment
    Variable<T_Variable, T_Expression>& operator=(
        Variable<T_Variable, T_Expression>&&) = default;

    /*************************************************************************/
    inline static Variable<T_Variable, T_Expression> create_instance(void) {
        /**
         * When instantiation, instead of constructor, create_instance() should
         * be called.
         */
        Variable<T_Variable, T_Expression> variable;
        return variable;
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_value = 0;
        m_local_last_update_iteration =
            VariableConstant::INITIAL_LOCAL_LAST_UPDATE_ITERATION;
        m_number_of_constraints  = 0;
        m_flags                  = 0;
        m_constraint_data_ptr    = nullptr;
        m_objective_sensitivity  = 0.0;
        m_lagrangian_coefficient = 0.0;

        m_global_index = -1;
        m_padding      = 0;
        m_lower_bound  = constant::INT_HALF_MIN;
        m_upper_bound  = constant::INT_HALF_MAX;

        m_flags |= VariableFlag::HAS_LOWER_BOUND_MARGIN;
        m_flags |= VariableFlag::HAS_UPPER_BOUND_MARGIN;

        m_extension =
            std::make_unique<VariableExtension<T_Variable, T_Expression>>();

        m_extension->proxy_index                            = 0;
        m_extension->flat_index                             = 0;
        m_extension->multi_dimensional_index                = {0};
        m_extension->name                                   = "";
        m_extension->objective_improvable_variable_position = -1;
        m_extension->global_last_update_iteration           = 0;
        m_extension->constraint_compact_ptrs.clear();
        m_extension->constraint_sensitivities_compact.clear();

        m_extension->type          = VariableType::Integer;
        m_extension->selection_ptr = nullptr;
        m_extension->related_constraint_ptrs.clear();
        m_extension->dependent_expression_ptr = nullptr;
        m_extension->constraint_sensitivities.clear();
        m_extension->hash                  = 0;
        m_extension->pure_slack_type       = PureSlackType::None;
        m_extension->pure_slack_safe_value = 0;
    }

    /*************************************************************************/
    inline void set_proxy_index(const int a_PROXY_INDEX) noexcept {
        m_extension->proxy_index = a_PROXY_INDEX;
    }

    /*************************************************************************/
    inline int proxy_index(void) const noexcept {
        return m_extension->proxy_index;
    }

    /*************************************************************************/
    inline void set_flat_index(const int a_FLAT_INDEX) noexcept {
        m_extension->flat_index = a_FLAT_INDEX;
    }

    /*************************************************************************/
    inline int flat_index(void) const noexcept {
        return m_extension->flat_index;
    }

    /*************************************************************************/
    inline void set_multi_dimensional_index(
        const std::vector<int>& a_MULTI_DIMENSIONAL_INDEX) {
        m_extension->multi_dimensional_index = a_MULTI_DIMENSIONAL_INDEX;
    }

    /*************************************************************************/
    inline const std::vector<int>& multi_dimensional_index(
        void) const noexcept {
        return m_extension->multi_dimensional_index;
    }

    /*************************************************************************/
    inline void set_name(const std::string& a_NAME) {
        m_extension->name = a_NAME;
    }

    /*************************************************************************/
    inline const std::string& name(void) const noexcept {
        return m_extension->name;
    }

    /*************************************************************************/
    inline void set_value_force(const T_Variable a_VALUE) {
        m_value = a_VALUE;
        this->update_margin();
    }

    /*************************************************************************/
    inline void set_value_if_mutable(const T_Variable a_VALUE) {
        if (!this->is_fixed()) {
            m_value = a_VALUE;
            this->update_margin();
        }
    }

    /*************************************************************************/
    inline int global_index(void) const {
        if (m_global_index < 0) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The variable global index has not been assigned."));
        }
        return m_global_index;
    }

    /*************************************************************************/
    inline void set_global_index(const int a_GLOBAL_INDEX) noexcept {
        m_global_index = a_GLOBAL_INDEX;
    }

    /*************************************************************************/
    inline bool has_global_index(void) const noexcept {
        return m_global_index >= 0;
    }

    /*************************************************************************/
    inline int objective_improvable_variable_position(void) const noexcept {
        return m_extension->objective_improvable_variable_position;
    }

    /*************************************************************************/
    inline void set_objective_improvable_variable_position(
        const int a_POSITION) noexcept {
        m_extension->objective_improvable_variable_position = a_POSITION;
    }

    /*************************************************************************/
    inline T_Variable value(void) const noexcept {
        return m_value;
    }

    /*************************************************************************/
    inline void set_value(const T_Variable a_VALUE) {
        if (m_value != a_VALUE && this->is_fixed()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "A fixed variable was attempted to be changed."));
        }
        m_value = a_VALUE;
        this->update_margin();
    }

    /*************************************************************************/
    inline T_Expression evaluate(void) const noexcept {
        return this->value();
    }

    /*************************************************************************/
    inline T_Expression evaluate(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE)
        const noexcept {
        if (a_MOVE.is_binary_move) {
            if (this == a_MOVE.univariable.variable_ptr) {
                return 1 - this->value();
            }
            return this->value();
        }
        if (a_MOVE.is_univariable_move) {
            if (this == a_MOVE.univariable.variable_ptr) {
                return a_MOVE.univariable.target_value;
            }
            return this->value();
        }

        if (a_MOVE.is_bivariable_move) {
            if (this == a_MOVE.bivariable.alterations[0].first) {
                return a_MOVE.bivariable.alterations[0].second;
            }
            if (this == a_MOVE.bivariable.alterations[1].first) {
                return a_MOVE.bivariable.alterations[1].second;
            }
            return this->value();
        }

        if (a_MOVE.general.alterations.size() == 0) {
            return this->value();
        }

        for (const auto& alteration : a_MOVE.general.alterations) {
            if (this == alteration.first) {
                return alteration.second;
            }
        }
        return this->value();
    }

    /*************************************************************************/
    inline void set_bound(const T_Variable a_LOWER_BOUND,
                          const T_Variable a_UPPER_BOUND) {
        if (a_LOWER_BOUND > a_UPPER_BOUND) {
            throw error_handler::InfeasibleError(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The specified lower bound is bigger than the specified upper "
                "bound. lower bound: " +
                    std::to_string(a_LOWER_BOUND) +
                    ", upper bound: " + std::to_string(a_UPPER_BOUND)));
        }
        m_lower_bound = a_LOWER_BOUND;
        m_upper_bound = a_UPPER_BOUND;
        m_flags |= VariableFlag::HAS_BOUNDS;
        m_value = std::min(m_value, m_upper_bound);
        m_value = std::max(m_value, m_lower_bound);

        this->setup_type_binary_or_integer();
        this->update_margin();
    }

    /*************************************************************************/
    inline void reset_bound(void) {
        m_lower_bound = constant::INT_HALF_MIN;
        m_upper_bound = constant::INT_HALF_MAX;
        m_flags &= ~VariableFlag::HAS_BOUNDS;
        m_extension->type          = VariableType::Integer;
        m_extension->selection_ptr = nullptr;
        this->update_margin();
    }

    /*************************************************************************/
    inline T_Variable lower_bound(void) const noexcept {
        return m_lower_bound;
    }

    /*************************************************************************/
    inline T_Variable upper_bound(void) const noexcept {
        return m_upper_bound;
    }

    /*************************************************************************/
    inline bool has_bounds(void) const noexcept {
        return (m_flags & VariableFlag::HAS_BOUNDS) != 0;
    }

    /*************************************************************************/
    inline void set_lower_or_upper_bound(const bool a_IS_LOWER) {
        this->set_value_if_mutable(a_IS_LOWER ? m_lower_bound : m_upper_bound);
    }

    /*************************************************************************/
    inline T_Variable range(void) const {
        return m_upper_bound - m_lower_bound;
    }

    /*************************************************************************/
    inline void set_local_last_update_iteration(
        const int a_LOCAL_LAST_UPDATE_ITERATION) noexcept {
        m_local_last_update_iteration = a_LOCAL_LAST_UPDATE_ITERATION;
    }

    /*************************************************************************/
    inline void reset_local_last_update_iteration(void) noexcept {
        m_local_last_update_iteration =
            VariableConstant::INITIAL_LOCAL_LAST_UPDATE_ITERATION;
    }

    /*************************************************************************/
    inline int local_last_update_iteration(void) const noexcept {
        return m_local_last_update_iteration;
    }

    /*************************************************************************/
    inline void set_global_last_update_iteration(
        const int a_GLOBAL_LAST_UPDATE_ITERATION) noexcept {
        m_extension->global_last_update_iteration =
            a_GLOBAL_LAST_UPDATE_ITERATION;
    }

    /*************************************************************************/
    inline void reset_global_last_update_iteration(void) noexcept {
        m_extension->global_last_update_iteration = 0;
    }

    /*************************************************************************/
    inline int global_last_update_iteration(void) const noexcept {
        return m_extension->global_last_update_iteration;
    }

    /*************************************************************************/
    inline void fix(void) noexcept {
        m_flags |= VariableFlag::IS_FIXED;
    }

    /*************************************************************************/
    inline void unfix(void) noexcept {
        m_flags &= ~VariableFlag::IS_FIXED;
    }

    /*************************************************************************/
    inline bool is_fixed(void) const noexcept {
        return (m_flags & VariableFlag::IS_FIXED) != 0;
    }

    /*************************************************************************/
    inline void fix_by(const T_Variable a_VALUE) {
        m_value = a_VALUE;
        this->fix();
        this->update_margin();
    }

    /*************************************************************************/
    inline bool is_fixed_at(const T_Variable a_VALUE) const noexcept {
        return this->is_fixed() && m_value == a_VALUE;
    }

    /*************************************************************************/
    inline void set_is_objective_improvable(
        const bool a_IS_OBJECTIVE_IMPROVABLE) noexcept {
        if (a_IS_OBJECTIVE_IMPROVABLE) {
            m_flags |= VariableFlag::IS_OBJECTIVE_IMPROVABLE;
        } else {
            m_flags &= ~VariableFlag::IS_OBJECTIVE_IMPROVABLE;
        }
    }

    /*************************************************************************/
    inline void set_is_objective_improvable_or(
        const bool a_IS_OBJECTIVE_IMPROVABLE) noexcept {
        if (a_IS_OBJECTIVE_IMPROVABLE) {
            m_flags |= VariableFlag::IS_OBJECTIVE_IMPROVABLE;
        }
    }

    /*************************************************************************/
    inline void set_is_objective_improvable_and(
        const bool a_IS_OBJECTIVE_IMPROVABLE) noexcept {
        if (!a_IS_OBJECTIVE_IMPROVABLE) {
            m_flags &= ~VariableFlag::IS_OBJECTIVE_IMPROVABLE;
        }
    }

    /*************************************************************************/
    inline bool is_objective_improvable(void) const noexcept {
        return (m_flags & VariableFlag::IS_OBJECTIVE_IMPROVABLE) != 0;
    }

    /*************************************************************************/
    inline void set_is_feasibility_improvable(
        const bool a_IS_FEASIBILITY_IMPROVABLE) noexcept {
        if (a_IS_FEASIBILITY_IMPROVABLE) {
            m_flags |= VariableFlag::IS_FEASIBILITY_IMPROVABLE;
        } else {
            m_flags &= ~VariableFlag::IS_FEASIBILITY_IMPROVABLE;
        }
    }

    /*************************************************************************/
    inline void set_is_feasibility_improvable_or(
        const bool a_IS_FEASIBILITY_IMPROVABLE) noexcept {
        if (a_IS_FEASIBILITY_IMPROVABLE) {
            m_flags |= VariableFlag::IS_FEASIBILITY_IMPROVABLE;
        }
    }

    /*************************************************************************/
    inline void set_is_feasibility_improvable_and(
        const bool a_IS_FEASIBILITY_IMPROVABLE) noexcept {
        if (!a_IS_FEASIBILITY_IMPROVABLE) {
            m_flags &= ~VariableFlag::IS_FEASIBILITY_IMPROVABLE;
        }
    }

    /*************************************************************************/
    inline bool set_is_feasibility_improvable_if_has_lower_bound_margin(
        void) noexcept {
        if (!this->is_feasibility_improvable() &&
            this->has_lower_bound_margin()) {
            this->set_is_feasibility_improvable(true);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool set_is_feasibility_improvable_if_has_upper_bound_margin(
        void) noexcept {
        if (!this->is_feasibility_improvable() &&
            this->has_upper_bound_margin()) {
            this->set_is_feasibility_improvable(true);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool is_feasibility_improvable(void) const noexcept {
        return (m_flags & VariableFlag::IS_FEASIBILITY_IMPROVABLE) != 0;
    }

    /*************************************************************************/
    inline bool is_improvable(void) const noexcept {
        return this->is_feasibility_improvable() ||
               this->is_objective_improvable();
    }

    /*************************************************************************/
    inline void update_margin(void) noexcept {
        if (m_value > m_lower_bound) {
            m_flags |= VariableFlag::HAS_LOWER_BOUND_MARGIN;
        } else {
            m_flags &= ~VariableFlag::HAS_LOWER_BOUND_MARGIN;
        }
        if (m_value < m_upper_bound) {
            m_flags |= VariableFlag::HAS_UPPER_BOUND_MARGIN;
        } else {
            m_flags &= ~VariableFlag::HAS_UPPER_BOUND_MARGIN;
        }
    }

    /*************************************************************************/
    inline bool has_lower_bound_margin(void) const noexcept {
        return (m_flags & VariableFlag::HAS_LOWER_BOUND_MARGIN) != 0;
    }

    /*************************************************************************/
    inline bool has_upper_bound_margin(void) const noexcept {
        return (m_flags & VariableFlag::HAS_UPPER_BOUND_MARGIN) != 0;
    }

    /*************************************************************************/
    inline void set_type(const VariableType& a_TYPE) noexcept {
        m_extension->type = a_TYPE;
    }

    /*************************************************************************/
    inline void setup_type_binary_or_integer(void) {
        if ((m_lower_bound == 0 && m_upper_bound == 1) ||
            (m_lower_bound == 0 && m_upper_bound == 0) ||
            (m_lower_bound == 1 && m_upper_bound == 1)) {
            m_extension->type = VariableType::Binary;
        } else {
            m_extension->type = VariableType::Integer;
        }
    }

    /*************************************************************************/
    inline VariableType type(void) const noexcept {
        return m_extension->type;
    }

    /*************************************************************************/
    inline std::string type_label(void) const noexcept {
        return VariableTypeInverseMap.at(m_extension->type);
    }

    /*************************************************************************/
    inline std::string short_type_label(void) const noexcept {
        return VariableTypeShortInverseMap.at(m_extension->type);
    }

    /*************************************************************************/
    inline void set_lagrangian_coefficient(
        const double a_LAGRANGIAN_COEFFICIENT) noexcept {
        m_lagrangian_coefficient = a_LAGRANGIAN_COEFFICIENT;
    }

    /*************************************************************************/
    inline double lagrangian_coefficient(void) const noexcept {
        return m_lagrangian_coefficient;
    }

    /*************************************************************************/
    inline void set_selection_ptr(
        Selection<T_Variable, T_Expression>* a_selection_ptr) {
        m_extension->selection_ptr = a_selection_ptr;
        m_extension->type          = VariableType::Selection;
    }

    /*************************************************************************/
    inline Selection<T_Variable, T_Expression>* selection_ptr(void) const {
        return m_extension->selection_ptr;
    }

    /*************************************************************************/
    inline void select(void) const {
        m_extension->selection_ptr->selected_variable_ptr = this->reference();
    }

    /*************************************************************************/
    inline bool is_pure_slack(void) const noexcept {
        return m_extension->pure_slack_type != PureSlackType::None;
    }

    /*************************************************************************/
    inline PureSlackType pure_slack_type(void) const noexcept {
        return m_extension->pure_slack_type;
    }

    /*************************************************************************/
    inline T_Variable pure_slack_safe_value(void) const noexcept {
        return m_extension->pure_slack_safe_value;
    }

    /*************************************************************************/
    inline void set_pure_slack(const PureSlackType a_TYPE,
                               const T_Variable    a_SAFE_VALUE) noexcept {
        m_extension->pure_slack_type       = a_TYPE;
        m_extension->pure_slack_safe_value = a_SAFE_VALUE;
    }

    /*************************************************************************/
    inline void update(void) {
        m_value = m_extension->dependent_expression_ptr->value();
    }

    /*************************************************************************/
    inline void register_constraint_sensitivity(
        Constraint<T_Variable, T_Expression>* a_constraint_ptr,
        const T_Expression                    a_SENSITIVITY) {
        m_extension->constraint_sensitivities.emplace_back(a_constraint_ptr,
                                                           a_SENSITIVITY);
    }

    /*************************************************************************/
    inline void reset_constraint_sensitivities(void) {
        m_extension->constraint_sensitivities.clear();
    }

    /*************************************************************************/
    inline const std::vector<
        std::pair<Constraint<T_Variable, T_Expression>*, T_Expression>>&
    constraint_sensitivities(void) const {
        return m_extension->constraint_sensitivities;
    }

    /*************************************************************************/
    inline void set_objective_sensitivity(
        const T_Expression a_SENSITIVITY) noexcept {
        m_objective_sensitivity = a_SENSITIVITY;
    }

    /*************************************************************************/
    inline T_Expression objective_sensitivity(void) const noexcept {
        return m_objective_sensitivity;
    }

    /*************************************************************************/
    inline void setup_related_constraint_ptrs(void) {
        m_extension->related_constraint_ptrs.clear();
        for (auto&& sensitivity : m_extension->constraint_sensitivities) {
            m_extension->related_constraint_ptrs.push_back(sensitivity.first);
        }
        bool has_all_indices = true;
        for (auto* constraint_ptr : m_extension->related_constraint_ptrs) {
            if (!constraint_ptr->has_global_index()) {
                has_all_indices = false;
                break;
            }
        }
        if (has_all_indices) {
            std::sort(m_extension->related_constraint_ptrs.begin(),
                      m_extension->related_constraint_ptrs.end(),
                      [](const auto& a_FIRST, const auto& a_SECOND) {
                          return a_FIRST->global_index() <
                                 a_SECOND->global_index();
                      });
        }
    }

    /*************************************************************************/
    inline const std::vector<Constraint<T_Variable, T_Expression>*>&
    related_constraint_ptrs(void) const {
        return m_extension->related_constraint_ptrs;
    }

    /*************************************************************************/
    inline void setup_constraint_sensitivities_compact(void) {
        m_extension->constraint_sensitivities_compact.clear();
        m_extension->constraint_compact_ptrs.clear();
        m_flags |= VariableFlag::IS_ALL_ONE_CONSTRAINT_COEFFICIENTS;
        for (const auto& sensitivity : m_extension->constraint_sensitivities) {
            if (sensitivity.second != 1.0) {
                m_flags &= ~VariableFlag::IS_ALL_ONE_CONSTRAINT_COEFFICIENTS;
            }
            m_extension->constraint_sensitivities_compact.push_back(
                {sensitivity.first->compact_ptr(), sensitivity.second});
        }
        std::sort(
            m_extension->constraint_sensitivities_compact.begin(),
            m_extension->constraint_sensitivities_compact.end(),
            [](const auto& a_FIRST, const auto& a_SECOND) {
                const int FIRST_INDEX =
                    a_FIRST.first != nullptr ? a_FIRST.first->global_index : -1;
                const int SECOND_INDEX = a_SECOND.first != nullptr
                                             ? a_SECOND.first->global_index
                                             : -1;
                return FIRST_INDEX < SECOND_INDEX;
            });
        m_number_of_constraints = static_cast<int>(
            m_extension->constraint_sensitivities_compact.size());

        if (this->is_all_one_constraint_coefficients()) {
            m_extension->constraint_compact_ptrs.reserve(
                m_number_of_constraints);
            for (const auto& pair :
                 m_extension->constraint_sensitivities_compact) {
                m_extension->constraint_compact_ptrs.push_back(pair.first);
            }
            m_constraint_data_ptr = m_extension->constraint_compact_ptrs.data();
        } else {
            m_constraint_data_ptr =
                m_extension->constraint_sensitivities_compact.data();
        }
    }

    /*************************************************************************/
    inline bool is_all_one_constraint_coefficients(void) const noexcept {
        return (m_flags & VariableFlag::IS_ALL_ONE_CONSTRAINT_COEFFICIENTS) !=
               0;
    }

    /*************************************************************************/
    inline const ConstraintCompact<T_Variable, T_Expression>* const*
    constraint_compact_ptrs_data(void) const noexcept {
        return static_cast<
            const ConstraintCompact<T_Variable, T_Expression>* const*>(
            m_constraint_data_ptr);
    }

    /*************************************************************************/
    inline const std::pair<ConstraintCompact<T_Variable, T_Expression>*,
                           T_Expression>*
    constraint_sensitivities_compact_data(void) const noexcept {
        return static_cast<const std::pair<
            ConstraintCompact<T_Variable, T_Expression>*, T_Expression>*>(
            m_constraint_data_ptr);
    }

    /*************************************************************************/
    inline int number_of_constraints(void) const noexcept {
        return m_number_of_constraints;
    }

    /*************************************************************************/
    inline const std::vector<
        std::pair<ConstraintCompact<T_Variable, T_Expression>*, T_Expression>>&
    constraint_sensitivities_compact(void) const noexcept {
        return m_extension->constraint_sensitivities_compact;
    }

    /*************************************************************************/
    inline const std::vector<ConstraintCompact<T_Variable, T_Expression>*>&
    constraint_compact_ptrs(void) const noexcept {
        return m_extension->constraint_compact_ptrs;
    }

    /*************************************************************************/
    inline void set_dependent_expression_ptr(
        Expression<T_Variable, T_Expression>* a_expression_ptr) {
        m_extension->dependent_expression_ptr = a_expression_ptr;

        if (m_extension->type == VariableType::Binary) {
            m_extension->type = VariableType::DependentBinary;
        } else if (m_extension->type == VariableType::Integer) {
            m_extension->type = VariableType::DependentInteger;
        } else {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Candidate dependent variable must be Binary or Integer."));
        }
    }

    /*************************************************************************/
    inline void reset_dependent_expression_ptr(void) {
        m_extension->dependent_expression_ptr = nullptr;
        this->setup_type_binary_or_integer();
    }

    /*************************************************************************/
    inline Expression<T_Variable, T_Expression>* dependent_expression_ptr(
        void) const {
        return const_cast<Expression<T_Variable, T_Expression>*>(
            m_extension->dependent_expression_ptr);
    }

    /*************************************************************************/
    inline void setup_hash(void) {
        /**
         * NOTE: This method is called in
         * preprocess::remove_redundant_set_variables().
         */
        std::uint64_t hash = 0;
        for (const auto& sensitivity : m_extension->constraint_sensitivities) {
            const auto KEY = static_cast<std::uint64_t>(
                sensitivity.first->has_global_index()
                    ? (sensitivity.first->global_index() + 1)
                    : reinterpret_cast<std::uintptr_t>(sensitivity.first));
            hash += (KEY * 0x9E3779B97F4A7C15ULL);
        }
        m_extension->hash = hash;
    }

    /*************************************************************************/
    inline std::uint64_t hash(void) const noexcept {
        return m_extension->hash;
    }

    /*************************************************************************/
    inline bool is_independent(void) const noexcept {
        if (m_extension->type == VariableType::Binary ||
            m_extension->type == VariableType::Integer ||
            m_extension->type == VariableType::Selection) {
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool is_dependent(void) const noexcept {
        return !this->is_independent();
    }

    /*************************************************************************/
    inline Expression<T_Variable, T_Expression> to_expression(void) const {
        std::unordered_map<Variable<T_Variable, T_Expression>*, T_Expression>
            sensitivity;

        sensitivity[this->reference()] = 1;
        return Expression<T_Variable, T_Expression>::create_instance(
            sensitivity, 0);
    }

    /*************************************************************************/
    inline Variable<T_Variable, T_Expression>* reference(void) const {
        return const_cast<Variable<T_Variable, T_Expression>*>(this);
    }

    /*************************************************************************/
    inline Expression<T_Variable, T_Expression> operator+(void) const {
        return this->to_expression();
    }

    /*************************************************************************/
    inline Expression<T_Variable, T_Expression> operator-(void) const {
        return -this->to_expression();
    }

    /*************************************************************************/
    inline Variable<T_Variable, T_Expression>& operator=(
        const T_Variable a_VALUE) {
        if (m_value != a_VALUE && this->is_fixed()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "A fixed variable was attempted to be changed."));
        }
        m_value = a_VALUE;
        this->update_margin();
        return *this;
    }
};

using IPVariable = Variable<int, double>;

static_assert(sizeof(IPVariable) == 64,
              "Variable must fit within exactly one 64-byte cache line.");
}  // namespace printemps::model_component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
