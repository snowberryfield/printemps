/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_MOVE_H__
#define PRINTEMPS_NEIGHBORHOOD_MOVE_H__

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
using Alteration =
    std::pair<model_component::Variable<T_Variable, T_Expression> *,
              T_Variable>;

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct Move {
    std::vector<Alteration<T_Variable, T_Expression>> alterations;
    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        related_constraint_ptrs;
    model_component::Constraint<T_Variable, T_Expression>
        *associated_constraint_ptr;

    float         overlap_rate;
    std::uint16_t hash;
    MoveType      type;

    std::uint8_t is_univariable_move : 1;
    std::uint8_t is_selection_move : 1;
    std::uint8_t is_special_neighborhood_move : 1;
    std::uint8_t is_available : 1;

    /*************************************************************************/
    Move(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->alterations.clear();
        this->related_constraint_ptrs.clear();
        this->associated_constraint_ptr    = nullptr;
        this->hash                         = 0;
        this->overlap_rate                 = 0.0f;
        this->type                         = MoveType::General;
        this->is_univariable_move          = false;
        this->is_selection_move            = false;
        this->is_special_neighborhood_move = false;
        this->is_available                 = true;
    }

    /*************************************************************************/
    inline std::string type_label(void) const {
        return MoveTypeInverseMap[this->type];
    }

    /*************************************************************************/
    inline bool has_fixed_variable(void) const {
        for (const auto &alteration : this->alterations) {
            if (alteration.first->is_fixed()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_selection_variable(void) const {
        for (const auto &alteration : this->alterations) {
            if (alteration.first->type() ==
                model_component::VariableType::Selection) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_bound_violation(void) const {
        for (const auto &alteration : this->alterations) {
            if (alteration.second < alteration.first->lower_bound()) {
                return true;
            }
            if (alteration.second > alteration.first->upper_bound()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_objective_improvable_variable(void) const {
        for (const auto &alteration : this->alterations) {
            if (alteration.first->is_objective_improvable()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_feasibility_improvable_variable(void) const {
        for (const auto &alteration : this->alterations) {
            if (alteration.first->is_feasibility_improvable()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_objective_improvable_variable_with_value_check(void) const {
        for (const auto &alteration : this->alterations) {
            if (alteration.first->value() == alteration.second) {
                continue;
            }
            if (alteration.first->is_objective_improvable()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_feasibility_improvable_variable_with_value_check(
        void) const {
        for (const auto &alteration : this->alterations) {
            if (alteration.first->value() == alteration.second) {
                continue;
            }
            if (alteration.first->is_feasibility_improvable()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_duplicate_variable(void) const {
        const int ALTERATIONS_SIZE = this->alterations.size();
        for (int i = 0; i < ALTERATIONS_SIZE; i++) {
            for (int j = i + 1; j < ALTERATIONS_SIZE; j++) {
                if (this->alterations[i].first == this->alterations[j].first) {
                    return true;
                }
            }
        }
        return false;
    }

    /*************************************************************************/
    inline void setup_overlap_rate(void) {
        auto &union_ptrs_vector =
            this->alterations.front().first->related_constraint_ptrs();

        std::unordered_set<
            model_component::Constraint<T_Variable, T_Expression> *>
            union_ptrs(union_ptrs_vector.begin(), union_ptrs_vector.end());

        if (union_ptrs.size() == 0) {
            this->overlap_rate = 0.0;
            return;
        }

        auto intersection_ptrs = union_ptrs;

        const int ALTERATIONS_SIZE = this->alterations.size();
        for (int i = 1; i < ALTERATIONS_SIZE; i++) {
            auto &related_constraint_ptrs_vector =
                this->alterations[i].first->related_constraint_ptrs();
            std::unordered_set<
                model_component::Constraint<T_Variable, T_Expression> *>
                related_constraint_ptrs(related_constraint_ptrs_vector.begin(),
                                        related_constraint_ptrs_vector.end());

            utility::update_union_set(  //
                &union_ptrs, related_constraint_ptrs);
            utility::update_intersection_set(  //
                &intersection_ptrs, related_constraint_ptrs);
        }

        /**
         * If the union of related constraints is empty, the overlap rate is set
         * 0. Otherwise, the overlap rate is computed bu (#intersection /
         * #union)
         * ^{1/(#alterations -1)}, where # denotes the number of elements in a
         * set.
         */
        this->overlap_rate = static_cast<float>(
            pow(static_cast<double>(intersection_ptrs.size()) /
                    static_cast<double>(union_ptrs.size()),
                1.0 / static_cast<double>(ALTERATIONS_SIZE - 1)));
    }

    /*************************************************************************/
    inline void setup_hash(void) {
        /**
         * NOTE: Chain moves will be sorted in descending order by overlap_ratio
         * to apply std::unique()in Neighborhood.deduplicate_chain_move().A hash
         * is calculated to check the necessary condition that two moves are
         * identical.
         */

        std::uint_fast64_t hash = 0;
        for (const auto &alteration : this->alterations) {
            hash =
                hash ^ reinterpret_cast<std::uint_fast64_t>(alteration.first);
        }
        this->hash = static_cast<std::uint16_t>(
            (hash ^ (hash >> 16) ^ (hash >> 32) ^ (hash >> 48)) & 0xFFFF);
    }

    /*************************************************************************/
    inline void setup_related_constraint_ptrs(void) {
        std::vector<model_component::Constraint<T_Variable, T_Expression> *>
            related_constraint_ptrs;
        for (const auto &alteration : this->alterations) {
            const auto &variable_ptr = alteration.first;
            related_constraint_ptrs.insert(
                related_constraint_ptrs.end(),
                variable_ptr->related_constraint_ptrs().begin(),
                variable_ptr->related_constraint_ptrs().end());
        }
        this->related_constraint_ptrs = related_constraint_ptrs;
        this->sort_and_unique_related_constraint_ptrs();
    }

    /*************************************************************************/
    inline std::vector<model_component::Variable<T_Variable, T_Expression> *>
    related_variable_ptrs_vector(void) const {
        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            result;
        for (const auto &alteration : this->alterations) {
            result.push_back(alteration.first);
        }
        return result;
    }

    /*************************************************************************/
    void sort_and_unique_related_constraint_ptrs(void) {
        std::stable_sort(this->related_constraint_ptrs.begin(),
                         this->related_constraint_ptrs.end(),
                         [](const auto &a_FIRST, const auto &a_SECOND) {
                             return a_FIRST->global_index() <
                                    a_SECOND->global_index();
                         });

        this->related_constraint_ptrs.erase(
            std::unique(this->related_constraint_ptrs.begin(),  //
                        this->related_constraint_ptrs.end()),
            this->related_constraint_ptrs.end());
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline Move<T_Variable, T_Expression> operator+(
    const Move<T_Variable, T_Expression> &a_MOVE_FIRST,
    const Move<T_Variable, T_Expression> &a_MOVE_SECOND) {
    auto result = a_MOVE_FIRST;

    result.alterations.insert(result.alterations.end(),
                              a_MOVE_SECOND.alterations.begin(),
                              a_MOVE_SECOND.alterations.end());

    result.related_constraint_ptrs.insert(
        result.related_constraint_ptrs.end(),
        a_MOVE_SECOND.related_constraint_ptrs.begin(),
        a_MOVE_SECOND.related_constraint_ptrs.end());

    result.associated_constraint_ptr    = nullptr;
    result.type                         = MoveType::Chain;
    result.is_univariable_move          = false;
    result.is_available                 = false;
    result.is_special_neighborhood_move = true;

    result.setup_overlap_rate();
    result.setup_hash();
    result.sort_and_unique_related_constraint_ptrs();

    return result;
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline bool operator==(const Move<T_Variable, T_Expression> &a_MOVE_FIRST,
                       const Move<T_Variable, T_Expression> &a_MOVE_SECOND) {
    /**
     * If the numbers of alterations of two moves are different, they
     * must be different.
     */
    if (a_MOVE_FIRST.alterations.size() != a_MOVE_SECOND.alterations.size()) {
        return false;
    }

    /**
     * If the numbers of related constraints of two moves are different, they
     * must be different.
     */
    if (a_MOVE_FIRST.related_constraint_ptrs.size() !=
        a_MOVE_SECOND.related_constraint_ptrs.size()) {
        return false;
    }

    /**
     * If the hashes of two moves are different, they must be different.
     */
    if (a_MOVE_FIRST.hash != a_MOVE_SECOND.hash) {
        return false;
    }

    /**
     * If the overlap_rates including hashes of two moves are different, they
     * are likely to be different. See compute_hash() for detail.
     */
    if (std::fabs(a_MOVE_FIRST.overlap_rate - a_MOVE_SECOND.overlap_rate) >
        constant::EPSILON) {
        return false;
    }

    /**
     * Otherwise, check the variables included in two moves. Moves including
     * same variables but different in their order, are regarded as different
     * moves.
     */
    const int ALTERATIONS_SIZE = a_MOVE_FIRST.alterations.size();

    for (int i = 0; i < ALTERATIONS_SIZE; i++) {
        if (a_MOVE_FIRST.alterations[i] != a_MOVE_SECOND.alterations[i]) {
            return false;
        }
    }

    return true;
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline bool operator!=(const Move<T_Variable, T_Expression> &a_MOVE_FIRST,
                       const Move<T_Variable, T_Expression> &a_MOVE_SECOND) {
    return !(a_MOVE_FIRST == a_MOVE_SECOND);
}

using IPMove = Move<int, double>;
static_assert(sizeof(IPMove) == 64, "IPMove must be exactly 64 bytes");
}  // namespace printemps::neighborhood
#endif
/*****************************************************************************/
// END
/*****************************************************************************/