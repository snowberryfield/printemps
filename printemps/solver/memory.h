/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_MEMORY_H__
#define PRINTEMPS_SOLVER_MEMORY_H__

#include "../constant/constant.h"
#include "../utility/intensity.h"

namespace printemps::solver {
/*****************************************************************************/
struct MemoryConstant {
    static constexpr int INITIAL_LOCAL_LAST_UPDATE_ITERATION = -1000;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Memory {
   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;

    utility::Intensity<int> m_primal_intensity;
    utility::Intensity<int> m_dual_intensity;

    std::vector<int> m_variable_update_counts;
    std::vector<int> m_constraint_violation_counts_less;
    std::vector<int> m_constraint_violation_counts_greater;

   public:
    /*************************************************************************/
    Memory(void) {
        this->initialize();
    }

    /*************************************************************************/
    Memory(model::Model<T_Variable, T_Expression>* a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
        m_primal_intensity.reset();
        m_dual_intensity.reset();
        m_variable_update_counts.clear();
        m_constraint_violation_counts_less.clear();
        m_constraint_violation_counts_greater.clear();
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression>* a_model_ptr) {
        this->initialize();
        m_model_ptr = a_model_ptr;

        if (m_model_ptr != nullptr) {
            const int NUMBER_OF_VARIABLES =
                m_model_ptr->reference().number_of_variables();
            m_variable_update_counts.assign(NUMBER_OF_VARIABLES, 0);

            const int NUMBER_OF_CONSTRAINTS =
                m_model_ptr->reference().number_of_constraints();
            m_constraint_violation_counts_less.assign(NUMBER_OF_CONSTRAINTS, 0);
            m_constraint_violation_counts_greater.assign(NUMBER_OF_CONSTRAINTS,
                                                         0);

            auto& variable_ptrs =
                m_model_ptr->reference().variable.variable_ptrs;
            for (auto&& variable_ptr : variable_ptrs) {
                variable_ptr->reset_local_last_update_iteration();
            }
        }
    }

    /*************************************************************************/
    inline const std::vector<int>& variable_update_counts(void) const noexcept {
        return m_variable_update_counts;
    }

    /*************************************************************************/
    inline int update_count(const int a_VARIABLE_GLOBAL_INDEX) const noexcept {
        if (a_VARIABLE_GLOBAL_INDEX >= 0 &&
            a_VARIABLE_GLOBAL_INDEX <
                static_cast<int>(m_variable_update_counts.size())) {
            return m_variable_update_counts[a_VARIABLE_GLOBAL_INDEX];
        }
        return 0;
    }

    /*************************************************************************/
    inline int update_count(
        const model_component::Variable<T_Variable, T_Expression>*
            a_VARIABLE_PTR) const noexcept {
        return this->update_count(a_VARIABLE_PTR->global_index());
    }

    /*************************************************************************/
    inline void increment_update_count(
        const int a_VARIABLE_GLOBAL_INDEX) noexcept {
        if (a_VARIABLE_GLOBAL_INDEX >= 0 &&
            a_VARIABLE_GLOBAL_INDEX <
                static_cast<int>(m_variable_update_counts.size())) {
            m_variable_update_counts[a_VARIABLE_GLOBAL_INDEX]++;
        }
    }

    /*************************************************************************/
    inline void increment_violation_count_less(
        const int a_CONSTRAINT_GLOBAL_INDEX) noexcept {
        if (a_CONSTRAINT_GLOBAL_INDEX >= 0 &&
            a_CONSTRAINT_GLOBAL_INDEX <
                static_cast<int>(m_constraint_violation_counts_less.size())) {
            m_constraint_violation_counts_less[a_CONSTRAINT_GLOBAL_INDEX]++;
        }
    }

    /*************************************************************************/
    inline void increment_violation_count_greater(
        const int a_CONSTRAINT_GLOBAL_INDEX) noexcept {
        if (a_CONSTRAINT_GLOBAL_INDEX >= 0 &&
            a_CONSTRAINT_GLOBAL_INDEX <
                static_cast<int>(
                    m_constraint_violation_counts_greater.size())) {
            m_constraint_violation_counts_greater[a_CONSTRAINT_GLOBAL_INDEX]++;
        }
    }

    /*************************************************************************/
    inline int violation_count_less(
        const int a_CONSTRAINT_GLOBAL_INDEX) const noexcept {
        if (a_CONSTRAINT_GLOBAL_INDEX >= 0 &&
            a_CONSTRAINT_GLOBAL_INDEX <
                static_cast<int>(m_constraint_violation_counts_less.size())) {
            return m_constraint_violation_counts_less
                [a_CONSTRAINT_GLOBAL_INDEX];
        }
        return 0;
    }

    /*************************************************************************/
    inline int violation_count_greater(
        const int a_CONSTRAINT_GLOBAL_INDEX) const noexcept {
        if (a_CONSTRAINT_GLOBAL_INDEX >= 0 &&
            a_CONSTRAINT_GLOBAL_INDEX <
                static_cast<int>(
                    m_constraint_violation_counts_greater.size())) {
            return m_constraint_violation_counts_greater
                [a_CONSTRAINT_GLOBAL_INDEX];
        }
        return 0;
    }

    /*************************************************************************/
    inline int violation_count(
        const int a_CONSTRAINT_GLOBAL_INDEX) const noexcept {
        return this->violation_count_less(a_CONSTRAINT_GLOBAL_INDEX) +
               this->violation_count_greater(a_CONSTRAINT_GLOBAL_INDEX);
    }

    /*************************************************************************/
    inline int violation_count(
        const model_component::Constraint<T_Variable, T_Expression>*
            a_CONSTRAINT_PTR) const noexcept {
        return this->violation_count(a_CONSTRAINT_PTR->global_index());
    }

    /*************************************************************************/
    inline int violation_count(
        const model_component::Constraint<T_Variable, T_Expression>*
                            a_CONSTRAINT_PTR,
        const T_Expression& a_CONSTRAINT_VALUE) const noexcept {
        const int GLOBAL_INDEX = a_CONSTRAINT_PTR->global_index();
        switch (a_CONSTRAINT_PTR->sense()) {
            case model_component::ConstraintSense::Less:
                return this->violation_count_less(GLOBAL_INDEX);
            case model_component::ConstraintSense::Greater:
                return this->violation_count_greater(GLOBAL_INDEX);
            case model_component::ConstraintSense::Equal:
                return (a_CONSTRAINT_VALUE > 0)
                           ? this->violation_count_less(GLOBAL_INDEX)
                           : this->violation_count_greater(GLOBAL_INDEX);
            default:
                return 0;
        }
    }

    /*************************************************************************/
    inline double primal_intensity(void) const noexcept {
        return m_primal_intensity.value();
    }

    /*************************************************************************/
    inline double dual_intensity(void) const noexcept {
        return m_dual_intensity.value();
    }

    /*************************************************************************/
    inline void update(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const int a_ITERATION) noexcept {
        this->update(a_MOVE, a_ITERATION, 0, nullptr);
    }

    /*************************************************************************/
    inline void update(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const int                                           a_ITERATION,     //
        const int                                           a_RANDOM_WIDTH,  //
        std::mt19937* a_mt19937_ptr) noexcept {
        for (const auto& alteration : a_MOVE.general.alterations) {
            if (alteration.first->value() == alteration.second) {
                continue;
            }

            int randomness = 0;
            if (a_RANDOM_WIDTH > 0) {
                randomness =
                    (*a_mt19937_ptr)() % (2 * a_RANDOM_WIDTH) - a_RANDOM_WIDTH;
            }

            alteration.first->set_local_last_update_iteration(a_ITERATION +
                                                              randomness);
            alteration.first->set_global_last_update_iteration(
                m_primal_intensity.total_count());

            const int VARIABLE_GLOBAL_INDEX = alteration.first->global_index();
            m_primal_intensity.update_with_previous_count(
                m_variable_update_counts[VARIABLE_GLOBAL_INDEX]);
            m_variable_update_counts[VARIABLE_GLOBAL_INDEX]++;
        }

        for (const auto& constraint_ptr :
             m_model_ptr->current_violative_constraint_ptrs()) {
            const int CONSTRAINT_GLOBAL_INDEX = constraint_ptr->global_index();
            const int PREVIOUS_COUNT =
                m_constraint_violation_counts_less[CONSTRAINT_GLOBAL_INDEX] +
                m_constraint_violation_counts_greater[CONSTRAINT_GLOBAL_INDEX];
            m_dual_intensity.update_with_previous_count(PREVIOUS_COUNT);

            if (constraint_ptr->is_less_or_equal() &&
                constraint_ptr->positive_part() > constant::EPSILON) {
                m_constraint_violation_counts_less[CONSTRAINT_GLOBAL_INDEX]++;
            }
            if (constraint_ptr->is_greater_or_equal() &&
                constraint_ptr->negative_part() > constant::EPSILON) {
                m_constraint_violation_counts_greater
                    [CONSTRAINT_GLOBAL_INDEX]++;
            }
        }
    }

    /*************************************************************************/
    inline void reset_local_last_update_iterations(void) {
        auto& variable_ptrs = m_model_ptr->reference().variable.variable_ptrs;
        for (auto&& variable_ptr : variable_ptrs) {
            variable_ptr->reset_local_last_update_iteration();
        }
    }

    /*************************************************************************/
    inline long long total_update_count(void) const noexcept {
        return m_primal_intensity.total_count();
    }

    /*************************************************************************/
    inline double total_update_count_reciprocal(void) const noexcept {
        return m_primal_intensity.total_count_reciprocal();
    }

    /*************************************************************************/
    inline long long total_violation_count(void) const noexcept {
        return m_dual_intensity.total_count();
    }

    /*************************************************************************/
    inline double total_violation_count_reciprocal(void) const noexcept {
        return m_dual_intensity.total_count_reciprocal();
    }
};
}  // namespace printemps::solver

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
