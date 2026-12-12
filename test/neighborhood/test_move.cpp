/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
/*****************************************************************************/
class TestMove : public ::testing::Test {
   protected:
    neighborhood::Move<int, double> create_general_move(
        std::initializer_list<
            std::pair<model_component::Variable<int, double>*, int>>
            a_ALTERATIONS) const {
        neighborhood::Move<int, double> move;
        move.as_general();
        for (const auto& [variable_ptr, value] : a_ALTERATIONS) {
            move.general.alterations.emplace_back(variable_ptr, value);
        }
        return move;
    }
};

/*****************************************************************************/
TEST_F(TestMove, constructor) {
    EXPECT_EQ(64u, sizeof(neighborhood::Move<int, double>));

    neighborhood::Move<int, double> move;

    EXPECT_EQ(0, static_cast<int>(move.hash));
    EXPECT_FLOAT_EQ(0.0, move.overlap_rate);

    EXPECT_EQ(neighborhood::MoveType::General, move.type);
    EXPECT_FALSE(move.is_selection_move);
    EXPECT_TRUE(move.is_univariable_move);
    EXPECT_FALSE(move.is_bivariable_move);
    EXPECT_FALSE(move.is_special_neighborhood_move);
    EXPECT_TRUE(move.is_available);
}

/*****************************************************************************/
TEST_F(TestMove, move_index) {
    neighborhood::Move<int, double> move;
    EXPECT_EQ(-1, move.move_index());

    move.univariable.move_index = 42;
    EXPECT_EQ(42, move.move_index());

    move.as_bivariable();
    EXPECT_EQ(-1, move.move_index());
    move.bivariable.move_index = 17;
    EXPECT_EQ(17, move.move_index());

    move.as_general();
    EXPECT_EQ(-1, move.move_index());
}

/*****************************************************************************/
TEST_F(TestMove, type_label) {
    /// This test is covered by other methods.
}

/*****************************************************************************/
TEST_F(TestMove, has_fixed_variable) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();
    variable_1.fix();

    /// The move does not have a fixed variable.
    {
        auto move = create_general_move({{&variable_0, 1}});
        EXPECT_FALSE(move.has_fixed_variable());
    }

    /// The move have a fixed variable.
    {
        auto move = create_general_move({{&variable_0, 1}, {&variable_1, 1}});
        EXPECT_TRUE(move.has_fixed_variable());
    }
}

/*****************************************************************************/
TEST_F(TestMove, has_selection_variable) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();

    model_component::Selection<int, double> selection;
    variable_1.set_selection_ptr(&selection);

    /// The move does not have a selection variable.
    {
        auto move = create_general_move({{&variable_0, 1}});
        EXPECT_FALSE(move.has_selection_variable());
    }

    /// The move has a selection variable.
    {
        auto move = create_general_move({{&variable_0, 1}, {&variable_1, 1}});
        EXPECT_TRUE(move.has_selection_variable());
    }
}

/*****************************************************************************/
TEST_F(TestMove, has_bound_violation) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();
    variable_0.set_bound(0, 10);
    variable_1.set_bound(0, 10);

    /// The move does not have a bound violation.
    {
        auto move = create_general_move({{&variable_0, 1}});
        EXPECT_FALSE(move.has_bound_violation());
    }

    /// The move has a bound violation.
    {
        auto move = create_general_move({{&variable_0, 1}, {&variable_1, 20}});
        EXPECT_TRUE(move.has_bound_violation());
    }
}

/*****************************************************************************/
TEST_F(TestMove, has_objective_improvable_variable) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();
    variable_0.set_is_objective_improvable(false);
    variable_1.set_is_objective_improvable(true);

    /// The move does not have an objective improvable variable.
    {
        auto move = create_general_move({{&variable_0, 1}});
        EXPECT_FALSE(move.has_objective_improvable_variable());
    }

    /// The move has an objective improvable variable.
    {
        auto move = create_general_move({{&variable_0, 1}, {&variable_1, 1}});
        EXPECT_TRUE(move.has_objective_improvable_variable());
    }
}

