/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_NEIGHBORHOOD_MOVE_H__
#define PRINTEMPS_NEIGHBORHOOD_MOVE_H__

#include <optional>

namespace printemps::neighborhood {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
using Alteration =
    std::pair<model_component::Variable<T_Variable, T_Expression> *,
              T_Variable>;

/*****************************************************************************/
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct GeneralMoveData {
    std::vector<Alteration<T_Variable, T_Expression>> alterations;
    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        related_constraint_ptrs;
    model_component::Constraint<T_Variable, T_Expression>
        *associated_constraint_ptr;

    GeneralMoveData()
        : alterations(),
          related_constraint_ptrs(),
          associated_constraint_ptr(nullptr) {
    }

    ~GeneralMoveData()                                      = default;
    GeneralMoveData(const GeneralMoveData &)                = default;
    GeneralMoveData(GeneralMoveData &&) noexcept            = default;
    GeneralMoveData &operator=(const GeneralMoveData &)     = default;
    GeneralMoveData &operator=(GeneralMoveData &&) noexcept = default;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct UnivariableMoveData {
    model_component::Variable<T_Variable, T_Expression> *variable_ptr;
    T_Variable                                           target_value;
    int                                                  move_index;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct BivariableMoveData {
    Alteration<T_Variable, T_Expression> alterations[2];
    model_component::Constraint<T_Variable, T_Expression>
        *associated_constraint_ptr;
    int  move_index;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct Move {
    union {
        UnivariableMoveData<T_Variable, T_Expression> univariable;
        BivariableMoveData<T_Variable, T_Expression>  bivariable;
        GeneralMoveData<T_Variable, T_Expression>     general;
    };

    float         overlap_rate;
    std::uint16_t hash;
    MoveType      type;

    std::uint8_t is_binary_move : 1;
    std::uint8_t is_univariable_move : 1;
    std::uint8_t is_bivariable_move : 1;
    std::uint8_t is_selection_move : 1;
    std::uint8_t is_special_neighborhood_move : 1;
    std::uint8_t is_available : 1;

    inline bool is_general_move(void) const noexcept {
        return !this->is_univariable_move && !this->is_bivariable_move;
    }

    /*************************************************************************/
    Move(void) {
        std::memset(static_cast<void *>(&this->general), 0,
                    sizeof(GeneralMoveData<T_Variable, T_Expression>));
        this->overlap_rate                 = 0.0f;
        this->hash                         = 0;
        this->type                         = MoveType::General;
        this->is_binary_move               = false;
        this->is_univariable_move          = true;
        this->is_bivariable_move           = false;
        this->is_selection_move            = false;
        this->is_special_neighborhood_move = false;
        this->is_available                 = true;
        this->univariable.move_index       = -1;
    }

    /*************************************************************************/
    ~Move() {
        if (this->is_general_move()) {
            this->general.~GeneralMoveData();
        }
    }

    /*************************************************************************/
    Move(const Move &a_OTHER)
        : overlap_rate(a_OTHER.overlap_rate),
          hash(a_OTHER.hash),
          type(a_OTHER.type),
          is_binary_move(a_OTHER.is_binary_move),
          is_univariable_move(a_OTHER.is_univariable_move),
          is_bivariable_move(a_OTHER.is_bivariable_move),
          is_selection_move(a_OTHER.is_selection_move),
          is_special_neighborhood_move(a_OTHER.is_special_neighborhood_move),
          is_available(a_OTHER.is_available) {
        if (this->is_univariable_move) {
            std::memset(static_cast<void *>(&this->general), 0,
                        sizeof(GeneralMoveData<T_Variable, T_Expression>));
            this->univariable = a_OTHER.univariable;
        } else if (this->is_bivariable_move) {
            std::memset(static_cast<void *>(&this->general), 0,
                        sizeof(GeneralMoveData<T_Variable, T_Expression>));
            this->bivariable = a_OTHER.bivariable;
        } else {
            new (&this->general)
                GeneralMoveData<T_Variable, T_Expression>(a_OTHER.general);
        }
    }

    /*************************************************************************/
    Move(Move &&a_OTHER) noexcept
        : overlap_rate(a_OTHER.overlap_rate),
          hash(a_OTHER.hash),
          type(a_OTHER.type),
          is_binary_move(a_OTHER.is_binary_move),
          is_univariable_move(a_OTHER.is_univariable_move),
          is_bivariable_move(a_OTHER.is_bivariable_move),
          is_selection_move(a_OTHER.is_selection_move),
          is_special_neighborhood_move(a_OTHER.is_special_neighborhood_move),
          is_available(a_OTHER.is_available) {
        if (this->is_univariable_move) {
            std::memset(static_cast<void *>(&this->general), 0,
                        sizeof(GeneralMoveData<T_Variable, T_Expression>));
            this->univariable = a_OTHER.univariable;
        } else if (this->is_bivariable_move) {
            std::memset(static_cast<void *>(&this->general), 0,
                        sizeof(GeneralMoveData<T_Variable, T_Expression>));
            this->bivariable = a_OTHER.bivariable;
        } else {
            new (&this->general) GeneralMoveData<T_Variable, T_Expression>(
                std::move(a_OTHER.general));
        }
    }

    /*************************************************************************/
    Move &operator=(const Move &a_OTHER) {
        if (this == &a_OTHER) {
            return *this;
        }
        if (this->is_general_move()) {
            if (a_OTHER.is_general_move()) {
                this->general = a_OTHER.general;
            } else {
                this->general.~GeneralMoveData();
                std::memset(static_cast<void *>(&this->general), 0,
                            sizeof(GeneralMoveData<T_Variable, T_Expression>));
                if (a_OTHER.is_univariable_move) {
                    this->univariable = a_OTHER.univariable;
                } else {
                    this->bivariable = a_OTHER.bivariable;
                }
            }
        } else {
            if (a_OTHER.is_general_move()) {
                new (&this->general)
                    GeneralMoveData<T_Variable, T_Expression>(a_OTHER.general);
            } else if (a_OTHER.is_univariable_move) {
                this->univariable = a_OTHER.univariable;
            } else {
                this->bivariable = a_OTHER.bivariable;
            }
        }
        this->overlap_rate        = a_OTHER.overlap_rate;
        this->hash                = a_OTHER.hash;
        this->type                = a_OTHER.type;
        this->is_binary_move      = a_OTHER.is_binary_move;
        this->is_univariable_move = a_OTHER.is_univariable_move;
        this->is_bivariable_move  = a_OTHER.is_bivariable_move;
        this->is_selection_move   = a_OTHER.is_selection_move;
        this->is_special_neighborhood_move =
            a_OTHER.is_special_neighborhood_move;
        this->is_available = a_OTHER.is_available;
        return *this;
    }

    /*************************************************************************/
    Move &operator=(Move &&a_OTHER) noexcept {
        if (this == &a_OTHER) {
            return *this;
        }
        if (this->is_general_move()) {
            if (a_OTHER.is_general_move()) {
                this->general = std::move(a_OTHER.general);
            } else {
                this->general.~GeneralMoveData();
                std::memset(static_cast<void *>(&this->general), 0,
                            sizeof(GeneralMoveData<T_Variable, T_Expression>));
                if (a_OTHER.is_univariable_move) {
                    this->univariable = a_OTHER.univariable;
                } else {
                    this->bivariable = a_OTHER.bivariable;
                }
            }
        } else {
            if (a_OTHER.is_general_move()) {
                new (&this->general) GeneralMoveData<T_Variable, T_Expression>(
                    std::move(a_OTHER.general));
            } else if (a_OTHER.is_univariable_move) {
                this->univariable = a_OTHER.univariable;
            } else {
                this->bivariable = a_OTHER.bivariable;
            }
        }
        this->overlap_rate        = a_OTHER.overlap_rate;
        this->hash                = a_OTHER.hash;
        this->type                = a_OTHER.type;
        this->is_binary_move      = a_OTHER.is_binary_move;
        this->is_univariable_move = a_OTHER.is_univariable_move;
        this->is_bivariable_move  = a_OTHER.is_bivariable_move;
        this->is_selection_move   = a_OTHER.is_selection_move;
        this->is_special_neighborhood_move =
            a_OTHER.is_special_neighborhood_move;
        this->is_available = a_OTHER.is_available;
        return *this;
    }

    /*************************************************************************/
    friend void swap(Move &a, Move &b) noexcept {
        if (a.is_general_move() != b.is_general_move() ||
            a.is_univariable_move != b.is_univariable_move) {
            Move tmp(std::move(a));
            a = std::move(b);
            b = std::move(tmp);
            return;
        }
        if (a.is_univariable_move && b.is_univariable_move) {
            std::swap(a.univariable, b.univariable);
        } else if (a.is_bivariable_move && b.is_bivariable_move) {
            std::swap(a.bivariable, b.bivariable);
        } else {
            std::swap(a.general, b.general);
        }
        std::swap(a.overlap_rate, b.overlap_rate);
        std::swap(a.hash, b.hash);
        std::swap(a.type, b.type);

        const auto TEMP_BINARY = a.is_binary_move;
        a.is_binary_move       = b.is_binary_move;
        b.is_binary_move       = TEMP_BINARY;

        const auto TEMP_UNIVAR = a.is_univariable_move;
        a.is_univariable_move  = b.is_univariable_move;
        b.is_univariable_move  = TEMP_UNIVAR;

        const auto TEMP_BIVAR = a.is_bivariable_move;
        a.is_bivariable_move  = b.is_bivariable_move;
        b.is_bivariable_move  = TEMP_BIVAR;

        const auto TEMP_SELECTION = a.is_selection_move;
        a.is_selection_move       = b.is_selection_move;
        b.is_selection_move       = TEMP_SELECTION;

        const auto TEMP_SPECIAL        = a.is_special_neighborhood_move;
        a.is_special_neighborhood_move = b.is_special_neighborhood_move;
        b.is_special_neighborhood_move = TEMP_SPECIAL;

        const auto TEMP_AVAILABLE = a.is_available;
        a.is_available            = b.is_available;
        b.is_available            = TEMP_AVAILABLE;
    }

    /*************************************************************************/
    inline GeneralMoveData<T_Variable, T_Expression> &as_general(void) {
        if (!this->is_general_move()) {
            this->is_univariable_move = false;
            this->is_bivariable_move  = false;
            new (&this->general) GeneralMoveData<T_Variable, T_Expression>();
        }
        return this->general;
    }

    /*************************************************************************/
    inline BivariableMoveData<T_Variable, T_Expression> &as_bivariable(void) {
        if (this->is_general_move()) {
            this->general.~GeneralMoveData();
        }
        std::memset(static_cast<void *>(&this->general), 0,
                    sizeof(GeneralMoveData<T_Variable, T_Expression>));
        this->is_univariable_move          = false;
        this->is_bivariable_move           = true;
        this->is_selection_move            = false;
        this->is_special_neighborhood_move = false;
        this->bivariable.move_index        = -1;
        return this->bivariable;
    }

    /*************************************************************************/
    inline int move_index(void) const noexcept {
        if (this->is_univariable_move) {
            return this->univariable.move_index;
        } else if (this->is_bivariable_move) {
            return this->bivariable.move_index;
        }
        return -1;
    }

    /*************************************************************************/
    inline void initialize(void) {
        if (this->is_general_move()) {
            this->general.~GeneralMoveData();
        }
        this->univariable.variable_ptr     = nullptr;
        this->univariable.target_value     = 0;
        this->hash                         = 0;
        this->overlap_rate                 = 0.0f;
        this->type                         = MoveType::General;
        this->is_binary_move               = false;
        this->is_univariable_move          = true;
        this->is_bivariable_move           = false;
        this->is_selection_move            = false;
        this->is_special_neighborhood_move = false;
        this->is_available                 = true;
        this->univariable.move_index       = -1;
    }

    /*************************************************************************/
    inline std::string type_label(void) const {
        return MoveTypeInverseMap.at(this->type);
    }

    /*************************************************************************/
    inline bool has_fixed_variable(void) const {
        if (this->is_univariable_move) {
            return this->univariable.variable_ptr != nullptr &&
                   this->univariable.variable_ptr->is_fixed();
        }
        if (this->is_bivariable_move) {
            return (this->bivariable.alterations[0].first != nullptr &&
                    this->bivariable.alterations[0].first->is_fixed()) ||
                   (this->bivariable.alterations[1].first != nullptr &&
                    this->bivariable.alterations[1].first->is_fixed());
        }
        for (const auto &alteration : this->general.alterations) {
            if (alteration.first->is_fixed()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_selection_variable(void) const {
        if (this->is_univariable_move) {
            return this->univariable.variable_ptr != nullptr &&
                   this->univariable.variable_ptr->type() ==
                       model_component::VariableType::Selection;
        }
        if (this->is_bivariable_move) {
            return (this->bivariable.alterations[0].first != nullptr &&
                    this->bivariable.alterations[0].first->type() ==
                        model_component::VariableType::Selection) ||
                   (this->bivariable.alterations[1].first != nullptr &&
                    this->bivariable.alterations[1].first->type() ==
                        model_component::VariableType::Selection);
        }
        for (const auto &alteration : this->general.alterations) {
            if (alteration.first->type() ==
                model_component::VariableType::Selection) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_bound_violation(void) const {
        if (this->is_binary_move) {
            return false;
        }
        if (this->is_univariable_move) {
            if (this->univariable.variable_ptr == nullptr) {
                return false;
            }
            if (this->univariable.target_value <
                this->univariable.variable_ptr->lower_bound()) {
                return true;
            }
            if (this->univariable.target_value >
                this->univariable.variable_ptr->upper_bound()) {
                return true;
            }
            return false;
        }
        if (this->is_bivariable_move) {
            for (const auto &alt : this->bivariable.alterations) {
                if (alt.first == nullptr) {
                    continue;
                }
                if (alt.second < alt.first->lower_bound() ||
                    alt.second > alt.first->upper_bound()) {
                    return true;
                }
            }
            return false;
        }
        for (const auto &alteration : this->general.alterations) {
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
        if (this->is_univariable_move) {
            return this->univariable.variable_ptr != nullptr &&
                   this->univariable.variable_ptr->is_objective_improvable();
        }
        if (this->is_bivariable_move) {
            return (this->bivariable.alterations[0].first != nullptr &&
                    this->bivariable.alterations[0]
                        .first->is_objective_improvable()) ||
                   (this->bivariable.alterations[1].first != nullptr &&
                    this->bivariable.alterations[1]
                        .first->is_objective_improvable());
        }
        for (const auto &alteration : this->general.alterations) {
            if (alteration.first->is_objective_improvable()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_feasibility_improvable_variable(void) const {
        if (this->is_univariable_move) {
            return this->univariable.variable_ptr != nullptr &&
                   this->univariable.variable_ptr->is_feasibility_improvable();
        }
        if (this->is_bivariable_move) {
            return (this->bivariable.alterations[0].first != nullptr &&
                    this->bivariable.alterations[0]
                        .first->is_feasibility_improvable()) ||
                   (this->bivariable.alterations[1].first != nullptr &&
                    this->bivariable.alterations[1]
                        .first->is_feasibility_improvable());
        }
        for (const auto &alteration : this->general.alterations) {
            if (alteration.first->is_feasibility_improvable()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_objective_improvable_variable_with_value_check(void) const {
        if (this->is_binary_move) {
            return this->univariable.variable_ptr != nullptr &&
                   this->univariable.variable_ptr->is_objective_improvable();
        }
        if (this->is_univariable_move) {
            if (this->univariable.variable_ptr == nullptr ||
                this->univariable.variable_ptr->value() ==
                    this->univariable.target_value) {
                return false;
            }
            return this->univariable.variable_ptr->is_objective_improvable();
        }
        if (this->is_bivariable_move) {
            for (const auto &alt : this->bivariable.alterations) {
                if (alt.first == nullptr || alt.first->value() == alt.second) {
                    continue;
                }
                if (alt.first->is_objective_improvable()) {
                    return true;
                }
            }
            return false;
        }
        for (const auto &alteration : this->general.alterations) {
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
        if (this->is_binary_move) {
            return this->univariable.variable_ptr != nullptr &&
                   this->univariable.variable_ptr->is_feasibility_improvable();
        }
        if (this->is_univariable_move) {
            if (this->univariable.variable_ptr == nullptr ||
                this->univariable.variable_ptr->value() ==
                    this->univariable.target_value) {
                return false;
            }
            return this->univariable.variable_ptr->is_feasibility_improvable();
        }
        if (this->is_bivariable_move) {
            for (const auto &alt : this->bivariable.alterations) {
                if (alt.first == nullptr || alt.first->value() == alt.second) {
                    continue;
                }
                if (alt.first->is_feasibility_improvable()) {
                    return true;
                }
            }
            return false;
        }
        for (const auto &alteration : this->general.alterations) {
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
        if (this->is_univariable_move) {
            return false;
        }
        if (this->is_bivariable_move) {
            return this->bivariable.alterations[0].first != nullptr &&
                   this->bivariable.alterations[0].first ==
                       this->bivariable.alterations[1].first;
        }
        const int ALTERATIONS_SIZE = this->general.alterations.size();
        for (int i = 0; i < ALTERATIONS_SIZE; i++) {
            for (int j = i + 1; j < ALTERATIONS_SIZE; j++) {
                if (this->general.alterations[i].first ==
                    this->general.alterations[j].first) {
                    return true;
                }
            }
        }
        return false;
    }

    /*************************************************************************/
    static inline float compute_overlap_rate(
        model_component::Variable<T_Variable, T_Expression>
            *a_first_variable_ptr,
        model_component::Variable<T_Variable, T_Expression>
            *a_second_variable_ptr) {
        const auto &FIRST_CONSTRAINTS =
            a_first_variable_ptr->related_constraint_ptrs();
        const auto &SECOND_CONSTRAINTS =
            a_second_variable_ptr->related_constraint_ptrs();

        const int FIRST_SIZE  = FIRST_CONSTRAINTS.size();
        const int SECOND_SIZE = SECOND_CONSTRAINTS.size();

        if (FIRST_SIZE == 0 || SECOND_SIZE == 0) {
            return 0.0f;
        }

        int first_index        = 0;
        int second_index       = 0;
        int intersection_count = 0;

        while (first_index < FIRST_SIZE && second_index < SECOND_SIZE) {
            const auto FIRST_GLOBAL_INDEX =
                FIRST_CONSTRAINTS[first_index]->global_index();
            const auto SECOND_GLOBAL_INDEX =
                SECOND_CONSTRAINTS[second_index]->global_index();

            if (FIRST_GLOBAL_INDEX == SECOND_GLOBAL_INDEX) {
                intersection_count++;
                first_index++;
                second_index++;
            } else if (FIRST_GLOBAL_INDEX < SECOND_GLOBAL_INDEX) {
                first_index++;
            } else {
                second_index++;
            }
        }

        const int UNION_COUNT = FIRST_SIZE + SECOND_SIZE - intersection_count;
        if (UNION_COUNT == 0) {
            return 0.0f;
        }

        return static_cast<float>(intersection_count) /
               static_cast<float>(UNION_COUNT);
    }

    /*************************************************************************/
    inline void setup_overlap_rate(void) {
        if (this->is_univariable_move) {
            this->overlap_rate = 0.0f;
            return;
        }
        if (this->is_bivariable_move) {
            if (this->bivariable.alterations[0].first == nullptr ||
                this->bivariable.alterations[1].first == nullptr) {
                this->overlap_rate = 0.0f;
                return;
            }
            this->overlap_rate =
                compute_overlap_rate(this->bivariable.alterations[0].first,
                                     this->bivariable.alterations[1].first);
            return;
        }
        const int ALTERATIONS_SIZE = this->general.alterations.size();
        if (ALTERATIONS_SIZE <= 1) {
            this->overlap_rate = 0.0f;
            return;
        }

        if (ALTERATIONS_SIZE == 2) {
            this->overlap_rate =
                compute_overlap_rate(this->general.alterations[0].first,
                                     this->general.alterations[1].first);
            return;
        }

        auto &union_ptrs_vector =
            this->general.alterations.front().first->related_constraint_ptrs();

        std::unordered_set<
            model_component::Constraint<T_Variable, T_Expression> *>
            union_ptrs(union_ptrs_vector.begin(), union_ptrs_vector.end());

        if (union_ptrs.size() == 0) {
            this->overlap_rate = 0.0f;
            return;
        }

        auto intersection_ptrs = union_ptrs;

        for (int i = 1; i < ALTERATIONS_SIZE; i++) {
            auto &related_constraint_ptrs_vector =
                this->general.alterations[i].first->related_constraint_ptrs();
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
        if (this->is_univariable_move) {
            if (this->univariable.variable_ptr != nullptr &&
                this->univariable.variable_ptr->has_global_index()) {
                const auto KEY = static_cast<std::uint_fast64_t>(
                    this->univariable.variable_ptr->global_index());
                std::uint_fast64_t hash = KEY * 0x9E3779B97F4A7C15ULL;
                this->hash              = static_cast<std::uint16_t>(
                    (hash ^ (hash >> 16) ^ (hash >> 32) ^ (hash >> 48)) &
                    0xFFFF);
            } else {
                this->hash = 0;
            }
            return;
        }
        if (this->is_bivariable_move) {
            std::uint_fast64_t hash = 0;
            if (this->bivariable.alterations[0].first != nullptr &&
                this->bivariable.alterations[0].first->has_global_index()) {
                const auto KEY = static_cast<std::uint_fast64_t>(
                    this->bivariable.alterations[0].first->global_index());
                hash ^= (KEY * 0x9E3779B97F4A7C15ULL);
            }
            if (this->bivariable.alterations[1].first != nullptr &&
                this->bivariable.alterations[1].first->has_global_index()) {
                const auto KEY = static_cast<std::uint_fast64_t>(
                    this->bivariable.alterations[1].first->global_index());
                hash ^= (KEY * 0x9E3779B97F4A7C15ULL);
            }
            this->hash = static_cast<std::uint16_t>(
                (hash ^ (hash >> 16) ^ (hash >> 32) ^ (hash >> 48)) & 0xFFFF);
            return;
        }
        std::uint_fast64_t hash = 0;
        for (const auto &alteration : this->general.alterations) {
            if (alteration.first != nullptr &&
                alteration.first->has_global_index()) {
                const auto KEY = static_cast<std::uint_fast64_t>(
                    alteration.first->global_index());
                hash ^= (KEY * 0x9E3779B97F4A7C15ULL);
            }
        }
        this->hash = static_cast<std::uint16_t>(
            (hash ^ (hash >> 16) ^ (hash >> 32) ^ (hash >> 48)) & 0xFFFF);
    }

    /*************************************************************************/
    inline void setup_related_constraint_ptrs(void) {
        if (!this->is_general_move()) {
            return;
        }
        std::vector<model_component::Constraint<T_Variable, T_Expression> *>
            related_constraint_ptrs;
        for (const auto &alteration : this->general.alterations) {
            const auto &VARIABLE_PTR = alteration.first;
            related_constraint_ptrs.insert(
                related_constraint_ptrs.end(),
                VARIABLE_PTR->related_constraint_ptrs().begin(),
                VARIABLE_PTR->related_constraint_ptrs().end());
        }
        this->general.related_constraint_ptrs = related_constraint_ptrs;
        this->sort_and_unique_related_constraint_ptrs();
    }

    /*************************************************************************/
    inline std::vector<model_component::Variable<T_Variable, T_Expression> *>
    related_variable_ptrs_vector(void) const {
        if (this->is_univariable_move) {
            if (this->univariable.variable_ptr != nullptr) {
                return {this->univariable.variable_ptr};
            }
            return {};
        }
        if (this->is_bivariable_move) {
            std::vector<model_component::Variable<T_Variable, T_Expression> *>
                result;
            if (this->bivariable.alterations[0].first != nullptr) {
                result.push_back(this->bivariable.alterations[0].first);
            }
            if (this->bivariable.alterations[1].first != nullptr) {
                result.push_back(this->bivariable.alterations[1].first);
            }
            return result;
        }
        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            result;
        for (const auto &alteration : this->general.alterations) {
            result.push_back(alteration.first);
        }
        return result;
    }

    /*************************************************************************/
    void sort_and_unique_related_constraint_ptrs(void) {
        if (!this->is_general_move()) {
            return;
        }
        std::stable_sort(this->general.related_constraint_ptrs.begin(),
                         this->general.related_constraint_ptrs.end(),
                         [](const auto &a_FIRST, const auto &a_SECOND) {
                             return a_FIRST->global_index() <
                                    a_SECOND->global_index();
                         });

        this->general.related_constraint_ptrs.erase(
            std::unique(this->general.related_constraint_ptrs.begin(),
                        this->general.related_constraint_ptrs.end()),
            this->general.related_constraint_ptrs.end());
    }

    /*************************************************************************/
    /**
     * Create a concrete transition move from an immutable binary move.
     * Binary moves in the neighborhood pool are immutable and do not store
     * alterations or target values (since their flip values depend on the
     * current variable value). When adopting a binary move, this method
     * generates a temporary transition move with the flipped value
     * (1 - current_value) and related constraints to apply the state transition
     * via updater without mutating the pool's binary move.
     *
     * @note This method must ONLY be called on binary moves (is_binary_move ==
     * true).
     */
    inline Move create_binary_flip_move(void) const {
        if (!this->is_binary_move) {
            throw std::logic_error(
                "create_binary_flip_move() can only be called on a binary "
                "move.");
        }

        Move flip_move;
        flip_move.as_general();
        flip_move.type                         = this->type;
        flip_move.is_binary_move               = false;
        flip_move.is_selection_move            = false;
        flip_move.is_special_neighborhood_move = false;
        flip_move.is_available                 = true;
        flip_move.hash                         = this->hash;
        flip_move.overlap_rate                 = this->overlap_rate;

        auto *variable_ptr = this->univariable.variable_ptr;
        flip_move.general.alterations.emplace_back(variable_ptr,
                                                   1 - variable_ptr->value());
        flip_move.general.related_constraint_ptrs =
            variable_ptr->related_constraint_ptrs();
        return flip_move;
    }

    /*************************************************************************/
    /**
     * Create a concrete transition move from a univariable integer move.
     * Integer moves store only the variable pointer and target value in a
     * compact 64-byte payload without vector allocations. When adopting an
     * integer move, this method instantiates a general move populated with
     * the target value and related constraints to safely apply the state
     * transition via updater.
     *
     * @note This method must ONLY be called on non-binary univariable moves.
     */
    inline Move create_integer_transition_move(void) const {
        if (!this->is_univariable_move || this->is_binary_move) {
            throw std::logic_error(
                "create_integer_transition_move() can only be called on an "
                "integer univariable move.");
        }

        Move transition_move;
        transition_move.as_general();
        transition_move.type                         = this->type;
        transition_move.is_binary_move               = false;
        transition_move.is_selection_move            = false;
        transition_move.is_special_neighborhood_move = false;
        transition_move.is_available                 = true;
        transition_move.hash                         = this->hash;
        transition_move.overlap_rate                 = this->overlap_rate;

        auto *variable_ptr = this->univariable.variable_ptr;
        transition_move.general.alterations.emplace_back(
            variable_ptr, this->univariable.target_value);
        transition_move.general.related_constraint_ptrs =
            variable_ptr->related_constraint_ptrs();
        return transition_move;
    }

    /*************************************************************************/
    /**
     * Create a concrete transition move from a bivariable move.
     * Bivariable moves store variable pointers and target values directly
     * without vector allocations. When adopting a bivariable move, this method
     * instantiates a general move populated with alterations and merged
     * related constraints to safely apply the state transition via updater.
     *
     * @note This method must ONLY be called on bivariable moves.
     */
    inline Move create_bivariable_transition_move(void) const {
        if (!this->is_bivariable_move) {
            throw std::logic_error(
                "create_bivariable_transition_move() can only be called on a "
                "bivariable move.");
        }

        Move transition_move;
        transition_move.as_general();
        transition_move.type              = this->type;
        transition_move.is_binary_move    = false;
        transition_move.is_selection_move = this->is_selection_move;
        transition_move.is_special_neighborhood_move =
            this->is_special_neighborhood_move;
        transition_move.is_available = true;
        transition_move.hash         = this->hash;
        transition_move.overlap_rate = this->overlap_rate;

        auto *variable_first_ptr  = this->bivariable.alterations[0].first;
        auto *variable_second_ptr = this->bivariable.alterations[1].first;

        transition_move.general.alterations.emplace_back(
            variable_first_ptr, this->bivariable.alterations[0].second);
        transition_move.general.alterations.emplace_back(
            variable_second_ptr, this->bivariable.alterations[1].second);

        const auto &first_constraints =
            variable_first_ptr != nullptr
                ? variable_first_ptr->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};
        const auto &second_constraints =
            variable_second_ptr != nullptr
                ? variable_second_ptr->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};

        transition_move.general.related_constraint_ptrs.clear();
        transition_move.general.related_constraint_ptrs.reserve(
            first_constraints.size() + second_constraints.size());
        std::set_union(
            first_constraints.begin(), first_constraints.end(),
            second_constraints.begin(), second_constraints.end(),
            std::back_inserter(transition_move.general.related_constraint_ptrs),
            [](const auto *a_FIRST, const auto *a_SECOND) {
                return a_FIRST->global_index() < a_SECOND->global_index();
            });

        transition_move.general.associated_constraint_ptr =
            this->bivariable.associated_constraint_ptr;

        return transition_move;
    }
};

static_assert(sizeof(Move<int, double>) == 64,
              "Move size must be exactly 64 bytes");

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline Move<T_Variable, T_Expression> operator+(
    const Move<T_Variable, T_Expression> &a_MOVE_FIRST,
    const Move<T_Variable, T_Expression> &a_MOVE_SECOND) {
    auto result = a_MOVE_FIRST;
    result.as_general();

    const auto &first_alterations =
        a_MOVE_FIRST.is_univariable_move
            ? std::vector<Alteration<T_Variable,
                                     T_Expression>>{{a_MOVE_FIRST.univariable
                                                         .variable_ptr,
                                                     a_MOVE_FIRST.univariable
                                                         .target_value}}
        : a_MOVE_FIRST.is_bivariable_move
            ? std::vector<
                  Alteration<T_Variable, T_Expression>>{a_MOVE_FIRST.bivariable
                                                            .alterations[0],
                                                        a_MOVE_FIRST.bivariable
                                                            .alterations[1]}
            : a_MOVE_FIRST.general.alterations;

    const auto &second_alterations =
        a_MOVE_SECOND.is_univariable_move
            ? std::vector<Alteration<T_Variable,
                                     T_Expression>>{{a_MOVE_SECOND.univariable
                                                         .variable_ptr,
                                                     a_MOVE_SECOND.univariable
                                                         .target_value}}
        : a_MOVE_SECOND.is_bivariable_move
            ? std::vector<
                  Alteration<T_Variable, T_Expression>>{a_MOVE_SECOND.bivariable
                                                            .alterations[0],
                                                        a_MOVE_SECOND.bivariable
                                                            .alterations[1]}
            : a_MOVE_SECOND.general.alterations;

    result.general.alterations = first_alterations;
    result.general.alterations.insert(result.general.alterations.end(),
                                      second_alterations.begin(),
                                      second_alterations.end());

    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        bivar_first_constraints;
    if (a_MOVE_FIRST.is_bivariable_move) {
        auto       *v0 = a_MOVE_FIRST.bivariable.alterations[0].first;
        auto       *v1 = a_MOVE_FIRST.bivariable.alterations[1].first;
        const auto &c0 =
            v0 != nullptr
                ? v0->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};
        const auto &c1 =
            v1 != nullptr
                ? v1->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};
        bivar_first_constraints.reserve(c0.size() + c1.size());
        std::set_union(c0.begin(), c0.end(), c1.begin(), c1.end(),
                       std::back_inserter(bivar_first_constraints),
                       [](const auto *a_FIRST, const auto *a_SECOND) {
                           return a_FIRST->global_index() <
                                  a_SECOND->global_index();
                       });
    }

    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        bivar_second_constraints;
    if (a_MOVE_SECOND.is_bivariable_move) {
        auto       *v0 = a_MOVE_SECOND.bivariable.alterations[0].first;
        auto       *v1 = a_MOVE_SECOND.bivariable.alterations[1].first;
        const auto &c0 =
            v0 != nullptr
                ? v0->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};
        const auto &c1 =
            v1 != nullptr
                ? v1->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};
        bivar_second_constraints.reserve(c0.size() + c1.size());
        std::set_union(c0.begin(), c0.end(), c1.begin(), c1.end(),
                       std::back_inserter(bivar_second_constraints),
                       [](const auto *a_FIRST, const auto *a_SECOND) {
                           return a_FIRST->global_index() <
                                  a_SECOND->global_index();
                       });
    }

    const auto &first_constraints =
        a_MOVE_FIRST.is_univariable_move
            ? a_MOVE_FIRST.univariable.variable_ptr->related_constraint_ptrs()
        : a_MOVE_FIRST.is_bivariable_move
            ? bivar_first_constraints
            : a_MOVE_FIRST.general.related_constraint_ptrs;

    const auto &second_constraints =
        a_MOVE_SECOND.is_univariable_move
            ? a_MOVE_SECOND.univariable.variable_ptr->related_constraint_ptrs()
        : a_MOVE_SECOND.is_bivariable_move
            ? bivar_second_constraints
            : a_MOVE_SECOND.general.related_constraint_ptrs;

    result.general.related_constraint_ptrs.clear();
    result.general.related_constraint_ptrs.reserve(first_constraints.size() +
                                                   second_constraints.size());
    std::set_union(first_constraints.begin(), first_constraints.end(),
                   second_constraints.begin(), second_constraints.end(),
                   std::back_inserter(result.general.related_constraint_ptrs),
                   [](const auto *a_FIRST, const auto *a_SECOND) {
                       return a_FIRST->global_index() <
                              a_SECOND->global_index();
                   });

    result.general.associated_constraint_ptr = nullptr;
    result.type                              = MoveType::Chain;
    result.is_univariable_move               = false;
    result.is_bivariable_move                = false;
    result.is_available                      = false;
    result.is_special_neighborhood_move      = true;

    result.setup_overlap_rate();
    result.setup_hash();

    return result;
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline std::optional<Move<T_Variable, T_Expression>> try_create_chain_move(
    const Move<T_Variable, T_Expression> &a_MOVE_FIRST,
    const Move<T_Variable, T_Expression> &a_MOVE_SECOND,
    const float                           a_THRESHOLD) {
    auto get_variable = [](const Move<T_Variable, T_Expression> &a_MOVE,
                           const int                             a_INDEX)
        -> model_component::Variable<T_Variable, T_Expression> * {
        if (a_MOVE.is_univariable_move) {
            return a_INDEX == 0 ? a_MOVE.univariable.variable_ptr : nullptr;
        }
        if (a_MOVE.is_bivariable_move) {
            return a_INDEX < 2 ? a_MOVE.bivariable.alterations[a_INDEX].first
                               : nullptr;
        }
        return a_MOVE.general.alterations[a_INDEX].first;
    };
    auto get_alterations_size =
        [](const Move<T_Variable, T_Expression> &a_MOVE) -> int {
        return a_MOVE.is_univariable_move
                   ? (a_MOVE.univariable.variable_ptr != nullptr ? 1 : 0)
               : a_MOVE.is_bivariable_move ? 2
                                           : a_MOVE.general.alterations.size();
    };

    const int FIRST_ALTERATIONS_SIZE  = get_alterations_size(a_MOVE_FIRST);
    const int SECOND_ALTERATIONS_SIZE = get_alterations_size(a_MOVE_SECOND);

    if (FIRST_ALTERATIONS_SIZE == 0 || SECOND_ALTERATIONS_SIZE == 0) {
        return std::nullopt;
    }

    /// Check duplicate variables early to avoid unnecessary computation.
    if (FIRST_ALTERATIONS_SIZE == 1 && SECOND_ALTERATIONS_SIZE == 1) {
        if (get_variable(a_MOVE_FIRST, 0) == get_variable(a_MOVE_SECOND, 0)) {
            return std::nullopt;
        }
    } else {
        for (int i = 0; i < FIRST_ALTERATIONS_SIZE; i++) {
            for (int j = 0; j < SECOND_ALTERATIONS_SIZE; j++) {
                if (get_variable(a_MOVE_FIRST, i) ==
                    get_variable(a_MOVE_SECOND, j)) {
                    return std::nullopt;
                }
            }
        }
    }

    float     overlap_rate = 0.0f;
    const int TOTAL_ALTERATIONS_SIZE =
        FIRST_ALTERATIONS_SIZE + SECOND_ALTERATIONS_SIZE;

    if (TOTAL_ALTERATIONS_SIZE == 2) {
        auto *first_variable_ptr  = get_variable(a_MOVE_FIRST, 0);
        auto *second_variable_ptr = get_variable(a_MOVE_SECOND, 0);

        const int FIRST_SIZE =
            first_variable_ptr->related_constraint_ptrs().size();
        const int SECOND_SIZE =
            second_variable_ptr->related_constraint_ptrs().size();

        if (FIRST_SIZE == 0 || SECOND_SIZE == 0) {
            return std::nullopt;
        }

        const int MIN_SIZE = std::min(FIRST_SIZE, SECOND_SIZE);
        const int MAX_SIZE = std::max(FIRST_SIZE, SECOND_SIZE);

        /// Theoretical bound check: |A ∩ B| / |A ∪ B| <= min / max
        if (static_cast<float>(MIN_SIZE) <=
            static_cast<float>(MAX_SIZE) * a_THRESHOLD) {
            return std::nullopt;
        }

        overlap_rate = Move<T_Variable, T_Expression>::compute_overlap_rate(
            first_variable_ptr, second_variable_ptr);

        if (overlap_rate <= a_THRESHOLD) {
            return std::nullopt;
        }
    } else {
        auto       *first_variable_ptr = get_variable(a_MOVE_FIRST, 0);
        const auto &union_ptrs_vector =
            first_variable_ptr->related_constraint_ptrs();
        std::unordered_set<
            model_component::Constraint<T_Variable, T_Expression> *>
            union_ptrs(union_ptrs_vector.begin(), union_ptrs_vector.end());

        if (union_ptrs.empty()) {
            return std::nullopt;
        }

        auto intersection_ptrs = union_ptrs;

        auto process_variable =
            [&](model_component::Variable<T_Variable, T_Expression>
                    *variable_ptr) {
                const auto &rel_ptrs_vec =
                    variable_ptr->related_constraint_ptrs();
                std::unordered_set<
                    model_component::Constraint<T_Variable, T_Expression> *>
                    rel_ptrs(rel_ptrs_vec.begin(), rel_ptrs_vec.end());
                utility::update_union_set(&union_ptrs, rel_ptrs);
                utility::update_intersection_set(&intersection_ptrs, rel_ptrs);
            };

        for (int i = 1; i < FIRST_ALTERATIONS_SIZE; i++) {
            process_variable(get_variable(a_MOVE_FIRST, i));
        }
        for (int j = 0; j < SECOND_ALTERATIONS_SIZE; j++) {
            process_variable(get_variable(a_MOVE_SECOND, j));
        }

        if (union_ptrs.empty()) {
            return std::nullopt;
        }

        overlap_rate = static_cast<float>(
            pow(static_cast<double>(intersection_ptrs.size()) /
                    static_cast<double>(union_ptrs.size()),
                1.0 / static_cast<double>(TOTAL_ALTERATIONS_SIZE - 1)));

        if (overlap_rate <= a_THRESHOLD) {
            return std::nullopt;
        }
    }

    if (TOTAL_ALTERATIONS_SIZE == 2) {
        Move<T_Variable, T_Expression> result;
        result.as_bivariable();
        auto get_first_alteration =
            [](const Move<T_Variable, T_Expression> &a_MOVE)
            -> Alteration<T_Variable, T_Expression> {
            if (a_MOVE.is_univariable_move) {
                return {a_MOVE.univariable.variable_ptr,
                        a_MOVE.univariable.target_value};
            } else if (a_MOVE.is_bivariable_move) {
                return a_MOVE.bivariable.alterations[0];
            } else {
                return a_MOVE.general.alterations[0];
            }
        };
        result.bivariable.alterations[0] = get_first_alteration(a_MOVE_FIRST);
        result.bivariable.alterations[1] = get_first_alteration(a_MOVE_SECOND);
        result.bivariable.associated_constraint_ptr = nullptr;
        result.bivariable.move_index                = -1;
        result.type                                 = MoveType::Chain;
        result.is_univariable_move                  = false;
        result.is_bivariable_move                   = true;
        result.is_available                         = false;
        result.is_special_neighborhood_move         = true;
        result.overlap_rate                         = overlap_rate;
        result.setup_hash();
        return result;
    }

    Move<T_Variable, T_Expression> result;
    result.as_general();
    result.general.alterations.reserve(TOTAL_ALTERATIONS_SIZE);
    if (a_MOVE_FIRST.is_univariable_move) {
        result.general.alterations.emplace_back(
            a_MOVE_FIRST.univariable.variable_ptr,
            a_MOVE_FIRST.univariable.target_value);
    } else if (a_MOVE_FIRST.is_bivariable_move) {
        result.general.alterations.emplace_back(
            a_MOVE_FIRST.bivariable.alterations[0]);
        result.general.alterations.emplace_back(
            a_MOVE_FIRST.bivariable.alterations[1]);
    } else {
        result.general.alterations.insert(
            result.general.alterations.end(),
            a_MOVE_FIRST.general.alterations.begin(),
            a_MOVE_FIRST.general.alterations.end());
    }

    if (a_MOVE_SECOND.is_univariable_move) {
        result.general.alterations.emplace_back(
            a_MOVE_SECOND.univariable.variable_ptr,
            a_MOVE_SECOND.univariable.target_value);
    } else if (a_MOVE_SECOND.is_bivariable_move) {
        result.general.alterations.emplace_back(
            a_MOVE_SECOND.bivariable.alterations[0]);
        result.general.alterations.emplace_back(
            a_MOVE_SECOND.bivariable.alterations[1]);
    } else {
        result.general.alterations.insert(
            result.general.alterations.end(),
            a_MOVE_SECOND.general.alterations.begin(),
            a_MOVE_SECOND.general.alterations.end());
    }

    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        bivar_first_constraints;
    if (a_MOVE_FIRST.is_bivariable_move) {
        auto       *v0 = a_MOVE_FIRST.bivariable.alterations[0].first;
        auto       *v1 = a_MOVE_FIRST.bivariable.alterations[1].first;
        const auto &c0 =
            v0 != nullptr
                ? v0->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};
        const auto &c1 =
            v1 != nullptr
                ? v1->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};
        bivar_first_constraints.reserve(c0.size() + c1.size());
        std::set_union(c0.begin(), c0.end(), c1.begin(), c1.end(),
                       std::back_inserter(bivar_first_constraints),
                       [](const auto *a_FIRST, const auto *a_SECOND) {
                           return a_FIRST->global_index() <
                                  a_SECOND->global_index();
                       });
    }

    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        bivar_second_constraints;
    if (a_MOVE_SECOND.is_bivariable_move) {
        auto       *v0 = a_MOVE_SECOND.bivariable.alterations[0].first;
        auto       *v1 = a_MOVE_SECOND.bivariable.alterations[1].first;
        const auto &c0 =
            v0 != nullptr
                ? v0->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};
        const auto &c1 =
            v1 != nullptr
                ? v1->related_constraint_ptrs()
                : std::vector<model_component::Constraint<T_Variable,
                                                          T_Expression> *>{};
        bivar_second_constraints.reserve(c0.size() + c1.size());
        std::set_union(c0.begin(), c0.end(), c1.begin(), c1.end(),
                       std::back_inserter(bivar_second_constraints),
                       [](const auto *a_FIRST, const auto *a_SECOND) {
                           return a_FIRST->global_index() <
                                  a_SECOND->global_index();
                       });
    }

    const auto &first_constraints =
        a_MOVE_FIRST.is_univariable_move
            ? a_MOVE_FIRST.univariable.variable_ptr->related_constraint_ptrs()
        : a_MOVE_FIRST.is_bivariable_move
            ? bivar_first_constraints
            : a_MOVE_FIRST.general.related_constraint_ptrs;

    const auto &second_constraints =
        a_MOVE_SECOND.is_univariable_move
            ? a_MOVE_SECOND.univariable.variable_ptr->related_constraint_ptrs()
        : a_MOVE_SECOND.is_bivariable_move
            ? bivar_second_constraints
            : a_MOVE_SECOND.general.related_constraint_ptrs;

    result.general.related_constraint_ptrs.clear();
    result.general.related_constraint_ptrs.reserve(first_constraints.size() +
                                                   second_constraints.size());
    std::set_union(first_constraints.begin(), first_constraints.end(),
                   second_constraints.begin(), second_constraints.end(),
                   std::back_inserter(result.general.related_constraint_ptrs),
                   [](const auto *a_FIRST, const auto *a_SECOND) {
                       return a_FIRST->global_index() <
                              a_SECOND->global_index();
                   });

    result.general.associated_constraint_ptr = nullptr;
    result.type                              = MoveType::Chain;
    result.is_univariable_move               = false;
    result.is_bivariable_move                = false;
    result.is_available                      = false;
    result.is_special_neighborhood_move      = true;

    result.overlap_rate = overlap_rate;
    result.setup_hash();

    return result;
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline bool operator==(const Move<T_Variable, T_Expression> &a_MOVE_FIRST,
                       const Move<T_Variable, T_Expression> &a_MOVE_SECOND) {
    if (a_MOVE_FIRST.is_univariable_move != a_MOVE_SECOND.is_univariable_move ||
        a_MOVE_FIRST.is_bivariable_move != a_MOVE_SECOND.is_bivariable_move) {
        return false;
    }

    if (a_MOVE_FIRST.hash != a_MOVE_SECOND.hash) {
        return false;
    }

    if (std::fabs(a_MOVE_FIRST.overlap_rate - a_MOVE_SECOND.overlap_rate) >
        constant::EPSILON) {
        return false;
    }

    if (a_MOVE_FIRST.is_univariable_move) {
        return a_MOVE_FIRST.univariable.variable_ptr ==
                   a_MOVE_SECOND.univariable.variable_ptr &&
               a_MOVE_FIRST.univariable.target_value ==
                   a_MOVE_SECOND.univariable.target_value;
    }

    if (a_MOVE_FIRST.is_bivariable_move) {
        return a_MOVE_FIRST.bivariable.alterations[0] ==
                   a_MOVE_SECOND.bivariable.alterations[0] &&
               a_MOVE_FIRST.bivariable.alterations[1] ==
                   a_MOVE_SECOND.bivariable.alterations[1];
    }

    if (a_MOVE_FIRST.general.alterations.size() !=
        a_MOVE_SECOND.general.alterations.size()) {
        return false;
    }

    if (a_MOVE_FIRST.general.related_constraint_ptrs.size() !=
        a_MOVE_SECOND.general.related_constraint_ptrs.size()) {
        return false;
    }

    const int ALTERATIONS_SIZE = a_MOVE_FIRST.general.alterations.size();
    for (int i = 0; i < ALTERATIONS_SIZE; i++) {
        if (a_MOVE_FIRST.general.alterations[i] !=
            a_MOVE_SECOND.general.alterations[i]) {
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