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

    std::vector<std::string>                         variable_names;
    std::vector<std::string>                         constraint_names;
    utility::FixedSizeHashMap<std::string_view, int> variable_name_to_index_map;
    utility::FixedSizeHashMap<std::string_view, int>
        constraint_name_to_index_map;
    int indexed_variables_size;
    int indexed_constraints_size;

    /*************************************************************************/
    MIP(void) {
        this->initialize();
    }

    /*************************************************************************/
    explicit MIP(const std::string &a_FILE_NAME) {
        this->initialize();
        this->read(a_FILE_NAME);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->name.clear();
        this->variables.clear();
        this->constraints.clear();
        this->objective.initialize();
        this->variable_names.clear();
        this->constraint_names.clear();
        this->variable_name_to_index_map.initialize();
        this->constraint_name_to_index_map.initialize();
        this->indexed_variables_size   = 0;
        this->indexed_constraints_size = 0;
    }

    /*************************************************************************/
    inline void setup_variable_name_to_index_map(void) {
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
    inline void ensure_variable_name_to_index_map(void) {
        if (this->indexed_variables_size !=
            static_cast<int>(this->variables.size())) {
            this->setup_variable_name_to_index_map();
        }
    }

    /*************************************************************************/
    inline void setup_constraint_name_to_index_map(void) {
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
    inline void ensure_constraint_name_to_index_map(void) {
        if (this->indexed_constraints_size !=
            static_cast<int>(this->constraints.size())) {
            this->setup_constraint_name_to_index_map();
        }
    }

    /*************************************************************************/
    inline MIPVariable &variable(const std::string_view &a_NAME) {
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
    inline const MIPVariable &variable(const std::string_view &a_NAME) const {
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
    inline MIPConstraint &constraint(const std::string_view &a_NAME) {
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
    inline const MIPConstraint &constraint(
        const std::string_view &a_NAME) const {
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
    inline void        read(const std::string &a_FILE_NAME);
    inline void        read_mps(const std::string &a_FILE_NAME);
    inline void        read_lp(const std::string &a_FILE_NAME);
    inline std::string to_mps_string(void) const;
    inline std::string to_lp_string(void) const;
    inline void        write(const std::string &a_FILE_NAME) const;
    inline void        write_mps(const std::string &a_FILE_NAME) const;
    inline void        write_lp(const std::string &a_FILE_NAME) const;
};
}  // namespace printemps::mip

#include "mps/mps_reader.h"
#include "mps/mps_writer.h"
#include "lp/lp_reader.h"
#include "lp/lp_writer.h"

namespace printemps::mip {
/*****************************************************************************/
inline void MIP::read(const std::string &a_FILE_NAME) {
    const std::string EXTENSION =
        utility::to_lowercase(utility::extract_extension(a_FILE_NAME));
    if (EXTENSION == "mps") {
        this->read_mps(a_FILE_NAME);
    } else if (EXTENSION == "lp") {
        this->read_lp(a_FILE_NAME);
    } else {
        throw std::runtime_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Unsupported MIP file extension: " + EXTENSION));
    }
}

/*****************************************************************************/
inline void MIP::read_mps(const std::string &a_FILE_NAME) {
    mps::MPSReader::read(a_FILE_NAME, this);
}

/*****************************************************************************/
inline void MIP::read_lp(const std::string &a_FILE_NAME) {
    lp::LPReader::read(a_FILE_NAME, this);
}

/*****************************************************************************/
inline std::string MIP::to_mps_string(void) const {
    return mps::MPSWriter::to_string(*this);
}

/*****************************************************************************/
inline std::string MIP::to_lp_string(void) const {
    return lp::LPWriter::to_string(*this);
}

/*****************************************************************************/
inline void MIP::write(const std::string &a_FILE_NAME) const {
    const std::string EXTENSION =
        utility::to_lowercase(utility::extract_extension(a_FILE_NAME));
    if (EXTENSION == "mps") {
        this->write_mps(a_FILE_NAME);
    } else if (EXTENSION == "lp") {
        this->write_lp(a_FILE_NAME);
    } else {
        throw std::runtime_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Unsupported MIP file extension: " + EXTENSION));
    }
}

/*****************************************************************************/
inline void MIP::write_mps(const std::string &a_FILE_NAME) const {
    mps::MPSWriter::write(a_FILE_NAME, *this);
}

/*****************************************************************************/
inline void MIP::write_lp(const std::string &a_FILE_NAME) const {
    lp::LPWriter::write(a_FILE_NAME, *this);
}
}  // namespace printemps::mip
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