/*****************************************************************************/
TEST_F(TestMove, has_feasibility_improvable_variable) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();
    variable_0.set_is_feasibility_improvable(false);
    variable_1.set_is_feasibility_improvable(true);

    /// The move does not have a feasibility improvable variable.
    {
        auto move = create_general_move({{&variable_0, 1}});
        EXPECT_FALSE(move.has_feasibility_improvable_variable());
    }

    /// The move has a feasibility improvable variable.
    {
        auto move = create_general_move({{&variable_0, 1}, {&variable_1, 1}});
        EXPECT_TRUE(move.has_feasibility_improvable_variable());
    }
}

/*****************************************************************************/
TEST_F(TestMove, has_objective_improvable_variable_with_value_check) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();
    variable_0.set_is_objective_improvable(false);
    variable_1.set_is_objective_improvable(true);

    /// The move does not have an objective improvable variable.
    {
        neighborhood::Move<int, double> move;
        move.as_general();
        variable_0 = 0;
        variable_1 = 1;
        move.general.alterations.emplace_back(&variable_0, 1);
        move.general.alterations.emplace_back(&variable_1, 1);
        EXPECT_FALSE(move.has_objective_improvable_variable_with_value_check());
    }

    /// The move has an objective improvable variable.
    {
        neighborhood::Move<int, double> move;
        move.as_general();
        variable_0 = 0;
        variable_1 = 0;
        move.general.alterations.emplace_back(&variable_0, 1);
        move.general.alterations.emplace_back(&variable_1, 1);
        EXPECT_TRUE(move.has_objective_improvable_variable_with_value_check());
    }
}

/*****************************************************************************/
TEST_F(TestMove, has_feasibility_improvable_variable_with_value_check) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();
    variable_0.set_is_feasibility_improvable(false);
    variable_1.set_is_feasibility_improvable(true);

    /// The move does not have a feasibility improvable variable.
    {
        neighborhood::Move<int, double> move;
        move.as_general();
        variable_0 = 0;
        variable_1 = 1;
        move.general.alterations.emplace_back(&variable_0, 1);
        move.general.alterations.emplace_back(&variable_1, 1);
        EXPECT_FALSE(
            move.has_feasibility_improvable_variable_with_value_check());
    }

    /// The move has a feasibility improvable variable.
    {
        neighborhood::Move<int, double> move;
        move.as_general();
        variable_0 = 0;
        variable_1 = 0;
        move.general.alterations.emplace_back(&variable_0, 1);
        move.general.alterations.emplace_back(&variable_1, 1);
        EXPECT_TRUE(
            move.has_feasibility_improvable_variable_with_value_check());
    }
}

/*****************************************************************************/
TEST_F(TestMove, has_duplicate_variable) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();

    /// The move does not have a duplicated variable.
    {
        auto move = create_general_move({{&variable_0, 1}, {&variable_1, 1}});
        EXPECT_FALSE(move.has_duplicate_variable());
    }

    /// The move has a duplicated variable.
    {
        auto move = create_general_move({{&variable_0, 1}, {&variable_0, 1}});
        EXPECT_TRUE(move.has_duplicate_variable());
    }
}

/*****************************************************************************/
TEST_F(TestMove, compute_overlap_rate) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 5, 0, 1);
    auto&                     g = model.create_constraints("g", 3);

    g(0) = x(0) + x(1) + x(2) <= 1;
    g(1) = x(0) + x(1) + x(3) <= 1;
    g(2) = x(0) + x(2) + x(3) <= 1;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    /// x(0) has constraints {0, 1, 2} (size 3)
    /// x(1) has constraints {0, 1} (size 2)
    /// Intersection: {0, 1} (size 2), Union: {0, 1, 2} (size 3) => 2/3
    EXPECT_FLOAT_EQ(
        2.0f / 3.0f,
        (neighborhood::Move<int, double>::compute_overlap_rate(&x(0), &x(1))));

    /// x(1) has constraints {0, 1}
    /// x(2) has constraints {0, 2}
    /// Intersection: {0} (size 1), Union: {0, 1, 2} (size 3) => 1/3
    EXPECT_FLOAT_EQ(
        1.0f / 3.0f,
        (neighborhood::Move<int, double>::compute_overlap_rate(&x(1), &x(2))));

    /// Variable without related constraints (x(4))
    EXPECT_FLOAT_EQ(
        0.0f,
        (neighborhood::Move<int, double>::compute_overlap_rate(&x(4), &x(0))));
    EXPECT_FLOAT_EQ(
        0.0f,
        (neighborhood::Move<int, double>::compute_overlap_rate(&x(0), &x(4))));
}

