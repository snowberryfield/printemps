/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_FIXED_SIZE_HASH_MAP_H__
#define PRINTEMPS_UTILITY_FIXED_SIZE_HASH_MAP_H__

namespace printemps::utility {
/*****************************************************************************/
struct FixedSizeHashMapConstant {
    static constexpr std::uint_fast32_t DEFAULT_BUCKET_SIZE    = 1;
    static constexpr int                LOAD_FACTOR_MULTIPLIER = 5;
    static constexpr bool               EMPTY_OCCUPIED         = false;
};

/*****************************************************************************/
template <class T_Key>
struct FixedSizeHashMapDefaultHash {
    /*************************************************************************/
    inline std::uint_fast64_t operator()(const T_Key &a_KEY) const noexcept {
        if constexpr (std::is_pointer_v<T_Key>) {
            return reinterpret_cast<std::uint_fast64_t>(a_KEY);
        } else {
            return static_cast<std::uint_fast64_t>(std::hash<T_Key>{}(a_KEY));
        }
    }
};

/*****************************************************************************/
template <class T_Key, class T_Value,
          class T_Hash = FixedSizeHashMapDefaultHash<T_Key>>
class FixedSizeHashMap {
   private:
    std::uint_fast8_t  m_shift_size          = 0;
    std::uint_fast32_t m_bucket_size         = 1;
    std::uint_fast32_t m_mask                = 0;
    bool               m_is_memory_allocated = false;
    T_Key             *m_keys                = nullptr;
    T_Value           *m_values              = nullptr;
    bool              *m_is_occupied =
        const_cast<bool *>(&FixedSizeHashMapConstant::EMPTY_OCCUPIED);

    /*************************************************************************/
    inline std::uint_fast32_t compute_hash(const T_Key a_KEY) const noexcept {
        return static_cast<std::uint_fast32_t>(
            static_cast<std::uint_fast64_t>(T_Hash{}(a_KEY)) >> m_shift_size);
    }

    /*************************************************************************/
    inline std::uint_fast32_t compute_index(
        const std::uint_fast32_t a_HASH) const noexcept {
        return a_HASH & m_mask;
    }

    /*************************************************************************/
    inline void allocate_buckets(const std::size_t        a_SIZE,
                                 const std::uint_fast32_t a_KEY_SIZE) {
        if (m_is_memory_allocated) {
            delete[] m_keys;
            delete[] m_values;
            delete[] m_is_occupied;
            m_is_memory_allocated = false;
        }

        std::uint_fast32_t key_size_safe = (a_KEY_SIZE > 0) ? a_KEY_SIZE : 1;
        m_shift_size =
            static_cast<std::uint_fast8_t>(floor(log2(key_size_safe)));

        std::uint_fast32_t minimum_bucket_size =
            static_cast<std::uint_fast32_t>(a_SIZE) *
            FixedSizeHashMapConstant::LOAD_FACTOR_MULTIPLIER;
        std::uint_fast32_t bucket_size = 1;
        while (bucket_size < minimum_bucket_size) {
            bucket_size <<= 1;
        }
        m_bucket_size = bucket_size;
        m_mask        = m_bucket_size - 1;

        m_keys                = new T_Key[m_bucket_size];
        m_values              = new T_Value[m_bucket_size];
        m_is_occupied         = new bool[m_bucket_size];
        m_is_memory_allocated = true;

        for (std::uint_fast32_t i = 0; i < bucket_size; i++) {
            m_keys[i]        = T_Key{};
            m_values[i]      = T_Value{};
            m_is_occupied[i] = false;
        }
    }

    /*************************************************************************/
    inline void insert(const T_Key a_KEY, const T_Value a_VALUE) {
        /**
         * This method is provided as private and is called only by setup().
         */
        std::uint_fast32_t index = this->compute_hash(a_KEY) & m_mask;
        while (m_is_occupied[index] && m_keys[index] != a_KEY) {
            index = (index + 1) & m_mask;
        }

        m_is_occupied[index] = true;
        m_keys[index]        = a_KEY;
        m_values[index]      = a_VALUE;
    }

