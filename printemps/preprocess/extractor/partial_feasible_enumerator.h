/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_EXTRACTOR_PARTIAL_FEASIBLE_ENUMERATOR_H__
#define PRINTEMPS_PREPROCESS_EXTRACTOR_PARTIAL_FEASIBLE_ENUMERATOR_H__

namespace printemps::preprocess {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct PartialFeasibleEnumeratorResult {
    std::vector<model_component::ConstraintGroup<T_Variable, T_Expression>>
        small_constraint_groups;
    std::vector<model_component::ConstraintGroup<T_Variable, T_Expression>>
        neighborhood_constraint_groups;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class PartialFeasibleEnumerator {
   public:
    inline static const std::string LABEL = "Partial Feasible Enumerator";
    static constexpr int            MIN_NUMBER_OF_VARIABLES = 3;
    static constexpr int            MAX_NUMBER_OF_VARIABLES = 10;

   private:
    const model::Model<T_Variable, T_Expression>* m_model_ptr;
    std::vector<model_component::ConstraintGroup<T_Variable, T_Expression>>
        m_small_constraint_groups;
    std::vector<model_component::ConstraintGroup<T_Variable, T_Expression>>
         m_neighborhood_constraint_groups;
    bool m_is_up_to_date;

   public:
    /*************************************************************************/
    PartialFeasibleEnumerator(void) {
        this->initialize();
    }

    /*************************************************************************/
    PartialFeasibleEnumerator(
        const model::Model<T_Variable, T_Expression>* a_MODEL_PTR) {
        this->setup(a_MODEL_PTR);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
        m_small_constraint_groups.clear();
        m_neighborhood_constraint_groups.clear();
        m_is_up_to_date = false;
    }

    /*************************************************************************/
    inline void setup(
        const model::Model<T_Variable, T_Expression>* a_MODEL_PTR) {
        this->initialize();
        m_model_ptr = a_MODEL_PTR;
    }

    /*************************************************************************/
    inline void invalidate(void) noexcept {
        m_is_up_to_date = false;
    }

    /*************************************************************************/
    inline bool is_up_to_date(void) const noexcept {
        return m_is_up_to_date;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::ConstraintGroup<T_Variable, T_Expression>>&
    small_constraint_groups(void) const noexcept {
        return m_small_constraint_groups;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::ConstraintGroup<T_Variable, T_Expression>>&
    neighborhood_constraint_groups(void) const noexcept {
        return m_neighborhood_constraint_groups;
    }

   private:
    /*************************************************************************/
    inline static bool is_subset_sorted(
        const std::vector<model_component::Variable<T_Variable, T_Expression>*>&
            a_SUPERSET,
        const std::vector<model_component::Variable<T_Variable, T_Expression>*>&
            a_SUBSET) noexcept {
        if (a_SUBSET.size() > a_SUPERSET.size()) {
            return false;
        }
        size_t superset_position = 0;
        size_t subset_position   = 0;
        while (superset_position < a_SUPERSET.size() &&
               subset_position < a_SUBSET.size()) {
            const int SUPERSET_INDEX =
                a_SUPERSET[superset_position]->global_index();
            const int SUBSET_INDEX = a_SUBSET[subset_position]->global_index();
            if (SUPERSET_INDEX == SUBSET_INDEX) {
                superset_position++;
                subset_position++;
            } else if (SUPERSET_INDEX < SUBSET_INDEX) {
                superset_position++;
            } else {
                return false;
            }
        }
        return subset_position == a_SUBSET.size();
    }

    /*************************************************************************/
    inline void build_small_constraint_groups(void) {
        using VariablePtr =
            model_component::Variable<T_Variable, T_Expression>*;
        using ConstraintPtr =
            model_component::Constraint<T_Variable, T_Expression>*;

        std::map<std::vector<VariablePtr>, std::vector<ConstraintPtr>>
            exact_groups_map;
        std::map<std::vector<VariablePtr>, std::vector<ConstraintPtr>>
            pair_constraints_map;

        int max_global_index = -1;

        for (auto* constraint_ptr :
             m_model_ptr->reference().constraint.enabled_constraint_ptrs) {
            if (!constraint_ptr->structure()
                     .has_only_binary_or_selection_variable) {
                continue;
            }

            const auto& SENSITIVITIES =
                constraint_ptr->expression().sensitivities();

            std::vector<VariablePtr> variable_ptrs;
            variable_ptrs.reserve(MAX_NUMBER_OF_VARIABLES + 1);

            bool has_selection_variable = false;
            bool has_too_many_variables = false;
            for (const auto& sensitivity : SENSITIVITIES) {
                if (!sensitivity.first->is_fixed()) {
                    if (sensitivity.first->type() ==
                        model_component::VariableType::Selection) {
                        has_selection_variable = true;
                        break;
                    }
                    if (static_cast<int>(variable_ptrs.size()) >=
                        MAX_NUMBER_OF_VARIABLES) {
                        has_too_many_variables = true;
                        break;
                    }
                    variable_ptrs.push_back(sensitivity.first);
                }
            }

            if (has_selection_variable || has_too_many_variables) {
                continue;
            }

            const int NUMBER_OF_MUTABLE_VARIABLES =
                static_cast<int>(variable_ptrs.size());

            if (NUMBER_OF_MUTABLE_VARIABLES < 2) {
                continue;
            }

            std::stable_sort(variable_ptrs.begin(), variable_ptrs.end(),
                             [](const auto& a_FIRST, const auto& a_SECOND) {
                                 return a_FIRST->global_index() <
                                        a_SECOND->global_index();
                             });

            if (variable_ptrs.back()->global_index() > max_global_index) {
                max_global_index = variable_ptrs.back()->global_index();
            }

            if (NUMBER_OF_MUTABLE_VARIABLES >= MIN_NUMBER_OF_VARIABLES) {
                exact_groups_map[variable_ptrs].push_back(constraint_ptr);
            } else {
                pair_constraints_map[variable_ptrs].push_back(constraint_ptr);
            }
        }

        m_small_constraint_groups.clear();
        m_neighborhood_constraint_groups.clear();

        if (exact_groups_map.empty() || max_global_index < 0) {
            return;
        }

        /**
         * Sort unique variable sets (size 3..MAX) in descending order of size
         * so that maximal sets become parent groups and subsets are absorbed.
         */
        struct CandidateSet {
            std::vector<VariablePtr>   variable_ptrs;
            std::vector<ConstraintPtr> constraint_ptrs;
        };

        std::vector<CandidateSet> candidates;
        candidates.reserve(exact_groups_map.size());
        for (auto& entry : exact_groups_map) {
            candidates.push_back(
                CandidateSet{entry.first, std::move(entry.second)});
        }

        std::stable_sort(candidates.begin(), candidates.end(),
                         [](const auto& a_FIRST, const auto& a_SECOND) {
                             return a_FIRST.variable_ptrs.size() >
                                    a_SECOND.variable_ptrs.size();
                         });

        std::vector<CandidateSet>     parent_groups;
        std::vector<std::vector<int>> variable_to_parent_groups(
            static_cast<size_t>(max_global_index) + 1);

        for (auto& candidate : candidates) {
            // Find variable in candidate with minimum parent-group degree.
            int min_variable_index = candidate.variable_ptrs[0]->global_index();
            size_t min_degree =
                variable_to_parent_groups[min_variable_index].size();
            for (size_t k = 1; k < candidate.variable_ptrs.size(); k++) {
                const int VARIABLE_INDEX =
                    candidate.variable_ptrs[k]->global_index();
                const size_t DEGREE =
                    variable_to_parent_groups[VARIABLE_INDEX].size();
                if (DEGREE < min_degree) {
                    min_degree         = DEGREE;
                    min_variable_index = VARIABLE_INDEX;
                    if (min_degree == 0) {
                        break;
                    }
                }
            }

            bool is_absorbed = false;
            if (min_degree > 0) {
                for (const int PARENT_INDEX :
                     variable_to_parent_groups[min_variable_index]) {
                    if (is_subset_sorted(
                            parent_groups[PARENT_INDEX].variable_ptrs,
                            candidate.variable_ptrs)) {
                        auto& parent_constraint_ptrs =
                            parent_groups[PARENT_INDEX].constraint_ptrs;
                        parent_constraint_ptrs.insert(
                            parent_constraint_ptrs.end(),
                            candidate.constraint_ptrs.begin(),
                            candidate.constraint_ptrs.end());
                        is_absorbed = true;
                    }
                }
            }

            if (!is_absorbed) {
                const int NEW_PARENT_INDEX =
                    static_cast<int>(parent_groups.size());
                for (const auto* variable_ptr : candidate.variable_ptrs) {
                    variable_to_parent_groups[variable_ptr->global_index()]
                        .push_back(NEW_PARENT_INDEX);
                }
                parent_groups.push_back(std::move(candidate));
            }
        }

        /**
         * Attach 2-variable constraints to every parent group that contains
         * both variables.
         */
        for (const auto& entry : pair_constraints_map) {
            const auto& VARIABLE_PTRS        = entry.first;
            const auto& CONSTRAINT_PTRS      = entry.second;
            const int   FIRST_VARIABLE_INDEX = VARIABLE_PTRS[0]->global_index();
            const int SECOND_VARIABLE_INDEX  = VARIABLE_PTRS[1]->global_index();
            const auto& FIRST_PARENT_INDICES =
                variable_to_parent_groups[FIRST_VARIABLE_INDEX];
            const auto& SECOND_PARENT_INDICES =
                variable_to_parent_groups[SECOND_VARIABLE_INDEX];
            if (FIRST_PARENT_INDICES.empty() || SECOND_PARENT_INDICES.empty()) {
                continue;
            }
            // Both lists are sorted in ascending order of parent index.
            size_t first_position  = 0;
            size_t second_position = 0;
            while (first_position < FIRST_PARENT_INDICES.size() &&
                   second_position < SECOND_PARENT_INDICES.size()) {
                if (FIRST_PARENT_INDICES[first_position] ==
                    SECOND_PARENT_INDICES[second_position]) {
                    auto& parent_constraint_ptrs =
                        parent_groups[FIRST_PARENT_INDICES[first_position]]
                            .constraint_ptrs;
                    parent_constraint_ptrs.insert(parent_constraint_ptrs.end(),
                                                  CONSTRAINT_PTRS.begin(),
                                                  CONSTRAINT_PTRS.end());
                    first_position++;
                    second_position++;
                } else if (FIRST_PARENT_INDICES[first_position] <
                           SECOND_PARENT_INDICES[second_position]) {
                    first_position++;
                } else {
                    second_position++;
                }
            }
        }

        m_small_constraint_groups.reserve(parent_groups.size());
        for (auto& parent : parent_groups) {
            if (parent.constraint_ptrs.size() < 2) {
                continue;
            }
            model_component::ConstraintGroup<T_Variable, T_Expression>
                constraint_group;
            constraint_group.variable_ptrs = std::move(parent.variable_ptrs);
            constraint_group.constraint_ptrs =
                std::move(parent.constraint_ptrs);
            m_small_constraint_groups.push_back(std::move(constraint_group));
        }
    }

    /*************************************************************************/
    inline static bool check_constraint_value(
        const T_Expression                     a_VALUE,
        const model_component::ConstraintSense a_SENSE) noexcept {
        T_Expression violation = static_cast<T_Expression>(0);
        switch (a_SENSE) {
            case model_component::ConstraintSense::Less:
                violation = std::max(a_VALUE, static_cast<T_Expression>(0));
                break;
            case model_component::ConstraintSense::Equal:
                violation = std::abs(a_VALUE);
                break;
            case model_component::ConstraintSense::Greater:
                violation = std::max(-a_VALUE, static_cast<T_Expression>(0));
                break;
        }
        return violation < constant::EPSILON;
    }

    /*************************************************************************/
    inline void enumerate_group_masks(
        std::vector<std::vector<uint16_t>>& a_active_masks_list,
        [[maybe_unused]] const bool         a_IS_ENABLED_PARALLEL,
        [[maybe_unused]] const int          a_NUMBER_OF_THREADS) {
        struct PrecomputedConstraint {
            T_Expression                                      constant_value;
            std::array<T_Expression, MAX_NUMBER_OF_VARIABLES> coefficients;
            std::array<int, MAX_NUMBER_OF_VARIABLES>          nonzero_indices;
            int                                               nonzero_count;
            model_component::ConstraintSense                  sense;
        };

        const int GROUPS_SIZE =
            static_cast<int>(m_small_constraint_groups.size());
        a_active_masks_list.assign(GROUPS_SIZE, {});

#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(dynamic) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int group_index = 0; group_index < GROUPS_SIZE; group_index++) {
            const auto& CONSTRAINT_GROUP =
                m_small_constraint_groups[group_index];
            const auto& VARIABLE_PTRS   = CONSTRAINT_GROUP.variable_ptrs;
            const auto& CONSTRAINT_PTRS = CONSTRAINT_GROUP.constraint_ptrs;

            const int NUMBER_OF_MUTABLE_VARIABLES =
                static_cast<int>(VARIABLE_PTRS.size());

            std::vector<PrecomputedConstraint> precomputed_constraints;
            precomputed_constraints.reserve(CONSTRAINT_PTRS.size());

            for (auto* constraint_ptr : CONSTRAINT_PTRS) {
                const auto& EXPRESSION    = constraint_ptr->expression();
                const auto& SENSITIVITIES = EXPRESSION.sensitivities();

                PrecomputedConstraint precomputed;
                precomputed.constant_value = EXPRESSION.constant_value();
                precomputed.coefficients.fill(static_cast<T_Expression>(0));
                precomputed.nonzero_count = 0;
                precomputed.sense         = constraint_ptr->sense();

                for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
                    const auto ITERATOR = SENSITIVITIES.find(VARIABLE_PTRS[i]);
                    if (ITERATOR != SENSITIVITIES.end() &&
                        ITERATOR->second != static_cast<T_Expression>(0)) {
                        precomputed.coefficients[i] = ITERATOR->second;
                        precomputed
                            .nonzero_indices[precomputed.nonzero_count++] = i;
                    }
                }

                for (const auto& sensitivity : SENSITIVITIES) {
                    if (sensitivity.first->is_fixed()) {
                        precomputed.constant_value +=
                            sensitivity.first->value() * sensitivity.second;
                    }
                }

                precomputed_constraints.push_back(precomputed);
            }

            // Place the tightest constraint first (Equal preferred) to prune
            // masks as early as possible.
            size_t best_first_index = 0;
            for (size_t constraint_index = 1;
                 constraint_index < precomputed_constraints.size();
                 constraint_index++) {
                const bool IS_CURRENT_EQUAL =
                    precomputed_constraints[constraint_index].sense ==
                    model_component::ConstraintSense::Equal;
                const bool IS_BEST_EQUAL =
                    precomputed_constraints[best_first_index].sense ==
                    model_component::ConstraintSense::Equal;
                if (IS_CURRENT_EQUAL && !IS_BEST_EQUAL) {
                    best_first_index = constraint_index;
                } else if (IS_CURRENT_EQUAL == IS_BEST_EQUAL &&
                           precomputed_constraints[constraint_index]
                                   .nonzero_count >
                               precomputed_constraints[best_first_index]
                                   .nonzero_count) {
                    best_first_index = constraint_index;
                }
            }
            if (best_first_index != 0) {
                std::swap(precomputed_constraints[0],
                          precomputed_constraints[best_first_index]);
            }

            /**
             * Enumerate feasible masks incrementally:
             * - First constraint: O(2^K) DP (1 addition per mask).
             * - Subsequent constraints: sparse evaluation over surviving masks.
             */
            const int TOTAL_PATTERNS = 1 << NUMBER_OF_MUTABLE_VARIABLES;
            std::vector<uint16_t> active_masks;
            active_masks.reserve(TOTAL_PATTERNS);

            {
                const auto& FIRST_CONSTRAINT = precomputed_constraints[0];
                std::array<T_Expression, 1 << MAX_NUMBER_OF_VARIABLES> values;
                values[0] = FIRST_CONSTRAINT.constant_value;
                if (check_constraint_value(values[0], FIRST_CONSTRAINT.sense)) {
                    active_masks.push_back(0);
                }
                for (int bit = 0; bit < NUMBER_OF_MUTABLE_VARIABLES; bit++) {
                    const int          HALF = 1 << bit;
                    const T_Expression COEFFICIENT =
                        FIRST_CONSTRAINT.coefficients[bit];
                    for (int mask = 0; mask < HALF; mask++) {
                        const T_Expression VALUE = values[mask] + COEFFICIENT;
                        values[mask | HALF]      = VALUE;
                        if (check_constraint_value(VALUE,
                                                   FIRST_CONSTRAINT.sense)) {
                            active_masks.push_back(
                                static_cast<uint16_t>(mask | HALF));
                        }
                    }
                }
            }

            for (size_t constraint_index = 1;
                 constraint_index < precomputed_constraints.size() &&
                 !active_masks.empty();
                 constraint_index++) {
                const auto& PRECOMPUTED =
                    precomputed_constraints[constraint_index];
                const int NONZERO_COUNT = PRECOMPUTED.nonzero_count;
                size_t    write_index   = 0;
                for (size_t mask_index = 0; mask_index < active_masks.size();
                     mask_index++) {
                    const uint16_t MASK  = active_masks[mask_index];
                    T_Expression   value = PRECOMPUTED.constant_value;
                    for (int k = 0; k < NONZERO_COUNT; k++) {
                        const int VARIABLE_INDEX =
                            PRECOMPUTED.nonzero_indices[k];
                        if ((MASK >> VARIABLE_INDEX) & 1) {
                            value += PRECOMPUTED.coefficients[VARIABLE_INDEX];
                        }
                    }
                    if (check_constraint_value(value, PRECOMPUTED.sense)) {
                        active_masks[write_index++] = MASK;
                    }
                }
                active_masks.resize(write_index);
            }

            a_active_masks_list[group_index] = std::move(active_masks);
        }

        for (int group_index = 0; group_index < GROUPS_SIZE; group_index++) {
            if (a_active_masks_list[group_index].empty()) {
                throw error_handler::InfeasibleError(
                    utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Infeasibility was detected while enumerating "
                        "partial feasible solutions for small constraint "
                        "groups."));
            }
        }
    }