/*****************************************************************************/
TEST_F(TestMove, setup_overlap_rate) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 4, 0, 1);
    auto&                     g = model.create_constraints("g", 3);

    g(0) = x(0) + x(1) + x(2) <= 1;
    g(1) = x(0) + x(1) + x(3) <= 1;
    g(2) = x(0) + x(2) + x(3) <= 1;

    model.reference().update_constraint_reference();
    model.builder().setup_variable_constraint_sensitivities();
    model.builder().setup_variable_related_constraint_ptrs();

    /// x(0) and x(1) have two common constraints.
    {
        auto move = create_general_move({{&x(0), 1}, {&x(1), 1}});
        move.setup_overlap_rate();

        EXPECT_FLOAT_EQ(2.0 / 3.0, move.overlap_rate);
    }

    /// x(0), x(1), and x(2) have one common constraint.
    {
        auto move = create_general_move({{&x(0), 1}, {&x(1), 1}});
        move.general.alterations.emplace_back(&x(2), 1);
        move.setup_overlap_rate();

        EXPECT_FLOAT_EQ(pow(1.0 / 3.0, 1.0 / (3 - 1)), move.overlap_rate);
    }

    /// x(0), x(1), x(2), and x(3) has no common constraint.
    {
        auto move = create_general_move({{&x(0), 1}, {&x(1), 1}});
        move.general.alterations.emplace_back(&x(2), 1);
        move.general.alterations.emplace_back(&x(3), 1);
        move.setup_overlap_rate();

        EXPECT_FLOAT_EQ(0.0, move.overlap_rate);
    }
}

/*****************************************************************************/
TEST_F(TestMove, setup_hash) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 4, 0, 1);

    model.builder().update_derived_components(true, false, 1);

    /// Case 1
    {
        auto move = create_general_move({{&x(0), 1}, {&x(1), 1}});

        std::uint_fast64_t hash = 0;
        for (const auto& alteration : move.general.alterations) {
            const auto KEY = static_cast<std::uint_fast64_t>(
                alteration.first->global_index());
            hash ^= (KEY * 0x9E3779B97F4A7C15ULL);
        }
        const std::uint16_t EXPECTED_HASH = static_cast<std::uint16_t>(
            (hash ^ (hash >> 16) ^ (hash >> 32) ^ (hash >> 48)) & 0xFFFF);

        move.setup_hash();
        EXPECT_EQ(EXPECTED_HASH, move.hash);
    }

    /// Case 2
    {
        auto move = create_general_move({{&x(0), 1}, {&x(1), 1}});
        move.general.alterations.emplace_back(&x(2), 1);

        std::uint_fast64_t hash = 0;
        for (const auto& alteration : move.general.alterations) {
            const auto KEY = static_cast<std::uint_fast64_t>(
                alteration.first->global_index());
            hash ^= (KEY * 0x9E3779B97F4A7C15ULL);
        }
        const std::uint16_t EXPECTED_HASH = static_cast<std::uint16_t>(
            (hash ^ (hash >> 16) ^ (hash >> 32) ^ (hash >> 48)) & 0xFFFF);

        move.setup_hash();
        EXPECT_EQ(EXPECTED_HASH, move.hash);
    }

    /// Case 3
    {
        auto move = create_general_move({{&x(0), 1}, {&x(1), 1}});
        move.general.alterations.emplace_back(&x(2), 1);
        move.general.alterations.emplace_back(&x(3), 1);

        std::uint_fast64_t hash = 0;
        for (const auto& alteration : move.general.alterations) {
            const auto KEY = static_cast<std::uint_fast64_t>(
                alteration.first->global_index());
            hash ^= (KEY * 0x9E3779B97F4A7C15ULL);
        }
        const std::uint16_t EXPECTED_HASH = static_cast<std::uint16_t>(
            (hash ^ (hash >> 16) ^ (hash >> 32) ^ (hash >> 48)) & 0xFFFF);

        move.setup_hash();
        EXPECT_EQ(EXPECTED_HASH, move.hash);
    }
}