   public:
    /*************************************************************************/
    FixedSizeHashMap(void) {
        this->initialize();
    }

    /*************************************************************************/
    ~FixedSizeHashMap(void) {
        if (m_is_memory_allocated) {
            delete[] m_is_occupied;
            delete[] m_keys;
            delete[] m_values;
            m_is_memory_allocated = false;
        }
    }

    /*************************************************************************/
    /// Copy constructor
    FixedSizeHashMap(const FixedSizeHashMap<T_Key, T_Value, T_Hash> &a_OTHER) {
        this->initialize();
        if (a_OTHER.m_is_memory_allocated) {
            m_shift_size          = a_OTHER.m_shift_size;
            m_bucket_size         = a_OTHER.m_bucket_size;
            m_mask                = a_OTHER.m_mask;
            m_is_memory_allocated = true;
            m_keys                = new T_Key[m_bucket_size];
            m_values              = new T_Value[m_bucket_size];
            m_is_occupied         = new bool[m_bucket_size];

            for (std::uint_fast32_t i = 0; i < m_bucket_size; i++) {
                m_keys[i]        = a_OTHER.m_keys[i];
                m_values[i]      = a_OTHER.m_values[i];
                m_is_occupied[i] = a_OTHER.m_is_occupied[i];
            }
        }
    }

    /*************************************************************************/
    /// Copy assignment
    FixedSizeHashMap<T_Key, T_Value, T_Hash> &operator=(
        const FixedSizeHashMap<T_Key, T_Value, T_Hash> &a_OTHER) {
        if (this != &a_OTHER) {
            this->initialize();
            if (a_OTHER.m_is_memory_allocated) {
                m_shift_size          = a_OTHER.m_shift_size;
                m_bucket_size         = a_OTHER.m_bucket_size;
                m_mask                = a_OTHER.m_mask;
                m_is_memory_allocated = true;
                m_keys                = new T_Key[m_bucket_size];
                m_values              = new T_Value[m_bucket_size];
                m_is_occupied         = new bool[m_bucket_size];

                for (std::uint_fast32_t i = 0; i < m_bucket_size; i++) {
                    m_keys[i]        = a_OTHER.m_keys[i];
                    m_values[i]      = a_OTHER.m_values[i];
                    m_is_occupied[i] = a_OTHER.m_is_occupied[i];
                }
            }
        }
        return *this;
    }

    /*************************************************************************/
    /// Move constructor
    FixedSizeHashMap(
        FixedSizeHashMap<T_Key, T_Value, T_Hash> &&a_OTHER) noexcept {
        m_shift_size          = a_OTHER.m_shift_size;
        m_bucket_size         = a_OTHER.m_bucket_size;
        m_mask                = a_OTHER.m_mask;
        m_is_memory_allocated = a_OTHER.m_is_memory_allocated;
        m_keys                = a_OTHER.m_keys;
        m_values              = a_OTHER.m_values;
        m_is_occupied         = a_OTHER.m_is_occupied;

        a_OTHER.m_is_memory_allocated = false;
        a_OTHER.m_keys                = nullptr;
        a_OTHER.m_values              = nullptr;
        a_OTHER.m_is_occupied =
            const_cast<bool *>(&FixedSizeHashMapConstant::EMPTY_OCCUPIED);
        a_OTHER.initialize();
    }

