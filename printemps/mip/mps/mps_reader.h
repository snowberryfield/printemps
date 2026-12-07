/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_MPS_MPS_READER_H__
#define PRINTEMPS_MIP_MPS_MPS_READER_H__

#include "mps_bound_type.h"
#include "mps_read_mode.h"

namespace printemps::mip::mps {
/*****************************************************************************/
class MPSReader {
   private:
    MIP *m_mip_ptr;
    int  m_last_column_id;

   public:
    /*************************************************************************/
    MPSReader(void) {
        this->initialize();
    }

    /*************************************************************************/
    explicit MPSReader(MIP *a_mip_ptr) {
        this->setup(a_mip_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        m_mip_ptr        = nullptr;
        m_last_column_id = -1;
    }

    /*************************************************************************/
    inline void setup(MIP *a_mip_ptr) noexcept {
        this->initialize();
        m_mip_ptr = a_mip_ptr;
    }

    /*************************************************************************/
    inline double parse_value(const std::string_view &a_VALUE_SV) const {
        return parse_double(a_VALUE_SV, "MPS");
    }

    /*************************************************************************/
    inline void parse_name(const std::vector<std::string_view> &a_ITEMS) {
        const std::size_t ITEMS_SIZE = a_ITEMS.size();

        if (ITEMS_SIZE > 2) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The MPS file has something wrong in NAME section."));
        }

        if (ITEMS_SIZE == 1 &&
            utility::to_uppercase(a_ITEMS.front()) == "NAME") {
            m_mip_ptr->name = "";
        } else {
            m_mip_ptr->name = std::string(a_ITEMS.back());
        }
    }

    /*************************************************************************/
    inline void parse_objsense(const std::vector<std::string_view> &a_ITEMS) {
        const std::size_t ITEMS_SIZE = a_ITEMS.size();

        if (ITEMS_SIZE > 2) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The MPS file has something wrong in OBJSENSE section."));
        }

        if (ITEMS_SIZE == 1 &&
            utility::to_uppercase(a_ITEMS.front()) == "OBJSENSE") {
            m_mip_ptr->objective.is_minimization = true;
        } else {
            const auto TOKEN = utility::to_uppercase(a_ITEMS.back());
            if (TOKEN == "MINIMIZATION" || TOKEN == "MINIMIZE" ||
                TOKEN == "MIN") {
                m_mip_ptr->objective.is_minimization = true;
            } else if (TOKEN == "MAXIMIZATION" || TOKEN == "MAXIMIZE" ||
                       TOKEN == "MAX") {
                m_mip_ptr->objective.is_minimization = false;
            } else {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The MPS file has something wrong in OBJSENSE section."));
            }
        }
    }

    /*************************************************************************/
    inline void parse_objname(const std::vector<std::string_view> &a_ITEMS) {
        const std::size_t ITEMS_SIZE = a_ITEMS.size();

        if (ITEMS_SIZE > 2) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The MPS file has something wrong in OBJNAME section."));
        }