/*****************************************************************************/
TEST_F(TestMove, setup_related_constraint_ptrs) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 3, 0, 1);
    auto& g = model.create_constraints("g", 3);

    g(0) = x(2) <= 1;
    g(1) = x(1) + x(2) <= 1;
    g(2) = x(0) + x(1) + x(2) <= 1;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto move = create_general_move({{&x(0), 1}, {&x(1), 1}});
    move.general.alterations.emplace_back(&x(2), 1);

    move.setup_related_constraint_ptrs();

    EXPECT_EQ(3, static_cast<int>(move.general.related_constraint_ptrs.size()));
    EXPECT_EQ(&g(0), move.general.related_constraint_ptrs[0]);
    EXPECT_EQ(&g(1), move.general.related_constraint_ptrs[1]);
    EXPECT_EQ(&g(2), move.general.related_constraint_ptrs[2]);
}

/*****************************************************************************/
TEST_F(TestMove, sort_and_unique_related_constraint_ptrs) {
    /// This test is covered by setup_related_constraint_ptrs().
}

/*****************************************************************************/
TEST_F(TestMove, try_create_chain_move) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 5, 0, 1);
    auto&                     g = model.create_constraints("g", 3);

    g(0) = x(0) + x(1) + x(2) <= 1;
    g(1) = x(0) + x(1) + x(3) <= 1;
    g(2) = x(0) + x(2) + x(3) <= 1;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    neighborhood::Move<int, double> move_0;
    move_0.as_general();
    move_0.general.alterations.emplace_back(&x(0), 1);
    move_0.setup_related_constraint_ptrs();

    neighborhood::Move<int, double> move_1;
    move_1.as_general();
    move_1.general.alterations.emplace_back(&x(1), 1);
    move_1.setup_related_constraint_ptrs();

    neighborhood::Move<int, double> move_2;
    move_2.as_general();
    move_2.general.alterations.emplace_back(&x(2), 1);
    move_2.setup_related_constraint_ptrs();

    neighborhood::Move<int, double> empty_move;
    empty_move.as_general();

    /// 1. Empty moves
    EXPECT_FALSE(neighborhood::try_create_chain_move(empty_move, move_0, 0.5f)
                     .has_value());
    EXPECT_FALSE(neighborhood::try_create_chain_move(move_0, empty_move, 0.5f)
                     .has_value());

    /// 2. Duplicate variable in univariable moves
    EXPECT_FALSE(
        neighborhood::try_create_chain_move(move_0, move_0, 0.0f).has_value());

    /// 3. Duplicate variable in multi-variable moves
    neighborhood::Move<int, double> move_0_1;
    move_0_1.as_general();
    move_0_1.general.alterations.emplace_back(&x(0), 1);
    move_0_1.general.alterations.emplace_back(&x(1), 1);
    move_0_1.setup_related_constraint_ptrs();

    neighborhood::Move<int, double> move_1_2;
    move_1_2.as_general();
    move_1_2.general.alterations.emplace_back(&x(1), 1);
    move_1_2.general.alterations.emplace_back(&x(2), 1);
    move_1_2.setup_related_constraint_ptrs();

    EXPECT_FALSE(neighborhood::try_create_chain_move(move_0_1, move_1_2, 0.0f)
                     .has_value());

    /// 4. Variable with 0 constraints
    neighborhood::Move<int, double> move_orphan;
    move_orphan.as_general();
    move_orphan.general.alterations.emplace_back(&x(4), 1);
    move_orphan.setup_related_constraint_ptrs();
    EXPECT_FALSE(neighborhood::try_create_chain_move(move_0, move_orphan, 0.0f)
                     .has_value());

    /// 5. Theoretical bound pruning:
    /// x(0) has 3 constraints, x(1) has 2 constraints.
    /// min=2, max=3. min <= max * threshold => 2 <= 3 * threshold => threshold
    /// >= 2/3 ≈ 0.6667 If threshold is 0.7f, theoretical bound check fails
    /// immediately.
    EXPECT_FALSE(
        neighborhood::try_create_chain_move(move_0, move_1, 0.7f).has_value());

    /// 6. Actual overlap rate is 2.0 / 3.0 ≈ 0.66667
    /// If threshold is 0.67f, it should return nullopt
    EXPECT_FALSE(
        neighborhood::try_create_chain_move(move_0, move_1, 0.67f).has_value());

    /// If threshold is 0.5f, it should succeed!
    auto result_opt = neighborhood::try_create_chain_move(move_0, move_1, 0.5f);
    ASSERT_TRUE(result_opt.has_value());

    const auto& chain_move = *result_opt;
    EXPECT_TRUE(chain_move.is_bivariable_move);
    EXPECT_EQ(&x(0), chain_move.bivariable.alterations[0].first);
    EXPECT_EQ(1, chain_move.bivariable.alterations[0].second);
    EXPECT_EQ(&x(1), chain_move.bivariable.alterations[1].first);
    EXPECT_EQ(1, chain_move.bivariable.alterations[1].second);

    EXPECT_FLOAT_EQ(2.0f / 3.0f, chain_move.overlap_rate);
    EXPECT_EQ(neighborhood::MoveType::Chain, chain_move.type);
    EXPECT_FALSE(chain_move.is_univariable_move);
    EXPECT_FALSE(chain_move.is_available);
    EXPECT_TRUE(chain_move.is_special_neighborhood_move);
    EXPECT_NE(0, static_cast<int>(chain_move.hash));

    /// 7. Three-variable move chaining:
    /// Chain (x(0), x(1)) with x(2):
    /// x(0) in {0,1,2}, x(1) in {0,1}, x(2) in {0,2}
    /// Common: {0} (size 1), Union: {0,1,2} (size 3)
    /// Overlap rate: (1/3)^(1/(3-1)) = sqrt(1/3) ≈ 0.57735
    auto result_3_opt =
        neighborhood::try_create_chain_move(chain_move, move_2, 0.5f);
    ASSERT_TRUE(result_3_opt.has_value());
    EXPECT_EQ(3, static_cast<int>(result_3_opt->general.alterations.size()));
    EXPECT_FLOAT_EQ(std::pow(1.0f / 3.0f, 1.0f / 2.0f),
                    result_3_opt->overlap_rate);

    /// Fails when threshold is too high (e.g. 0.6f)
    EXPECT_FALSE(neighborhood::try_create_chain_move(chain_move, move_2, 0.6f)
                     .has_value());
}