    /*************************************************************************/
    inline void extract_from_masks(
        const std::vector<std::vector<uint16_t>>& a_ACTIVE_MASKS_LIST,
        [[maybe_unused]] const bool               a_IS_ENABLED_PARALLEL,
        [[maybe_unused]] const int                a_NUMBER_OF_THREADS) {
        const int GROUPS_SIZE =
            static_cast<int>(m_small_constraint_groups.size());

#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(dynamic) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int group_index = 0; group_index < GROUPS_SIZE; group_index++) {
            auto& constraint_group    = m_small_constraint_groups[group_index];
            const auto& VARIABLE_PTRS = constraint_group.variable_ptrs;
            const auto& ACTIVE_MASKS  = a_ACTIVE_MASKS_LIST[group_index];

            const int NUMBER_OF_MUTABLE_VARIABLES =
                static_cast<int>(VARIABLE_PTRS.size());
            const int TOTAL_PATTERNS = 1 << NUMBER_OF_MUTABLE_VARIABLES;

            constraint_group.number_of_solutions =
                static_cast<int>(ACTIVE_MASKS.size());
            constraint_group.solutions.clear();
            constraint_group.fixed_variables.clear();
            constraint_group.equal_variable_pairs.clear();
            constraint_group.not_equal_variable_pairs.clear();
            constraint_group.implied_binary_clauses.clear();

            if (ACTIVE_MASKS.empty()) {
                continue;
            }

            /**
             * 1. Extract implicitly fixed variables via bitwise AND/OR.
             */
            uint16_t and_mask = static_cast<uint16_t>(TOTAL_PATTERNS - 1);
            uint16_t or_mask  = 0;
            for (const uint16_t MASK : ACTIVE_MASKS) {
                and_mask &= MASK;
                or_mask |= MASK;
            }

            uint16_t fixed_bit_mask = 0;
            for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
                if ((and_mask >> i) & 1) {
                    constraint_group.fixed_variables.emplace_back(
                        VARIABLE_PTRS[i], 1);
                    fixed_bit_mask |= static_cast<uint16_t>(1u << i);
                } else if (!((or_mask >> i) & 1)) {
                    constraint_group.fixed_variables.emplace_back(
                        VARIABLE_PTRS[i], 0);
                    fixed_bit_mask |= static_cast<uint16_t>(1u << i);
                }
            }

