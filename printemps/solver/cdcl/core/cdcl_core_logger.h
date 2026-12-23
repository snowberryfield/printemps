/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_LOGGER_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_LOGGER_H__

#include "cdcl_core_constants.h"
#include "cdcl_core_state_manager.h"
#include "cdcl_iteration_event_type.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Formats and prints CDCLCore search progress tables and post-search conflict
 * constraint summaries.
 */
class CDCLCoreLogger {
   private:
    const CDCLStaticModel*      m_static_model_ptr;
    const CDCLCoreStateManager* m_state_manager_ptr;
    const option::Option*       m_option_ptr;

    /*************************************************************************/
    inline std::string format_constraint_reference(
        const CDCLConstraintReference& a_REFERENCE,
        const size_t                   a_MAX_NAME_LENGTH =
            CDCLCoreConstant::DEFAULT_MAX_CONSTRAINT_NAME_LENGTH) const {
        if (a_REFERENCE.type == CDCLConstraintType::NONE ||
            a_REFERENCE.index == CDCLCoreConstant::NO_CONSTRAINT) {
            return "-";
        }

        std::string raw_name = "";
        if (a_REFERENCE.type != CDCLConstraintType::CLAUSE &&
            m_static_model_ptr != nullptr) {
            const auto* CONSTRAINT_PTR =
                m_static_model_ptr->original_constraint_ptr(a_REFERENCE);
            if (CONSTRAINT_PTR != nullptr && !CONSTRAINT_PTR->name().empty()) {
                raw_name = CONSTRAINT_PTR->name();
            }
        }

        if (raw_name.empty()) {
            raw_name = CDCLConstraintTypeInverseMap.at(a_REFERENCE.type) + "#" +
                       std::to_string(a_REFERENCE.index);
        }

        if (raw_name.size() > a_MAX_NAME_LENGTH) {
            raw_name = raw_name.substr(0, a_MAX_NAME_LENGTH);
        }

        return raw_name;
    }

   public:
    /*************************************************************************/
    CDCLCoreLogger(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        m_static_model_ptr  = nullptr;
        m_state_manager_ptr = nullptr;
        m_option_ptr        = nullptr;
    }

    /*************************************************************************/
    inline void setup(const CDCLStaticModel*      a_STATIC_MODEL_PTR,
                      const CDCLCoreStateManager* a_STATE_MANAGER_PTR,
                      const option::Option*       a_OPTION_PTR) noexcept {
        m_static_model_ptr  = a_STATIC_MODEL_PTR;
        m_state_manager_ptr = a_STATE_MANAGER_PTR;
        m_option_ptr        = a_OPTION_PTR;
    }

    /*************************************************************************/
    inline void print_table_header(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        utility::print(
            "---------+-------+----------------------+-------+-------------+---"
            "-------+------",
            true);
        utility::print(
            "Iteration| Level |       Assigned       | Confl.|  Intensity  | "
            "Conflict |  Hits",
            true);
        utility::print(
            "         |       |     (Total / %)      |       | "
            "Var./Constr.|Constraint|      ",
            true);
        utility::print(
            "---------+-------+----------------------+-------+-------------+---"
            "-------+------",
            true);
    }

