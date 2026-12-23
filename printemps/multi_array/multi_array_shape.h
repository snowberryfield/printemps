/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MULTI_ARRAY_MULTI_ARRAY_SHAPE_H__
#define PRINTEMPS_MULTI_ARRAY_MULTI_ARRAY_SHAPE_H__

#include <vector>
#include <string>
#include <numeric>
#include <algorithm>
#include "../utility/utility.h"

namespace printemps::multi_array {
/*****************************************************************************/
class MultiArrayShape {
   protected:
    int              m_index;
    int              m_number_of_dimensions;
    int              m_number_of_elements;
    int              m_max_digits;
    std::vector<int> m_shape;
    std::vector<int> m_strides;

    /*************************************************************************/
    inline void compute_strides(void) {
        m_strides.resize(m_number_of_dimensions);
        m_strides.at(m_number_of_dimensions - 1) = 1;
        std::partial_sum(m_shape.rbegin(),        //
                         m_shape.rend() - 1,      //
                         m_strides.rbegin() + 1,  //
                         std::multiplies<int>());
    }

   public:
    /*************************************************************************/
    MultiArrayShape(void)
        : m_index(0),
          m_number_of_dimensions(1),
          m_number_of_elements(1),
          m_max_digits(1),
          m_shape({1}),
          m_strides({1}) {
    }

    /*************************************************************************/
    MultiArrayShape(const int a_INDEX) {
        this->setup(a_INDEX, {1});
    }

    /*************************************************************************/
    MultiArrayShape(const int a_INDEX, const int a_NUMBER_OF_ELEMENTS) {
        this->setup(a_INDEX, {a_NUMBER_OF_ELEMENTS});
    }

    /*************************************************************************/
    MultiArrayShape(const int a_INDEX, const std::vector<int>& a_SHAPE) {
        this->setup(a_INDEX, a_SHAPE);
    }

    /*************************************************************************/
    inline void setup(const int a_INDEX, const std::vector<int>& a_SHAPE) {
        m_index = a_INDEX;
        if (a_SHAPE.empty()) {
            m_number_of_elements   = 1;
            m_number_of_dimensions = 1;
            m_shape                = {1};
            m_max_digits           = 1;
        } else {
            int64_t total_elements = 1;
            for (const auto SIZE : a_SHAPE) {
                if (SIZE < 0) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Dimension size must be non-negative (got " +
                            std::to_string(SIZE) + ")."));
                }
                if (SIZE == 0) {
                    total_elements = 0;
                    continue;
                }
                if (total_elements > std::numeric_limits<int>::max() / SIZE) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Total number of elements in MultiArrayShape overflows "
                        "int."));
                }
                total_elements *= SIZE;
            }
            m_number_of_elements   = static_cast<int>(total_elements);
            m_number_of_dimensions = static_cast<int>(a_SHAPE.size());
            m_shape                = a_SHAPE;
            m_max_digits =
                std::to_string(std::max(1, utility::max(a_SHAPE))).size();
        }
        this->compute_strides();
    }

    /*************************************************************************/
    inline int flat_index(
        const std::vector<int>& a_MULTI_DIMENSIONAL_INDEX) const {
        return std::inner_product(a_MULTI_DIMENSIONAL_INDEX.begin(),
                                  a_MULTI_DIMENSIONAL_INDEX.end(),
                                  m_strides.begin(), 0);
    }

    /*************************************************************************/
    inline std::vector<int> multi_dimensional_index(
        const int a_FLAT_INDEX) const {
        std::vector<int> result(m_number_of_dimensions);

        int remain = a_FLAT_INDEX;
        for (int i = 0; i < m_number_of_dimensions; i++) {
            result[i] = remain / m_strides[i];
            remain    = remain % m_strides[i];
        }
        return result;
    }

    /*************************************************************************/
    inline void update_multi_dimensional_index(
        std::vector<int>* a_multi_dimensional_index_ptr,
        const int         a_FLAT_INDEX) const {
        int remain = a_FLAT_INDEX;
        for (int i = 0; i < m_number_of_dimensions; i++) {
            (*a_multi_dimensional_index_ptr)[i] = remain / m_strides[i];
            remain                              = remain % m_strides[i];
        }
    }

    /*************************************************************************/
    inline std::string indices_label(const int a_FLAT_INDEX) const {
        if (m_number_of_elements == 1) {
            return "";
        }

        std::vector<int> multi_dimensional_index =
            this->multi_dimensional_index(a_FLAT_INDEX);

        std::string label  = "";
        std::string format = "%" + std::to_string(m_max_digits) + "d";

        for (int i = 0; i < m_number_of_dimensions; i++) {
            label += utility::to_string(multi_dimensional_index[i], format);
            if (i != m_number_of_dimensions - 1) {
                label += ", ";
            }
        }
        return "[" + label + "]";
    }

    /*************************************************************************/
    inline int index(void) const noexcept {
        return m_index;
    }

    /*************************************************************************/
    inline const std::vector<int>& shape(void) const noexcept {
        return m_shape;
    }

    /*************************************************************************/
    inline const std::vector<int>& strides(void) const noexcept {
        return m_strides;
    }

    /*************************************************************************/
    inline int number_of_dimensions(void) const noexcept {
        return m_number_of_dimensions;
    }

    /*************************************************************************/
    inline int number_of_elements(void) const noexcept {
        return m_number_of_elements;
    }
};
}  // namespace printemps::multi_array
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