            /**
             * 2. Extract pairwise variable relationships (=, !=, and 4 types of
             *    2-literal implied clauses).
             */
            for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
                if ((fixed_bit_mask >> i) & 1) {
                    continue;
                }
                for (int j = i + 1; j < NUMBER_OF_MUTABLE_VARIABLES; j++) {
                    if ((fixed_bit_mask >> j) & 1) {
                        continue;
                    }
                    uint8_t seen_pattern_mask = 0;
                    for (const uint16_t MASK : ACTIVE_MASKS) {
                        const uint8_t PATTERN = static_cast<uint8_t>(
                            (((MASK >> i) & 1) << 1) | ((MASK >> j) & 1));
                        seen_pattern_mask |=
                            static_cast<uint8_t>(1u << PATTERN);
                        if (seen_pattern_mask == 0x0F) {
                            break;
                        }
                    }

                    // bit0=(0,0), bit1=(0,1), bit2=(1,0), bit3=(1,1)
                    if (seen_pattern_mask == 0x0F) {
                        continue;
                    } else if (seen_pattern_mask == 0x09) {
                        // Only (0,0) and (1,1): x_i == x_j
                        constraint_group.equal_variable_pairs.emplace_back(
                            VARIABLE_PTRS[i], VARIABLE_PTRS[j]);
                    } else if (seen_pattern_mask == 0x06) {
                        // Only (0,1) and (1,0): x_i != x_j
                        constraint_group.not_equal_variable_pairs.emplace_back(
                            VARIABLE_PTRS[i], VARIABLE_PTRS[j]);
                    } else if (seen_pattern_mask == 0x07) {
                        // (1,1) forbidden: ~x_i v ~x_j (x_i + x_j <= 1)
                        constraint_group.implied_binary_clauses.push_back(
                            {VARIABLE_PTRS[i], true, VARIABLE_PTRS[j], true});
                    } else if (seen_pattern_mask == 0x0E) {
                        // (0,0) forbidden: x_i v x_j (x_i + x_j >= 1)
                        constraint_group.implied_binary_clauses.push_back(
                            {VARIABLE_PTRS[i], false, VARIABLE_PTRS[j], false});
                    } else if (seen_pattern_mask == 0x0B) {
                        // (1,0) forbidden: ~x_i v x_j (x_i <= x_j)
                        constraint_group.implied_binary_clauses.push_back(
                            {VARIABLE_PTRS[i], true, VARIABLE_PTRS[j], false});
                    } else if (seen_pattern_mask == 0x0D) {
                        // (0,1) forbidden: x_i v ~x_j (x_j <= x_i)
                        constraint_group.implied_binary_clauses.push_back(
                            {VARIABLE_PTRS[i], false, VARIABLE_PTRS[j], true});
                    }
                }
            }