    /*************************************************************************/
    inline void print_table_initial(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        this->print_table_body(CDCLIterationEventType::None,
                               a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_table_body(const CDCLIterationEventType a_EVENT_TYPE,
                                 const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT || m_state_manager_ptr == nullptr) {
            return;
        }

        const int ASSIGNED_VARIABLES =
            m_state_manager_ptr->number_of_assigned_variables();
        const int TOTAL_VARIABLES =
            m_state_manager_ptr->model().number_of_variables();
        const double ASSIGNED_PERCENTAGE =
            (TOTAL_VARIABLES > 0)
                ? (ASSIGNED_VARIABLES * 100.0 / TOTAL_VARIABLES)
                : 0.0;

        char suffix = ' ';
        if (a_EVENT_TYPE == CDCLIterationEventType::Restart) {
            suffix = 'r';
        } else if (a_EVENT_TYPE == CDCLIterationEventType::Backjump) {
            suffix = 'b';
        }

        std::string color_feasible_begin = "";
        std::string color_feasible_end   = "";

        if (utility::is_styling_enabled()) {
            if (TOTAL_VARIABLES > 0 && ASSIGNED_VARIABLES == TOTAL_VARIABLES) {
                color_feasible_begin = constant::CYAN;
                color_feasible_end   = constant::NO_COLOR;
            }
        }

        const auto LAST_CONFLICT =
            m_state_manager_ptr->last_conflict_constraint();
        std::string constraint_name = "-";
        int64_t     hits            = -1;
        if (LAST_CONFLICT.type != CDCLConstraintType::NONE &&
            LAST_CONFLICT.index != CDCLCoreConstant::NO_CONSTRAINT) {
            hits = m_state_manager_ptr->conflict_count(LAST_CONFLICT);
            constraint_name = this->format_constraint_reference(
                LAST_CONFLICT, CDCLCoreConstant::TABLE_CONSTRAINT_NAME_LENGTH);
        }

        char assigned_buffer[64];
        std::snprintf(assigned_buffer, sizeof(assigned_buffer),
                      "%6d/%6d (%s%5.1f%%%s)", ASSIGNED_VARIABLES,
                      TOTAL_VARIABLES, color_feasible_begin.c_str(),
                      ASSIGNED_PERCENTAGE, color_feasible_end.c_str());

        char        intensity_buffer[32];
        const auto& DECISION_INTENSITY =
            m_state_manager_ptr->decision_intensity();
        const auto& CONFLICT_INTENSITY =
            m_state_manager_ptr->conflict_intensity();
        if (DECISION_INTENSITY.total_count() > 0 &&
            CONFLICT_INTENSITY.total_count() > 0) {
            std::snprintf(intensity_buffer, sizeof(intensity_buffer),
                          " %5.3f/%-5.3f ", DECISION_INTENSITY.value(),
                          CONFLICT_INTENSITY.value());
        } else if (DECISION_INTENSITY.total_count() > 0) {
            std::snprintf(intensity_buffer, sizeof(intensity_buffer),
                          " %5.3f/  -   ", DECISION_INTENSITY.value());
        } else {
            std::snprintf(intensity_buffer, sizeof(intensity_buffer),
                          "   -  /  -   ");
        }

        char conflict_buffer[32];
        std::snprintf(conflict_buffer, sizeof(conflict_buffer), " %-8s ",
                      constraint_name.c_str());

        char hits_buffer[16];
        if (hits >= 0) {
            std::snprintf(hits_buffer, sizeof(hits_buffer), "%6d",
                          static_cast<int>(hits));
        } else {
            std::snprintf(hits_buffer, sizeof(hits_buffer), "     -");
        }

        std::printf(
            "%s%c|%s|%s|%s|%s|%s|%s\n",
            utility::int_format(m_state_manager_ptr->iteration(), 8)
                .c_str(),  //
            suffix,        //
            (utility::int_format(m_state_manager_ptr->current_decision_level(),
                                 6) +
             " ")
                .c_str(),     //
            assigned_buffer,  //
            (utility::int_format(m_state_manager_ptr->number_of_conflicts(),
                                 6) +
             " ")
                .c_str(),      //
            intensity_buffer,  //
            conflict_buffer,   //
            hits_buffer);
    }

    /*************************************************************************/
    inline void print_table_footer(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        utility::print(
            "---------+-------+----------------------+-------+-------------+---"
            "-------+------",
            true);
        utility::print_info(  //
            " -- r: Search was restarted from decision level 0.", true);
        utility::print_info(  //
            " -- b: Non-chronological backjump was performed by conflict "
            "analysis.",
            true);
        utility::print_single_line(true);
    }

    /*************************************************************************/
    inline void print_conflict_constraints_summary(void) const {
        if (m_state_manager_ptr == nullptr || m_option_ptr == nullptr ||
            m_state_manager_ptr->number_of_conflicts() == 0 ||
            m_option_ptr->output.verbose < option::verbose::Outer) {
            return;
        }

        auto sorted_counts =
            m_state_manager_ptr->collect_nonzero_conflict_counts();
        std::sort(sorted_counts.begin(), sorted_counts.end(),
                  [](const auto& a_FIRST, const auto& a_SECOND) {
                      return a_FIRST.second > a_SECOND.second;
                  });

        std::string top_string = "";
        for (size_t rank_index = 0;
             rank_index <
             std::min<size_t>(
                 CDCLCoreConstant::SUMMARY_TOP_CONFLICT_CONSTRAINTS_COUNT,
                 sorted_counts.size());
             rank_index++) {
            if (rank_index > 0) {
                top_string += ", ";
            }
            top_string += this->format_constraint_reference(
                              sorted_counts[rank_index].first) +
                          " (" +
                          std::to_string(sorted_counts[rank_index].second) +
                          " hits)";
        }

        const double REPEATED_RATIO =
            (m_state_manager_ptr->number_of_conflicts() > 0)
                ? (100.0 *
                   m_state_manager_ptr->repeated_conflict_constraints_count() /
                   m_state_manager_ptr->number_of_conflicts())
                : 0.0;

        utility::print_info(
            " -- CDCL conflict constraints: Unique=" +
                std::to_string(
                    m_state_manager_ptr->unique_conflict_constraints_count()) +
                ", Repeated=" +
                std::to_string(m_state_manager_ptr
                                   ->repeated_conflict_constraints_count()) +
                " (" + utility::to_string(REPEATED_RATIO, "%.1f") +
                "%), Top: " + top_string,
            true);
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