/*****************************************************************************/
TEST_F(TestMove, related_variable_ptrs_vector) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 3, 0, 1);

    auto move = create_general_move({{&x(0), 1}, {&x(1), 1}});
    move.general.alterations.emplace_back(&x(2), 1);

    auto related_variable_ptrs_vector = move.related_variable_ptrs_vector();

    EXPECT_EQ(3, static_cast<int>(related_variable_ptrs_vector.size()));
    EXPECT_EQ(&x(0), related_variable_ptrs_vector[0]);
    EXPECT_EQ(&x(1), related_variable_ptrs_vector[1]);
    EXPECT_EQ(&x(2), related_variable_ptrs_vector[2]);
}

/*****************************************************************************/
TEST_F(TestMove, operator_plus) {
    model::Model<int, double> model;

    auto& x = model.create_variable("x", 0, 10);
    auto& y = model.create_variable("y", 0, 10);
    auto& z = model.create_variable("z", 0, 10);

    [[maybe_unused]] auto& g = model.create_constraint("g", x + y <= 10);
    [[maybe_unused]] auto& h = model.create_constraint("h", y + z <= 10);
    [[maybe_unused]] auto& v = model.create_constraint("v", x + z <= 10);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto variable_ptrs = model.reference().variable.variable_ptrs;

    /// Single moves.
    neighborhood::Move<int, double> move_x;
    move_x.as_general();
    move_x.general.alterations.emplace_back(variable_ptrs[0], 1);
    move_x.general.related_constraint_ptrs =
        variable_ptrs[0]->related_constraint_ptrs();

    neighborhood::Move<int, double> move_y;
    move_y.as_general();
    move_y.general.alterations.emplace_back(variable_ptrs[1], 2);
    move_y.general.related_constraint_ptrs =
        variable_ptrs[1]->related_constraint_ptrs();

    neighborhood::Move<int, double> move_z;
    move_z.as_general();
    move_z.general.alterations.emplace_back(variable_ptrs[2], 3);
    move_z.general.related_constraint_ptrs =
        variable_ptrs[2]->related_constraint_ptrs();

    /// Combined move for x and y.
    auto move_x_y = move_x + move_y;
    EXPECT_FALSE(move_x_y.has_duplicate_variable());
    EXPECT_EQ(2, static_cast<int>(move_x_y.general.alterations.size()));
    EXPECT_EQ(
        3, static_cast<int>(move_x_y.general.related_constraint_ptrs.size()));
    EXPECT_EQ(neighborhood::MoveType::Chain, move_x_y.type);

    EXPECT_EQ(variable_ptrs[0], move_x_y.general.alterations[0].first);
    EXPECT_EQ(1, move_x_y.general.alterations[0].second);

    EXPECT_EQ(variable_ptrs[1], move_x_y.general.alterations[1].first);
    EXPECT_EQ(2, move_x_y.general.alterations[1].second);

    /// Combined move for x, y, and z.
    auto move_x_y_z = move_x_y + move_z;
    EXPECT_FALSE(move_x_y_z.has_duplicate_variable());
    EXPECT_EQ(3, static_cast<int>(move_x_y_z.general.alterations.size()));
    EXPECT_EQ(
        3, static_cast<int>(move_x_y_z.general.related_constraint_ptrs.size()));
    EXPECT_EQ(neighborhood::MoveType::Chain, move_x_y_z.type);

    EXPECT_EQ(variable_ptrs[0], move_x_y_z.general.alterations[0].first);
    EXPECT_EQ(1, move_x_y_z.general.alterations[0].second);

    EXPECT_EQ(variable_ptrs[1], move_x_y_z.general.alterations[1].first);
    EXPECT_EQ(2, move_x_y_z.general.alterations[1].second);

    EXPECT_EQ(variable_ptrs[2], move_x_y_z.general.alterations[2].first);
    EXPECT_EQ(3, move_x_y_z.general.alterations[2].second);

    /// Combined move for x, y, and z, which has duplication.
    auto move_x_y_z_z = move_x_y_z + move_z;
    EXPECT_TRUE(move_x_y_z_z.has_duplicate_variable());
    EXPECT_EQ(4, static_cast<int>(move_x_y_z_z.general.alterations.size()));
    EXPECT_EQ(3, static_cast<int>(
                     move_x_y_z_z.general.related_constraint_ptrs.size()));
    EXPECT_EQ(neighborhood::MoveType::Chain, move_x_y_z_z.type);

    EXPECT_EQ(variable_ptrs[0], move_x_y_z_z.general.alterations[0].first);
    EXPECT_EQ(1, move_x_y_z_z.general.alterations[0].second);

    EXPECT_EQ(variable_ptrs[1], move_x_y_z_z.general.alterations[1].first);
    EXPECT_EQ(2, move_x_y_z_z.general.alterations[1].second);

    EXPECT_EQ(variable_ptrs[2], move_x_y_z_z.general.alterations[2].first);
    EXPECT_EQ(3, move_x_y_z_z.general.alterations[2].second);

    EXPECT_EQ(variable_ptrs[2], move_x_y_z_z.general.alterations[3].first);
    EXPECT_EQ(3, move_x_y_z_z.general.alterations[3].second);
}