            /**
             * 3. Materialize explicit solution tuples only for neighborhood
             *    candidates (#Sols < #Vars).
             */
            if (static_cast<int>(ACTIVE_MASKS.size()) <
                NUMBER_OF_MUTABLE_VARIABLES) {
                constraint_group.solutions.reserve(ACTIVE_MASKS.size());
                for (const uint16_t MASK : ACTIVE_MASKS) {
                    std::vector<std::pair<
                        model_component::Variable<T_Variable, T_Expression>*,
                        int>>
                        solution;
                    solution.reserve(NUMBER_OF_MUTABLE_VARIABLES);
                    for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
                        solution.push_back({VARIABLE_PTRS[i],
                                            static_cast<int>((MASK >> i) & 1)});
                    }
                    constraint_group.solutions.push_back(std::move(solution));
                }
            }
        }
    }

    /*************************************************************************/
    inline void build_neighborhood_constraint_groups(void) {
        m_neighborhood_constraint_groups.clear();
        for (const auto& constraint_group : m_small_constraint_groups) {
            if (!constraint_group.solutions.empty() &&
                constraint_group.solutions.size() <
                    constraint_group.variable_ptrs.size()) {
                m_neighborhood_constraint_groups.push_back(constraint_group);
            }
        }
    }

   public:
    /*************************************************************************/
    inline void print(
        const PartialFeasibleEnumeratorResult<T_Variable, T_Expression>&
            a_RESULT) const {
        if (a_RESULT.small_constraint_groups.empty()) {
            return;
        }

        struct RowStatistics {
            int number_of_variables       = 0;
            int number_of_constraints     = 0;
            int number_of_solutions       = 0;
            int number_of_fixed_variables = 0;
            int number_of_equal_pairs     = 0;
            int number_of_not_equal_pairs = 0;
            int number_of_binary_clauses  = 0;
        };

        const std::string BORDER_OUTER =
            "------+-----------------------------+-----------------------------"
            "--------------";
        const std::string HEADER_1 =
            "      |      Constraint Group       |            Extracted "
            "Relations            ";
        const std::string BORDER_INNER =
            "------+---------+---------+---------+---------+---------+---------"
            "+-------------";
        const std::string HEADER_2 =
            "  No. |    Vars | Constrs |    Sols |   Fixed |   Equal | "
            "Not Eq. | Bin.Clauses ";

        auto format_row = [](const std::string&   a_LABEL,
                             const RowStatistics& a_STATISTICS) -> std::string {
            return a_LABEL + "| " +
                   utility::int_format(a_STATISTICS.number_of_variables, 7) +
                   " | " +
                   utility::int_format(a_STATISTICS.number_of_constraints, 7) +
                   " | " +
                   utility::int_format(a_STATISTICS.number_of_solutions, 7) +
                   " | " +
                   utility::int_format(a_STATISTICS.number_of_fixed_variables,
                                       7) +
                   " | " +
                   utility::int_format(a_STATISTICS.number_of_equal_pairs, 7) +
                   " | " +
                   utility::int_format(a_STATISTICS.number_of_not_equal_pairs,
                                       7) +
                   " | " +
                   utility::int_format(a_STATISTICS.number_of_binary_clauses,
                                       11) +
                   " ";
        };

        utility::print(BORDER_OUTER, true);
        utility::print(HEADER_1, true);
        utility::print(BORDER_INNER, true);
        utility::print(HEADER_2, true);
        utility::print(BORDER_INNER, true);

        int group_number = 0;
        for (const auto& constraint_group : a_RESULT.small_constraint_groups) {
            group_number++;
            RowStatistics row;
            row.number_of_variables =
                static_cast<int>(constraint_group.variable_ptrs.size());
            row.number_of_constraints =
                static_cast<int>(constraint_group.constraint_ptrs.size());
            row.number_of_solutions = constraint_group.number_of_solutions;
            row.number_of_fixed_variables =
                static_cast<int>(constraint_group.fixed_variables.size());
            row.number_of_equal_pairs =
                static_cast<int>(constraint_group.equal_variable_pairs.size());
            row.number_of_not_equal_pairs = static_cast<int>(
                constraint_group.not_equal_variable_pairs.size());
            row.number_of_binary_clauses = static_cast<int>(
                constraint_group.implied_binary_clauses.size());

            utility::print(
                format_row(utility::int_format(group_number, 5) + " ", row),
                true);
        }

        utility::print(BORDER_INNER, true);
    }

    /*************************************************************************/
    inline PartialFeasibleEnumeratorResult<T_Variable, T_Expression> run(
        const bool a_IS_ENABLED_PRINT, const bool a_IS_ENABLED_PARALLEL,
        const int a_NUMBER_OF_THREADS) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message(
            "Enumerating partial feasible solutions for small constraint "
            "groups...",
            a_IS_ENABLED_PRINT);

        this->build_small_constraint_groups();
        std::vector<std::vector<uint16_t>> active_masks_list;
        this->enumerate_group_masks(active_masks_list, a_IS_ENABLED_PARALLEL,
                                    a_NUMBER_OF_THREADS);
        this->extract_from_masks(active_masks_list, a_IS_ENABLED_PARALLEL,
                                 a_NUMBER_OF_THREADS);
        this->build_neighborhood_constraint_groups();
        m_is_up_to_date = true;

        const PartialFeasibleEnumeratorResult<T_Variable, T_Expression> RESULT{
            m_small_constraint_groups, m_neighborhood_constraint_groups};

        if (a_IS_ENABLED_PRINT) {
            this->print(RESULT);
            utility::print_message("Done.", true);
        }
        return RESULT;
    }
};
}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