        if (ITEMS_SIZE == 1 &&
            utility::to_uppercase(a_ITEMS.front()) == "OBJNAME") {
            m_mip_ptr->objective.name = "";
        } else {
            m_mip_ptr->objective.name = std::string(a_ITEMS.back());
        }
    }

    /*************************************************************************/
    inline void parse_rows(const std::vector<std::string_view> &a_ITEMS) {
        const std::size_t ITEMS_SIZE = a_ITEMS.size();

        if (ITEMS_SIZE < 2) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The MPS file has something wrong in ROWS section."));
        }

        const auto &SENSE_SV    = a_ITEMS[0];
        const auto &ROW_NAME_SV = a_ITEMS[1];

        const std::string ROW_NAME(ROW_NAME_SV);

        if (SENSE_SV[0] == 'N' && (m_mip_ptr->objective.name.empty() ||
                                   ROW_NAME == m_mip_ptr->objective.name)) {
            m_mip_ptr->objective.name = ROW_NAME;
            return;
        }

        MIPConstraintSense sense;
        switch (SENSE_SV[0]) {
            case 'L': {
                sense = MIPConstraintSense::Less;
                break;
            }
            case 'E': {
                sense = MIPConstraintSense::Equal;
                break;
            }
            case 'G': {
                sense = MIPConstraintSense::Greater;
                break;
            }
            default: {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The MPS file has something wrong in ROWS section."));
            }
        }

        m_mip_ptr->constraints.emplace_back();
        auto &constraint = m_mip_ptr->constraints.back();
        constraint.sense = sense;
        constraint.name  = ROW_NAME;
        m_mip_ptr->constraint_names.emplace_back(ROW_NAME);
    }

    /*************************************************************************/
    inline void parse_columns(const std::vector<std::string_view> &a_ITEMS,
                              MIPVariableType *a_variable_type_ptr) {
        const std::size_t ITEMS_SIZE = a_ITEMS.size();

        if (ITEMS_SIZE < 3 || (ITEMS_SIZE & 1) == 0) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The MPS file has something wrong in COLUMNS section."));
        }

        if (a_ITEMS[2].size() > 0 && a_ITEMS[2].front() == '\'') {
            if (a_ITEMS[2] == "'INTORG'") {
                *a_variable_type_ptr = MIPVariableType::Integer;
                return;
            } else if (a_ITEMS[2] == "'INTEND'") {
                *a_variable_type_ptr = MIPVariableType::Continuous;
                return;
            }
        }

        m_mip_ptr->ensure_constraint_name_to_index_map();

        const auto &COLUMN_NAME_SV = a_ITEMS[0];
        int         column_id      = -1;

        if (m_last_column_id >= 0 &&
            m_mip_ptr->variables[m_last_column_id].name == COLUMN_NAME_SV) {
            column_id = m_last_column_id;
        } else {
            column_id = static_cast<int>(m_mip_ptr->variables.size());
            m_mip_ptr->variables.emplace_back();
            auto &variable = m_mip_ptr->variables.back();
            variable.type  = *a_variable_type_ptr;
            variable.name  = std::string(COLUMN_NAME_SV);
            m_mip_ptr->variable_names.emplace_back(variable.name);
            m_last_column_id = column_id;
        }

        const int WIDTH = static_cast<int>((ITEMS_SIZE - 1) / 2);

        for (int i = 0; i < WIDTH; i++) {
            const int K = 2 * i;

            const auto &EXPRESSION_NAME_SV = a_ITEMS[K + 1];
            const auto &SENSITIVITY_SV     = a_ITEMS[K + 2];

            const double SENSITIVITY = this->parse_value(SENSITIVITY_SV);
            if (std::fabs(SENSITIVITY) < constant::EPSILON_10) {
                continue;
            }

            const auto &OBJ_NAME = m_mip_ptr->objective.name;
            if (!OBJ_NAME.empty() && EXPRESSION_NAME_SV == OBJ_NAME) {
                m_mip_ptr->objective.sensitivities.emplace_back(column_id,
                                                                SENSITIVITY);
            } else {
                const int CONSTRAINT_ID =
                    m_mip_ptr->constraint_name_to_index_map.at(
                        EXPRESSION_NAME_SV, -1);
                if (CONSTRAINT_ID >= 0) {
                    m_mip_ptr->constraints[CONSTRAINT_ID]
                        .sensitivities.emplace_back(column_id, SENSITIVITY);
                } else {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "An undefined constraint or objective function "
                        "name is specified in COLUMNS section: " +
                            std::string(EXPRESSION_NAME_SV)));
                }
            }
        }
    }

    /*************************************************************************/
    inline void parse_rhs(const std::vector<std::string_view> &a_ITEMS) {
        const std::size_t ITEMS_SIZE = a_ITEMS.size();

        if (ITEMS_SIZE < 3 || (ITEMS_SIZE & 1) == 0) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The MPS file has something wrong in RHS section."));
        }

        m_mip_ptr->ensure_constraint_name_to_index_map();

        const int WIDTH = static_cast<int>((ITEMS_SIZE - 1) / 2);
        for (int i = 0; i < WIDTH; i++) {
            const int K = 2 * i;

            const auto &ROW_NAME_SV = a_ITEMS[K + 1];
            const auto &RHS_SV      = a_ITEMS[K + 2];

            const int CONSTRAINT_ID =
                m_mip_ptr->constraint_name_to_index_map.at(ROW_NAME_SV, -1);
            if (CONSTRAINT_ID >= 0) {
                m_mip_ptr->constraints[CONSTRAINT_ID].rhs =
                    this->parse_value(RHS_SV);
            } else if (!m_mip_ptr->objective.name.empty() &&
                       ROW_NAME_SV == m_mip_ptr->objective.name) {
                m_mip_ptr->objective.constant = -this->parse_value(RHS_SV);
            }
        }
    }

    /*************************************************************************/
    inline void parse_range(const std::vector<std::string_view> &a_ITEMS) {
        const std::size_t ITEMS_SIZE = a_ITEMS.size();

        if (ITEMS_SIZE < 3 || (ITEMS_SIZE & 1) == 0) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The MPS file has something wrong in RANGES section."));
        }

        if (m_mip_ptr->indexed_constraints_size == 0 &&
            !m_mip_ptr->constraints.empty()) {
            m_mip_ptr->setup_constraint_name_to_index_map();
        }

        std::string name;
        std::string name_new;
        double      range = 0.0;

        const int WIDTH = static_cast<int>((ITEMS_SIZE - 1) / 2);
        for (int i = 0; i < WIDTH; i++) {
            const int K = 2 * i;

            const auto &ROW_NAME_SV = a_ITEMS[K + 1];
            name                    = std::string(ROW_NAME_SV);
            name_new                = name + "_range";

            const auto &RANGE_SV = a_ITEMS[K + 2];
            range                = this->parse_value(RANGE_SV);

            const int CONSTRAINT_ID =
                m_mip_ptr->constraint_name_to_index_map.at(ROW_NAME_SV, -1);
            if (CONSTRAINT_ID < 0) {
                continue;
            }

            if (m_mip_ptr->constraints.size() ==
                m_mip_ptr->constraints.capacity()) {
                m_mip_ptr->constraints.reserve(
                    m_mip_ptr->constraints.size() * 2 + 16);
                m_mip_ptr->setup_constraint_name_to_index_map();
            }
            m_mip_ptr->constraints.emplace_back();
            auto &constraint     = m_mip_ptr->constraints[CONSTRAINT_ID];
            auto &constraint_new = m_mip_ptr->constraints.back();

            constraint_new.name          = name_new;
            constraint_new.sensitivities = constraint.sensitivities;
            const double FABS_RANGE      = std::fabs(range);

            switch (constraint.sense) {
                case MIPConstraintSense::Less: {
                    constraint_new.sense = MIPConstraintSense::Greater;
                    constraint_new.rhs   = constraint.rhs - FABS_RANGE;
                    break;
                }
                case MIPConstraintSense::Greater: {
                    constraint_new.sense = MIPConstraintSense::Less;
                    constraint_new.rhs   = constraint.rhs + FABS_RANGE;
                    break;
                }
                case MIPConstraintSense::Equal: {
                    if (range > 0) {
                        constraint.sense     = MIPConstraintSense::Greater;
                        constraint_new.sense = MIPConstraintSense::Less;
                        constraint_new.rhs   = constraint.rhs + FABS_RANGE;
                    } else {
                        constraint.sense     = MIPConstraintSense::Less;
                        constraint_new.sense = MIPConstraintSense::Greater;
                        constraint_new.rhs   = constraint.rhs - FABS_RANGE;
                    }
                    break;
                }
                default: {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "The MPS file has something wrong in RANGES section."));
                }
            }

            m_mip_ptr->constraint_names.emplace_back(name_new);
        }
    }

    /*************************************************************************/
    inline void parse_bounds(const std::vector<std::string_view> &a_ITEMS) {
        const std::size_t ITEMS_SIZE = a_ITEMS.size();

        if (ITEMS_SIZE < 3) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The MPS file has something wrong in BOUNDS section."));
        }

        const auto &COLUMN_NAME_SV = a_ITEMS[2];
        const auto &BOUND_TYPE_SV  = a_ITEMS.front();

        if (m_mip_ptr->indexed_variables_size == 0 &&
            !m_mip_ptr->variables.empty()) {
            m_mip_ptr->setup_variable_name_to_index_map();
        }

        int column_id = -1;
        if (m_last_column_id >= 0 &&
            m_mip_ptr->variables[m_last_column_id].name == COLUMN_NAME_SV) {
            column_id = m_last_column_id;
        } else {
            column_id =
                m_mip_ptr->variable_name_to_index_map.at(COLUMN_NAME_SV, -1);
            if (column_id < 0) {
                column_id = static_cast<int>(m_mip_ptr->variables.size());
                m_mip_ptr->variables.emplace_back();
                auto &variable = m_mip_ptr->variables.back();
                variable.type  = MIPVariableType::Continuous;
                variable.name  = std::string(COLUMN_NAME_SV);
                m_mip_ptr->variable_names.emplace_back(variable.name);
                m_mip_ptr->setup_variable_name_to_index_map();
            }
            m_last_column_id = column_id;
        }

        const auto BOUND_TYPE = bound_type_map(BOUND_TYPE_SV);
        auto      &variable   = m_mip_ptr->variables[column_id];

        if (a_ITEMS.size() == 3) {
            switch (BOUND_TYPE) {
                case MPSBoundType::FR:
                    variable.is_bound_defined       = true;
                    variable.integer_lower_bound    = constant::INT_HALF_MIN;
                    variable.integer_upper_bound    = constant::INT_HALF_MAX;
                    variable.continuous_lower_bound = -HUGE_VAL;
                    variable.continuous_upper_bound = HUGE_VAL;
                    break;

                case MPSBoundType::BV:
                    variable.type                   = MIPVariableType::Integer;
                    variable.is_bound_defined       = true;
                    variable.integer_lower_bound    = 0;
                    variable.integer_upper_bound    = 1;
                    variable.continuous_lower_bound = 0.0;
                    variable.continuous_upper_bound = 1.0;
                    break;

                case MPSBoundType::MI:
                    variable.is_bound_defined       = true;
                    variable.integer_lower_bound    = constant::INT_HALF_MIN;
                    variable.integer_upper_bound    = 0;
                    variable.continuous_lower_bound = -HUGE_VAL;
                    variable.continuous_upper_bound = 0.0;
                    break;

                case MPSBoundType::PL:
                    variable.is_bound_defined       = true;
                    variable.integer_lower_bound    = 0;
                    variable.integer_upper_bound    = constant::INT_HALF_MAX;
                    variable.continuous_lower_bound = 0.0;
                    variable.continuous_upper_bound = HUGE_VAL;
                    break;

                default:
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "The MPS file has something wrong in BOUNDS section."));
            }
        } else if (a_ITEMS.size() == 4) {
            const auto  &VALUE_SV         = a_ITEMS[3];
            const double CONTINUOUS_VALUE = this->parse_value(VALUE_SV);
            const int    INTEGER_VALUE    = static_cast<int>(CONTINUOUS_VALUE);

            switch (BOUND_TYPE) {
                case MPSBoundType::LO:
                    variable.is_bound_defined       = true;
                    variable.integer_lower_bound    = INTEGER_VALUE;
                    variable.continuous_lower_bound = CONTINUOUS_VALUE;
                    break;

                case MPSBoundType::LI:
                    variable.type                   = MIPVariableType::Integer;
                    variable.is_bound_defined       = true;
                    variable.integer_lower_bound    = INTEGER_VALUE;
                    variable.continuous_lower_bound = CONTINUOUS_VALUE;
                    break;

                case MPSBoundType::UP:
                    variable.is_bound_defined       = true;
                    variable.integer_upper_bound    = INTEGER_VALUE;
                    variable.continuous_upper_bound = CONTINUOUS_VALUE;
                    break;

                case MPSBoundType::UI:
                    variable.type                   = MIPVariableType::Integer;
                    variable.is_bound_defined       = true;
                    variable.integer_upper_bound    = INTEGER_VALUE;
                    variable.continuous_upper_bound = CONTINUOUS_VALUE;
                    break;

                case MPSBoundType::FX:
                    variable.is_bound_defined       = true;
                    variable.is_fixed               = true;
                    variable.integer_fixed_value    = INTEGER_VALUE;
                    variable.continuous_fixed_value = CONTINUOUS_VALUE;
                    variable.integer_lower_bound    = INTEGER_VALUE;
                    variable.integer_upper_bound    = INTEGER_VALUE;
                    variable.continuous_lower_bound = CONTINUOUS_VALUE;
                    variable.continuous_upper_bound = CONTINUOUS_VALUE;
                    break;

                default:
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "The MPS file has something wrong in BOUNDS section."));
            }
        } else {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The MPS file has something wrong in BOUNDS section."));
        }
    }

    /*************************************************************************/
    inline void read_string(const std::string_view &a_CONTENT) {
        m_mip_ptr->initialize();
        m_last_column_id = -1;

        const std::size_t ESTIMATED_LINES = static_cast<std::size_t>(
            std::count(a_CONTENT.begin(), a_CONTENT.end(), '\n') + 1);
        const std::size_t RESERVE_SIZE = ESTIMATED_LINES / 10 + 16;
        m_mip_ptr->constraints.reserve(RESERVE_SIZE);
        m_mip_ptr->variables.reserve(RESERVE_SIZE);
        m_mip_ptr->variable_names.reserve(RESERVE_SIZE);
        m_mip_ptr->constraint_names.reserve(RESERVE_SIZE);

        MPSReadMode     read_mode     = MPSReadMode::Initial;
        MIPVariableType variable_type = MIPVariableType::Continuous;

        bool is_valid         = false;
        bool is_read_name     = false;
        bool is_read_objsense = false;
        bool is_read_objname  = false;

        std::size_t       position = 0;
        const std::size_t SIZE     = a_CONTENT.size();

        std::vector<std::string_view> items;
        items.reserve(8);

        while (position < SIZE) {
            std::size_t line_end = position;
            while (line_end < SIZE && a_CONTENT[line_end] != '\n' &&
                   a_CONTENT[line_end] != '\r') {
                line_end++;
            }

            const std::size_t LINE_LENGTH = line_end - position;
            std::string_view  line_view =
                a_CONTENT.substr(position, LINE_LENGTH);

            position = line_end;
            while (position < SIZE && (a_CONTENT[position] == '\n' ||
                                       a_CONTENT[position] == '\r')) {
                position++;
            }

            if (line_view.empty()) {
                continue;
            }

            const char FIRST_CHAR = line_view[0];

            if (FIRST_CHAR != ' ' && FIRST_CHAR != '\t') {
                if (FIRST_CHAR == '*') {
                    continue;
                }

                utility::split_items(line_view, &items);

                if (items.empty()) {
                    continue;
                }

                auto first = items.front();

                if (!is_read_name && (first == "NAME" || first == "name" ||
                                      utility::to_uppercase(first) == "NAME")) {
                    read_mode = MPSReadMode::Name;
                    if (items.size() == 1) {
                        continue;
                    }
                }

                if (!is_read_objsense &&
                    (first == "OBJSENSE" || first == "objsense" ||
                     utility::to_uppercase(first) == "OBJSENSE")) {
                    read_mode = MPSReadMode::Objsense;
                    if (items.size() == 1) {
                        continue;
                    }
                }

                if (!is_read_objname &&
                    (first == "OBJNAME" || first == "objname" ||
                     utility::to_uppercase(first) == "OBJNAME")) {
                    read_mode = MPSReadMode::Objname;
                    if (items.size() == 1) {
                        continue;
                    }
                }

                if (items.size() == 1) {
                    const std::string TOKEN = utility::to_uppercase(first);
                    auto              it    = MPSReadModeMap.find(TOKEN);
                    if (it != MPSReadModeMap.end()) {
                        if (it->second == MPSReadMode::Endata) {
                            is_valid = true;
                            break;
                        }
                        read_mode = it->second;
                        continue;
                    }
                }
            } else {
                utility::split_items(line_view, &items);

                if (items.empty()) {
                    continue;
                }

                if (!items.front().empty() && items.front().front() == '*') {
                    continue;
                }
            }

            switch (read_mode) {
                case MPSReadMode::Name: {
                    this->parse_name(items);
                    is_read_name = true;
                    break;
                }
                case MPSReadMode::Objsense: {
                    this->parse_objsense(items);
                    is_read_objsense = true;
                    break;
                }
                case MPSReadMode::Objname: {
                    this->parse_objname(items);
                    is_read_objname = true;
                    break;
                }
                case MPSReadMode::Rows: {
                    this->parse_rows(items);
                    break;
                }
                case MPSReadMode::Columns: {
                    this->parse_columns(items, &variable_type);
                    break;
                }
                case MPSReadMode::Rhs: {
                    this->parse_rhs(items);
                    break;
                }
                case MPSReadMode::Ranges: {
                    this->parse_range(items);
                    break;
                }
                case MPSReadMode::Bounds: {
                    this->parse_bounds(items);
                    break;
                }
                default: {
                    break;
                }
            }
        }

        if (!is_valid) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__, "The MPS file is not valid."));
        }

        m_mip_ptr->ensure_variable_name_to_index_map();
        m_mip_ptr->ensure_constraint_name_to_index_map();

        /**
         * Default bounds for integer variables without explicit BOUNDS entries.
         */
        for (auto &&variable : m_mip_ptr->variables) {
            if (!variable.is_bound_defined &&
                variable.type == MIPVariableType::Integer) {
                variable.is_bounded             = true;
                variable.integer_lower_bound    = 0;
                variable.integer_upper_bound    = 1;
                variable.continuous_lower_bound = 0.0;
                variable.continuous_upper_bound = 1.0;
            }
        }
    }

    /*************************************************************************/
    inline void read(const std::string &a_FILE_NAME) {
        const std::string CONTENT = read_file_to_string(a_FILE_NAME, "MPS");
        this->read_string(CONTENT);
    }

    /*************************************************************************/
    static inline void read(const std::string &a_FILE_NAME, MIP *a_mip_ptr) {
        MPSReader reader(a_mip_ptr);
        reader.read(a_FILE_NAME);
    }

    /*************************************************************************/
    static inline void read_string(const std::string_view &a_CONTENT,
                                   MIP                    *a_mip_ptr) {
        MPSReader reader(a_mip_ptr);
        reader.read_string(a_CONTENT);
    }
};
}  // namespace printemps::mip::mps
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
