/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_MIP_H__
#define PRINTEMPS_MIP_MIP_H__

#include "mip_variable_type.h"
#include "mip_variable.h"
#include "mip_constraint_sense.h"
#include "mip_constraint.h"
#include "mip_objective.h"
#include "mip_utility.h"

namespace printemps::mip {
/*****************************************************************************/
struct MIP {
    std::string                name;
    std::vector<MIPVariable>   variables;
    std::vector<MIPConstraint> constraints;
    MIPObjective               objective;

    mutable utility::FixedSizeHashMap<std::string_view, int>
        variable_name_to_index_map;
    mutable utility::FixedSizeHashMap<std::string_view, int>
                constraint_name_to_index_map;
    mutable int indexed_variables_size;
    mutable int indexed_constraints_size;

    /*************************************************************************/
    MIP(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->name.clear();
        this->variables.clear();
        this->constraints.clear();
        this->objective.initialize();
        this->variable_name_to_index_map.initialize();
        this->constraint_name_to_index_map.initialize();
        this->indexed_variables_size   = 0;
        this->indexed_constraints_size = 0;
    }

    /*************************************************************************/
    inline void setup_variable_name_to_index_map(void) const {
        const int VARIABLES_SIZE = static_cast<int>(this->variables.size());
        std::vector<std::pair<std::string_view, int>> key_value_pairs(
            VARIABLES_SIZE);
        for (int i = 0; i < VARIABLES_SIZE; i++) {
            key_value_pairs[i] = {this->variables[i].name, i};
        }
        this->variable_name_to_index_map.setup(key_value_pairs, 1);
        this->indexed_variables_size = VARIABLES_SIZE;
    }

    /*************************************************************************/
    inline void ensure_variable_name_to_index_map(void) const {
        if (this->indexed_variables_size !=
            static_cast<int>(this->variables.size())) {
            this->setup_variable_name_to_index_map();
        }
    }

    /*************************************************************************/
    inline void setup_constraint_name_to_index_map(void) const {
        const int CONSTRAINTS_SIZE = static_cast<int>(this->constraints.size());
        std::vector<std::pair<std::string_view, int>> key_value_pairs(
            CONSTRAINTS_SIZE);
        for (int i = 0; i < CONSTRAINTS_SIZE; i++) {
            key_value_pairs[i] = {this->constraints[i].name, i};
        }
        this->constraint_name_to_index_map.setup(key_value_pairs, 1);
        this->indexed_constraints_size = CONSTRAINTS_SIZE;
    }

    /*************************************************************************/
    inline void ensure_constraint_name_to_index_map(void) const {
        if (this->indexed_constraints_size !=
            static_cast<int>(this->constraints.size())) {
            this->setup_constraint_name_to_index_map();
        }
    }

    /*************************************************************************/
    inline MIPVariable& variable(const std::string_view& a_NAME) {
        this->ensure_variable_name_to_index_map();
        const int INDEX = this->variable_name_to_index_map.at(a_NAME, -1);
        if (INDEX < 0) {
            throw std::out_of_range(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The specified variable name does not exist: " +
                    std::string(a_NAME)));
        }
        return this->variables[INDEX];
    }

    /*************************************************************************/
    inline const MIPVariable& variable(const std::string_view& a_NAME) const {
        this->ensure_variable_name_to_index_map();
        const int INDEX = this->variable_name_to_index_map.at(a_NAME, -1);
        if (INDEX < 0) {
            throw std::out_of_range(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The specified variable name does not exist: " +
                    std::string(a_NAME)));
        }
        return this->variables[INDEX];
    }

    /*************************************************************************/
    inline MIPConstraint& constraint(const std::string_view& a_NAME) {
        this->ensure_constraint_name_to_index_map();
        const int INDEX = this->constraint_name_to_index_map.at(a_NAME, -1);
        if (INDEX < 0) {
            throw std::out_of_range(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The specified constraint name does not exist: " +
                    std::string(a_NAME)));
        }
        return this->constraints[INDEX];
    }

    /*************************************************************************/
    inline const MIPConstraint& constraint(
        const std::string_view& a_NAME) const {
        this->ensure_constraint_name_to_index_map();
        const int INDEX = this->constraint_name_to_index_map.at(a_NAME, -1);
        if (INDEX < 0) {
            throw std::out_of_range(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The specified constraint name does not exist: " +
                    std::string(a_NAME)));
        }
        return this->constraints[INDEX];
    }
};
}  // namespace printemps::mip

#include "mps/mps_reader.h"
#include "mps/mps_writer.h"
#include "lp/lp_reader.h"
#include "lp/lp_writer.h"

namespace printemps::mip {
/*****************************************************************************/
inline void read_mps(const std::string& a_FILE_NAME, MIP* a_mip_ptr) {
    mps::MPSReader::read(a_FILE_NAME, a_mip_ptr);
}

/*****************************************************************************/
inline MIP read_mps(const std::string& a_FILE_NAME) {
    MIP mip;
    read_mps(a_FILE_NAME, &mip);
    return mip;
}

/*****************************************************************************/
inline void read_lp(const std::string& a_FILE_NAME, MIP* a_mip_ptr) {
    lp::LPReader::read(a_FILE_NAME, a_mip_ptr);
}

/*****************************************************************************/
inline MIP read_lp(const std::string& a_FILE_NAME) {
    MIP mip;
    read_lp(a_FILE_NAME, &mip);
    return mip;
}

/*****************************************************************************/
inline void read(const std::string& a_FILE_NAME, MIP* a_mip_ptr) {
    const std::string EXTENSION =
        utility::to_lowercase(utility::extract_extension(a_FILE_NAME));
    if (EXTENSION == "mps") {
        read_mps(a_FILE_NAME, a_mip_ptr);
    } else if (EXTENSION == "lp") {
        read_lp(a_FILE_NAME, a_mip_ptr);
    } else {
        throw std::runtime_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Unsupported MIP file extension: " + EXTENSION));
    }
}

/*****************************************************************************/
inline MIP read(const std::string& a_FILE_NAME) {
    MIP mip;
    read(a_FILE_NAME, &mip);
    return mip;
}

/*****************************************************************************/
inline std::string to_mps_string(const MIP& a_MIP) {
    return mps::MPSWriter::to_string(a_MIP);
}

/*****************************************************************************/
inline std::string to_lp_string(const MIP& a_MIP) {
    return lp::LPWriter::to_string(a_MIP);
}

/*****************************************************************************/
inline void write_mps(const std::string& a_FILE_NAME, const MIP& a_MIP) {
    mps::MPSWriter::write(a_FILE_NAME, a_MIP);
}

/*****************************************************************************/
inline void write_lp(const std::string& a_FILE_NAME, const MIP& a_MIP) {
    lp::LPWriter::write(a_FILE_NAME, a_MIP);
}

/*****************************************************************************/
inline void write(const std::string& a_FILE_NAME, const MIP& a_MIP) {
    const std::string EXTENSION =
        utility::to_lowercase(utility::extract_extension(a_FILE_NAME));
    if (EXTENSION == "mps") {
        write_mps(a_FILE_NAME, a_MIP);
    } else if (EXTENSION == "lp") {
        write_lp(a_FILE_NAME, a_MIP);
    } else {
        throw std::runtime_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Unsupported MIP file extension: " + EXTENSION));
    }
}
}  // namespace printemps::mip
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
