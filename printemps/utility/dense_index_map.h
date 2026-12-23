/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_DENSE_INDEX_MAP_H__
#define PRINTEMPS_UTILITY_DENSE_INDEX_MAP_H__

#include <vector>

namespace printemps::utility {
/*****************************************************************************/
template <class T_Component>
class DenseIndexMap {
   private:
    std::vector<T_Component *> m_dense_to_ptr;
    std::vector<int>           m_global_index_to_dense;

   public:
    /*************************************************************************/
    DenseIndexMap(void) {
        this->initialize();
    }

    /*************************************************************************/
    DenseIndexMap(const int a_NUMBER_OF_ELEMENTS) {
        this->initialize(a_NUMBER_OF_ELEMENTS);
    }

    /*************************************************************************/
    inline void initialize(const int a_NUMBER_OF_ELEMENTS = 0) {
        m_dense_to_ptr.clear();
        if (a_NUMBER_OF_ELEMENTS > 0) {
            m_dense_to_ptr.reserve(a_NUMBER_OF_ELEMENTS);
        }
        m_global_index_to_dense.assign(a_NUMBER_OF_ELEMENTS, -1);
    }

    /*************************************************************************/
    inline int size(void) const noexcept {
        return static_cast<int>(m_dense_to_ptr.size());
    }

    /*************************************************************************/
    inline bool empty(void) const noexcept {
        return m_dense_to_ptr.empty();
    }

    /*************************************************************************/
    inline void insert(T_Component *a_ptr, const int a_DENSE_INDEX) {
        m_dense_to_ptr.push_back(a_ptr);
        const int GLOBAL_INDEX = a_ptr->global_index();
        if (GLOBAL_INDEX >= static_cast<int>(m_global_index_to_dense.size())) {
            m_global_index_to_dense.resize(GLOBAL_INDEX + 1, -1);
        }
        m_global_index_to_dense[GLOBAL_INDEX] = a_DENSE_INDEX;
    }

    /*************************************************************************/
    inline int forward_at(const T_Component *a_PTR) const noexcept {
        const int GLOBAL_INDEX = a_PTR->global_index();
        return m_global_index_to_dense[GLOBAL_INDEX];
    }

    /*************************************************************************/
    inline T_Component *reverse_at(const int a_DENSE_INDEX) const noexcept {
        return m_dense_to_ptr[a_DENSE_INDEX];
    }

    /*************************************************************************/
    inline bool contains_first(const T_Component *a_PTR) const noexcept {
        if (a_PTR == nullptr || !a_PTR->has_global_index()) {
            return false;
        }
        const int GLOBAL_INDEX = a_PTR->global_index();
        return (GLOBAL_INDEX >= 0 &&
                GLOBAL_INDEX <
                    static_cast<int>(m_global_index_to_dense.size()) &&
                m_global_index_to_dense[GLOBAL_INDEX] >= 0);
    }

    /*************************************************************************/
    inline bool contains_second(const int a_DENSE_INDEX) const noexcept {
        return (a_DENSE_INDEX >= 0 &&
                a_DENSE_INDEX < static_cast<int>(m_dense_to_ptr.size()));
    }

    /*************************************************************************/
    inline const std::vector<T_Component *> &dense_to_ptrs(
        void) const noexcept {
        return m_dense_to_ptr;
    }
};

}  // namespace printemps::utility
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