    /*************************************************************************/
    /// Move assignment
    FixedSizeHashMap<T_Key, T_Value, T_Hash> &operator=(
        FixedSizeHashMap<T_Key, T_Value, T_Hash> &&a_OTHER) noexcept {
        if (this != &a_OTHER) {
            if (m_is_memory_allocated) {
                delete[] m_is_occupied;
                delete[] m_keys;
                delete[] m_values;
            }
            m_shift_size          = a_OTHER.m_shift_size;
            m_bucket_size         = a_OTHER.m_bucket_size;
            m_mask                = a_OTHER.m_mask;
            m_is_memory_allocated = a_OTHER.m_is_memory_allocated;
            m_keys                = a_OTHER.m_keys;
            m_values              = a_OTHER.m_values;
            m_is_occupied         = a_OTHER.m_is_occupied;

            a_OTHER.m_is_memory_allocated = false;
            a_OTHER.m_keys                = nullptr;
            a_OTHER.m_values              = nullptr;
            a_OTHER.m_is_occupied =
                const_cast<bool *>(&FixedSizeHashMapConstant::EMPTY_OCCUPIED);
            a_OTHER.initialize();
        }
        return *this;
    }

    /*************************************************************************/
    FixedSizeHashMap(const std::unordered_map<T_Key, T_Value> &a_UNORDERED_MAP,
                     const std::uint_fast32_t                  a_KEY_SIZE = 1) {
        this->initialize();
        this->setup(a_UNORDERED_MAP, a_KEY_SIZE);
    }

    /*************************************************************************/
    FixedSizeHashMap(
        const std::vector<std::pair<T_Key, T_Value>> &a_KEY_VALUE_PAIRS,
        const std::uint_fast32_t                      a_KEY_SIZE = 1) {
        this->initialize();
        this->setup(a_KEY_VALUE_PAIRS, a_KEY_SIZE);
    }

    /*************************************************************************/
    inline void initialize(void) {
        if (m_is_memory_allocated) {
            delete[] m_keys;
            delete[] m_values;
            delete[] m_is_occupied;
            m_is_memory_allocated = false;
        }
        m_shift_size          = 0;
        m_bucket_size         = FixedSizeHashMapConstant::DEFAULT_BUCKET_SIZE;
        m_mask                = m_bucket_size - 1;
        m_is_memory_allocated = false;

        m_keys   = nullptr;
        m_values = nullptr;
        m_is_occupied =
            const_cast<bool *>(&FixedSizeHashMapConstant::EMPTY_OCCUPIED);
    }

    /*************************************************************************/
    inline void setup(const std::unordered_map<T_Key, T_Value> &a_UNORDERED_MAP,
                      const std::uint_fast32_t a_KEY_SIZE = 1) {
        this->allocate_buckets(a_UNORDERED_MAP.size(), a_KEY_SIZE);

        for (const auto &item : a_UNORDERED_MAP) {
            this->insert(item.first, item.second);
        }
    }

    /*************************************************************************/
    inline void setup(
        const std::vector<std::pair<T_Key, T_Value>> &a_KEY_VALUE_PAIRS,
        const std::uint_fast32_t                      a_KEY_SIZE = 1) {
        this->allocate_buckets(a_KEY_VALUE_PAIRS.size(), a_KEY_SIZE);

        for (const auto &item : a_KEY_VALUE_PAIRS) {
            this->insert(item.first, item.second);
        }
    }

    /*************************************************************************/
    inline T_Value at(const T_Key a_KEY, const T_Value a_DEFAULT_VALUE =
                                             T_Value{}) const noexcept {
        std::uint_fast32_t index =
            this->compute_index(this->compute_hash(a_KEY));

        if (!m_is_occupied[index]) {
            return a_DEFAULT_VALUE;
        }

        while (m_keys[index] != a_KEY) {
            index = (index + 1) & m_mask;
            if (!m_is_occupied[index]) {
                return a_DEFAULT_VALUE;
            }
        }
        return m_values[index];
    }

    /*************************************************************************/
    inline std::uint_fast8_t shift_size(void) const noexcept {
        return m_shift_size;
    }

    /*************************************************************************/
    inline std::uint_fast32_t bucket_size(void) const noexcept {
        return m_bucket_size;
    }
};
}  // namespace printemps::utility
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