/*****************************************************************************/
TEST_F(TestMove, operator_equal) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();

    auto constraint =
        model_component::Constraint<int, double>::create_instance();

    /// Not equal: The number of alterations are different.
    {
        neighborhood::Move<int, double> move_0;
        move_0.as_general();
        move_0.general.alterations.emplace_back(&variable_0, 1);

        neighborhood::Move<int, double> move_1;
        move_1.as_general();
        move_1.general.alterations.emplace_back(&variable_0, 1);
        move_1.general.alterations.emplace_back(&variable_1, 1);

        EXPECT_FALSE(move_0 == move_1);
        EXPECT_TRUE(move_0 != move_1);
    }

    /// Not equal: The number of related constraints are different.
    {
        neighborhood::Move<int, double> move_0;
        move_0.as_general();
        move_0.general.alterations.emplace_back(&variable_0, 1);

        neighborhood::Move<int, double> move_1;
        move_1.as_general();
        move_1.general.alterations.emplace_back(&variable_0, 1);
        move_1.general.related_constraint_ptrs.push_back(&constraint);

        EXPECT_FALSE(move_0 == move_1);
        EXPECT_TRUE(move_0 != move_1);
    }

    /// Not equal: The overlap rates are different.
    {
        neighborhood::Move<int, double> move_0;
        move_0.as_general();
        move_0.general.alterations.emplace_back(&variable_0, 1);
        move_0.overlap_rate = 0.0;

        neighborhood::Move<int, double> move_1;
        move_1.as_general();
        move_1.general.alterations.emplace_back(&variable_0, 1);
        move_1.overlap_rate = 0.1;

        EXPECT_FALSE(move_0 == move_1);
        EXPECT_TRUE(move_0 != move_1);
    }

    /// Not equal: The included variables are different.
    {
        neighborhood::Move<int, double> move_0;
        move_0.as_general();
        move_0.general.alterations.emplace_back(&variable_0, 1);

        neighborhood::Move<int, double> move_1;
        move_1.as_general();
        move_1.general.alterations.emplace_back(&variable_1, 1);

        EXPECT_FALSE(move_0 == move_1);
        EXPECT_TRUE(move_0 != move_1);
    }

    /// Not equal: The target values are different.
    {
        neighborhood::Move<int, double> move_0;
        move_0.as_general();
        move_0.general.alterations.emplace_back(&variable_0, 0);

        neighborhood::Move<int, double> move_1;
        move_1.as_general();
        move_1.general.alterations.emplace_back(&variable_0, 1);

        EXPECT_FALSE(move_0 == move_1);
        EXPECT_TRUE(move_0 != move_1);
    }

    /// Not equal: The included variables are different.
    {
        neighborhood::Move<int, double> move_0;
        move_0.as_general();
        move_0.general.alterations.emplace_back(&variable_0, 0);
        move_0.general.alterations.emplace_back(&variable_1, 1);

        neighborhood::Move<int, double> move_1;
        move_1.as_general();
        move_0.general.alterations.emplace_back(&variable_1, 1);
        move_0.general.alterations.emplace_back(&variable_1, 1);

        EXPECT_FALSE(move_0 == move_1);
        EXPECT_TRUE(move_0 != move_1);
    }

    /// Equal
    {
        neighborhood::Move<int, double> move_0;
        move_0.as_general();
        move_0.general.alterations.emplace_back(&variable_0, 1);

        neighborhood::Move<int, double> move_1;
        move_1.as_general();
        move_1.general.alterations.emplace_back(&variable_0, 1);

        EXPECT_TRUE(move_0 == move_1);
        EXPECT_FALSE(move_0 != move_1);
    }

    /// Equal
    {
        neighborhood::Move<int, double> move_0;
        move_0.as_general();
        move_0.general.alterations.emplace_back(&variable_0, 1);
        move_0.general.alterations.emplace_back(&variable_1, 1);

        neighborhood::Move<int, double> move_1;
        move_1.as_general();
        move_1.general.alterations.emplace_back(&variable_0, 1);
        move_1.general.alterations.emplace_back(&variable_1, 1);

        EXPECT_TRUE(move_0 == move_1);
        EXPECT_FALSE(move_0 != move_1);
    }
}

/*****************************************************************************/
TEST_F(TestMove, bivariable_move) {
    auto variable_0 = model_component::Variable<int, double>::create_instance();
    auto variable_1 = model_component::Variable<int, double>::create_instance();

    variable_0.set_bound(0, 10);
    variable_1.set_bound(0, 10);

    neighborhood::Move<int, double> move;
    move.as_bivariable();
    move.bivariable.alterations[0] = {&variable_0, 3};
    move.bivariable.alterations[1] = {&variable_1, 7};
    move.setup_hash();

    EXPECT_FALSE(move.is_univariable_move);
    EXPECT_TRUE(move.is_bivariable_move);
    EXPECT_EQ(&variable_0, move.bivariable.alterations[0].first);
    EXPECT_EQ(&variable_1, move.bivariable.alterations[1].first);
    EXPECT_EQ(3, move.bivariable.alterations[0].second);
    EXPECT_EQ(7, move.bivariable.alterations[1].second);

    EXPECT_FALSE(move.has_duplicate_variable());
    EXPECT_FALSE(move.has_bound_violation());
    EXPECT_FALSE(move.has_fixed_variable());

    /// Test bound violation
    move.bivariable.alterations[1].second = 15;
    EXPECT_TRUE(move.has_bound_violation());
    move.bivariable.alterations[1].second = 7;

    /// Test duplicate variable
    move.bivariable.alterations[1].first = &variable_0;
    EXPECT_TRUE(move.has_duplicate_variable());
    move.bivariable.alterations[1].first = &variable_1;

    /// Test copy & move
    auto copy_move = move;
    EXPECT_TRUE(copy_move.is_bivariable_move);
    EXPECT_EQ(move, copy_move);

    auto moved_move = std::move(copy_move);
    EXPECT_TRUE(moved_move.is_bivariable_move);
    EXPECT_EQ(move, moved_move);

    /// Test transition move creation
    auto transition = move.create_bivariable_transition_move();
    EXPECT_FALSE(transition.is_bivariable_move);
    EXPECT_FALSE(transition.is_univariable_move);
    ASSERT_EQ(2u, transition.general.alterations.size());
    EXPECT_EQ(&variable_0, transition.general.alterations[0].first);
    EXPECT_EQ(3, transition.general.alterations[0].second);
    EXPECT_EQ(&variable_1, transition.general.alterations[1].first);
    EXPECT_EQ(7, transition.general.alterations[1].second);
}

/*****************************************************************************/
TEST_F(TestMove, is_acceptable_bivariable_move) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 5);
    auto&                     c = model.create_constraint("c", x(0) == x(1));
    x(0)                        = 2;
    x(1)                        = 2;
    model.updater().update();

    neighborhood::Move<int, double> move;
    move.as_bivariable();
    move.bivariable.alterations[0]            = {&x(0), 3};
    move.bivariable.alterations[1]            = {&x(1), 3};
    move.bivariable.associated_constraint_ptr = &c(0);
    move.is_available                         = true;

    EXPECT_TRUE(move.is_acceptable_bivariable_move());

    /// Unavailable move
    move.is_available = false;
    EXPECT_FALSE(move.is_acceptable_bivariable_move());
    move.is_available = true;

    /// Bound violation
    move.bivariable.alterations[0].second = 10;
    EXPECT_FALSE(move.is_acceptable_bivariable_move());
    move.bivariable.alterations[0].second = 3;

    /// Associated constraint infeasible
    x(1) = 4;
    model.updater().update();
    EXPECT_FALSE(move.is_acceptable_bivariable_move());
}

/*****************************************************************************/
TEST_F(TestMove, is_acceptable_binary_pair_move) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    auto& c = model.create_constraint("c", x(0) + x(1) == 1);
    x(0)    = 1;
    x(1)    = 0;
    model.updater().update();

    neighborhood::Move<int, double> move;
    move.as_bivariable();
    move.bivariable.alterations[0]            = {&x(0), 0};
    move.bivariable.alterations[1]            = {&x(1), 1};
    move.bivariable.associated_constraint_ptr = &c(0);
    move.is_available                         = true;

    EXPECT_TRUE(move.is_acceptable_binary_pair_move());

    /// Matching current value on either variable is rejected
    move.bivariable.alterations[0].second = 1;
    EXPECT_FALSE(move.is_acceptable_binary_pair_move());
    move.bivariable.alterations[0].second = 0;

    /// Unavailable move
    move.is_available = false;
    EXPECT_FALSE(move.is_acceptable_binary_pair_move());
    move.is_available = true;

    /// Associated constraint infeasible
    x(1) = 1;
    model.updater().update();
    EXPECT_FALSE(move.is_acceptable_binary_pair_move());
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/