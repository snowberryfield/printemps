/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

#include <cmath>
#include <limits>
#include <string>
#include <utility>

namespace {
using namespace printemps;

/*****************************************************************************/
class TestConstrainedValue : public ::testing::Test {};

/*****************************************************************************/
/// Covers: default constructor, copy constructor, move constructor,
/// default_value(), lower_bound(), upper_bound(), is_lower_inclusive(),
/// is_upper_inclusive(), forbidden_values()
TEST_F(TestConstrainedValue, constructor) {
    {
        utility::ConstrainedValue<int> constrained_value;
        EXPECT_EQ(0, constrained_value.value());
        EXPECT_EQ(0, static_cast<int>(constrained_value));
        EXPECT_EQ(0, constrained_value.default_value());
        EXPECT_EQ(std::numeric_limits<int>::lowest(),
                  constrained_value.lower_bound());
        EXPECT_EQ(std::numeric_limits<int>::max(),
                  constrained_value.upper_bound());
        EXPECT_TRUE(constrained_value.is_lower_inclusive());
        EXPECT_TRUE(constrained_value.is_upper_inclusive());
        EXPECT_TRUE(constrained_value.forbidden_values().empty());
        EXPECT_EQ("", constrained_value.name());
        EXPECT_EQ("", constrained_value.prefix());
        EXPECT_EQ("", constrained_value.full_name());
    }

    {
        utility::ConstrainedValue<double> constrained_value;
        EXPECT_DOUBLE_EQ(0.0, constrained_value.value());
        EXPECT_DOUBLE_EQ(std::numeric_limits<double>::lowest(),
                         constrained_value.lower_bound());
        EXPECT_DOUBLE_EQ(std::numeric_limits<double>::max(),
                         constrained_value.upper_bound());
        EXPECT_TRUE(constrained_value.is_lower_inclusive());
        EXPECT_TRUE(constrained_value.is_upper_inclusive());
    }

    {
        auto original = utility::ConstrainedValue<int>::Builder(5)
                            .prefix("tabu_search")
                            .name("iteration_max")
                            .bounds(1, 100, true, true)
                            .forbidden_value(13)
                            .build();
        original = 42;

        auto copied(original);
        EXPECT_EQ(42, copied.value());
        EXPECT_EQ(5, copied.default_value());
        EXPECT_EQ(1, copied.lower_bound());
        EXPECT_EQ(100, copied.upper_bound());
        EXPECT_EQ("tabu_search.iteration_max", copied.full_name());
        EXPECT_THROW(copied = 13, std::runtime_error);
        EXPECT_THROW(copied = 0, std::runtime_error);

        auto moved(std::move(copied));
        EXPECT_EQ(42, moved.value());
        EXPECT_EQ(5, moved.default_value());
        EXPECT_EQ("tabu_search.iteration_max", moved.full_name());
        EXPECT_THROW(moved = 13, std::runtime_error);
    }
}

/*****************************************************************************/
/// Covers: Builder::Builder(), Builder::name(), Builder::prefix(),
/// Builder::lower_bound(), Builder::upper_bound(), Builder::bounds(),
/// Builder::forbidden_value(), Builder::forbidden_values(), Builder::build()
TEST_F(TestConstrainedValue, build) {
    {
        auto constrained_value =
            utility::ConstrainedValue<double>::Builder(120.0)
                .prefix("general")
                .name("time_max")
                .lower_bound(0.0, true)
                .build();

        EXPECT_DOUBLE_EQ(120.0, constrained_value.value());
        EXPECT_DOUBLE_EQ(120.0, constrained_value.default_value());
        EXPECT_DOUBLE_EQ(0.0, constrained_value.lower_bound());
        EXPECT_DOUBLE_EQ(std::numeric_limits<double>::max(),
                         constrained_value.upper_bound());
        EXPECT_TRUE(constrained_value.is_lower_inclusive());
        EXPECT_TRUE(constrained_value.is_upper_inclusive());
        EXPECT_EQ("general", constrained_value.prefix());
        EXPECT_EQ("time_max", constrained_value.name());
    }

    {
        auto constrained_value = utility::ConstrainedValue<int>::Builder(5)
                                     .upper_bound(10, false)
                                     .build();

        EXPECT_EQ(std::numeric_limits<int>::lowest(),
                  constrained_value.lower_bound());
        EXPECT_EQ(10, constrained_value.upper_bound());
        EXPECT_TRUE(constrained_value.is_lower_inclusive());
        EXPECT_FALSE(constrained_value.is_upper_inclusive());
    }

    {
        auto constrained_value = utility::ConstrainedValue<double>::Builder(0.5)
                                     .bounds(0.0, 1.0, false, true)
                                     .build();

        EXPECT_DOUBLE_EQ(0.0, constrained_value.lower_bound());
        EXPECT_DOUBLE_EQ(1.0, constrained_value.upper_bound());
        EXPECT_FALSE(constrained_value.is_lower_inclusive());
        EXPECT_TRUE(constrained_value.is_upper_inclusive());
    }

    {
        auto constrained_value = utility::ConstrainedValue<int>::Builder(1)
                                     .bounds(-5, 5, true, true)
                                     .forbidden_value(0)
                                     .forbidden_values({-2, 2, 0})
                                     .build();

        EXPECT_EQ(3u, constrained_value.forbidden_values().size());
        EXPECT_EQ(0, constrained_value.forbidden_values()[0]);
        EXPECT_EQ(-2, constrained_value.forbidden_values()[1]);
        EXPECT_EQ(2, constrained_value.forbidden_values()[2]);
    }
}

/*****************************************************************************/
TEST_F(TestConstrainedValue, build_throws) {
    const double POSITIVE_INFINITY = std::numeric_limits<double>::infinity();
    const double NEGATIVE_INFINITY = -std::numeric_limits<double>::infinity();
    const double QUIET_NAN         = std::numeric_limits<double>::quiet_NaN();

    // lower > upper
    {
        EXPECT_THROW(utility::ConstrainedValue<int>::Builder(5)
                         .bounds(10, 0, true, true)
                         .build(),
                     std::runtime_error);
    }

    // Empty intervals: (5, 5], [5, 5), (5, 5)
    {
        EXPECT_THROW(utility::ConstrainedValue<int>::Builder(5)
                         .bounds(5, 5, false, true)
                         .build(),
                     std::runtime_error);
        EXPECT_THROW(utility::ConstrainedValue<int>::Builder(5)
                         .bounds(5, 5, true, false)
                         .build(),
                     std::runtime_error);
        EXPECT_THROW(utility::ConstrainedValue<int>::Builder(5)
                         .bounds(5, 5, false, false)
                         .build(),
                     std::runtime_error);
    }

    // Non-finite bounds
    {
        EXPECT_THROW(utility::ConstrainedValue<double>::Builder(1.0)
                         .lower_bound(NEGATIVE_INFINITY)
                         .build(),
                     std::runtime_error);
        EXPECT_THROW(utility::ConstrainedValue<double>::Builder(1.0)
                         .upper_bound(POSITIVE_INFINITY)
                         .build(),
                     std::runtime_error);
        EXPECT_THROW(utility::ConstrainedValue<double>::Builder(1.0)
                         .lower_bound(QUIET_NAN)
                         .build(),
                     std::runtime_error);
    }

    // Invalid default values
    {
        EXPECT_THROW(utility::ConstrainedValue<double>::Builder(-1.0)
                         .lower_bound(0.0, true)
                         .build(),
                     std::runtime_error);
        EXPECT_THROW(utility::ConstrainedValue<double>::Builder(0.0)
                         .lower_bound(0.0, false)
                         .build(),
                     std::runtime_error);
        EXPECT_THROW(utility::ConstrainedValue<int>::Builder(0)
                         .forbidden_value(0)
                         .build(),
                     std::runtime_error);
        EXPECT_THROW(
            utility::ConstrainedValue<double>::Builder(POSITIVE_INFINITY)
                .build(),
            std::runtime_error);
        EXPECT_THROW(
            utility::ConstrainedValue<double>::Builder(QUIET_NAN).build(),
            std::runtime_error);
    }
}

/*****************************************************************************/
/// Covers: operator=(const T_Value), operator=(const ConstrainedValue &),
/// operator=(ConstrainedValue &&), operator T_Value(), value()
TEST_F(TestConstrainedValue, operator_assign) {
    // Value assignment and implicit conversion
    {
        auto constrained_value =
            utility::ConstrainedValue<double>::Builder(120.0)
                .prefix("general")
                .name("time_max")
                .lower_bound(0.0, true)
                .build();

        double read_value = constrained_value;
        EXPECT_DOUBLE_EQ(120.0, read_value);
        EXPECT_DOUBLE_EQ(120.0, constrained_value.value());

        constrained_value = 60.5;
        read_value        = constrained_value;
        EXPECT_DOUBLE_EQ(60.5, read_value);
        EXPECT_DOUBLE_EQ(60.5, constrained_value.value());

        constrained_value = 0.0;
        EXPECT_DOUBLE_EQ(0.0, constrained_value.value());
    }

    // Default numeric limits bounds
    {
        utility::ConstrainedValue<int> constrained_value;
        constrained_value = std::numeric_limits<int>::lowest();
        EXPECT_EQ(std::numeric_limits<int>::lowest(),
                  constrained_value.value());
        constrained_value = std::numeric_limits<int>::max();
        EXPECT_EQ(std::numeric_limits<int>::max(), constrained_value.value());
    }

    // Copy and move assignment
    {
        auto original = utility::ConstrainedValue<int>::Builder(5)
                            .prefix("tabu_search")
                            .name("iteration_max")
                            .bounds(1, 100, true, true)
                            .forbidden_value(13)
                            .build();
        original = 42;

        utility::ConstrainedValue<int> copy_assigned;
        copy_assigned = original;
        EXPECT_EQ(42, copy_assigned.value());
        EXPECT_EQ(5, copy_assigned.default_value());
        EXPECT_EQ("tabu_search.iteration_max", copy_assigned.full_name());
        EXPECT_THROW(copy_assigned = 101, std::runtime_error);

        utility::ConstrainedValue<int> move_assigned;
        move_assigned = std::move(copy_assigned);
        EXPECT_EQ(42, move_assigned.value());
        EXPECT_EQ("tabu_search.iteration_max", move_assigned.full_name());
        EXPECT_THROW(move_assigned = 13, std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestConstrainedValue, operator_assign_throws) {
    // Lower and upper bound violations (open/closed) and strong guarantee
    {
        auto constrained_value = utility::ConstrainedValue<double>::Builder(0.5)
                                     .prefix("general")
                                     .name("ratio")
                                     .bounds(0.0, 1.0, false, true)
                                     .forbidden_values({0.25, 0.75})
                                     .build();

        try {
            constrained_value = 0.0;
            FAIL() << "Expected std::runtime_error";
        } catch (const std::runtime_error &exception) {
            const std::string MESSAGE = exception.what();
            EXPECT_NE(std::string::npos, MESSAGE.find("general.ratio"));
            EXPECT_NE(std::string::npos, MESSAGE.find("(0, 1]"));
            EXPECT_NE(std::string::npos,
                      MESSAGE.find("excluding {0.25, 0.75}"));
        }
        EXPECT_DOUBLE_EQ(0.5, constrained_value.value());

        EXPECT_THROW(constrained_value = 1.01, std::runtime_error);
        EXPECT_THROW(constrained_value = 0.25, std::runtime_error);
        EXPECT_THROW(constrained_value = 0.75, std::runtime_error);
        EXPECT_DOUBLE_EQ(0.5, constrained_value.value());
    }

    // Name-only error message
    {
        auto constrained_value = utility::ConstrainedValue<int>::Builder(1)
                                     .name("seed")
                                     .lower_bound(0, true)
                                     .build();

        try {
            constrained_value = -1;
            FAIL() << "Expected std::runtime_error";
        } catch (const std::runtime_error &exception) {
            const std::string MESSAGE = exception.what();
            EXPECT_NE(std::string::npos, MESSAGE.find("'seed'"));
        }
        EXPECT_EQ(1, constrained_value.value());
    }

    // Non-finite floating point values
    {
        auto constrained_value =
            utility::ConstrainedValue<double>::Builder(1.0).build();
        const double POSITIVE_INFINITY =
            std::numeric_limits<double>::infinity();
        const double NEGATIVE_INFINITY =
            -std::numeric_limits<double>::infinity();
        const double QUIET_NAN = std::numeric_limits<double>::quiet_NaN();

        EXPECT_THROW(constrained_value = POSITIVE_INFINITY, std::runtime_error);
        EXPECT_THROW(constrained_value = NEGATIVE_INFINITY, std::runtime_error);
        EXPECT_THROW(constrained_value = QUIET_NAN, std::runtime_error);
        EXPECT_DOUBLE_EQ(1.0, constrained_value.value());
    }
}

/*****************************************************************************/
/// Covers: operator+=(), operator-=(), operator*=(), operator/=(),
/// operator%=()
TEST_F(TestConstrainedValue, operator_add_assign) {
    // Integer compound assignments
    {
        auto constrained_value = utility::ConstrainedValue<int>::Builder(10)
                                     .bounds(0, 20, true, true)
                                     .forbidden_value(15)
                                     .build();

        constrained_value += 4;
        EXPECT_EQ(14, constrained_value.value());
        EXPECT_THROW(constrained_value += 1, std::runtime_error);
        EXPECT_EQ(14, constrained_value.value());

        constrained_value -= 4;
        EXPECT_EQ(10, constrained_value.value());
        EXPECT_THROW(constrained_value -= 11, std::runtime_error);
        EXPECT_EQ(10, constrained_value.value());

        constrained_value *= 2;
        EXPECT_EQ(20, constrained_value.value());
        EXPECT_THROW(constrained_value *= 2, std::runtime_error);
        EXPECT_EQ(20, constrained_value.value());

        constrained_value /= 2;
        EXPECT_EQ(10, constrained_value.value());
        EXPECT_THROW(constrained_value /= 0, std::runtime_error);
        EXPECT_EQ(10, constrained_value.value());

        constrained_value %= 4;
        EXPECT_EQ(2, constrained_value.value());
        EXPECT_THROW(constrained_value %= 0, std::runtime_error);
        EXPECT_EQ(2, constrained_value.value());
    }

    // Floating-point compound assignments
    {
        auto constrained_value = utility::ConstrainedValue<double>::Builder(2.0)
                                     .bounds(0.0, 10.0, true, true)
                                     .build();

        constrained_value += 3.0;
        EXPECT_DOUBLE_EQ(5.0, constrained_value.value());
        constrained_value -= 1.0;
        EXPECT_DOUBLE_EQ(4.0, constrained_value.value());
        constrained_value *= 2.5;
        EXPECT_DOUBLE_EQ(10.0, constrained_value.value());
        constrained_value /= 2.0;
        EXPECT_DOUBLE_EQ(5.0, constrained_value.value());

        EXPECT_THROW(constrained_value /= 0.0, std::runtime_error);
        EXPECT_THROW(constrained_value += 6.0, std::runtime_error);
        EXPECT_DOUBLE_EQ(5.0, constrained_value.value());
    }
}

/*****************************************************************************/
/// Covers: operator++(), operator++(int), operator--(), operator--(int)
TEST_F(TestConstrainedValue, operator_increment) {
    {
        auto constrained_value = utility::ConstrainedValue<int>::Builder(1)
                                     .bounds(0, 3, true, true)
                                     .forbidden_value(2)
                                     .build();

        // Prefix and postfix decrement
        EXPECT_EQ(0, (--constrained_value).value());
        EXPECT_THROW(--constrained_value, std::runtime_error);
        EXPECT_EQ(0, constrained_value.value());

        // Prefix increment
        EXPECT_EQ(1, (++constrained_value).value());

        // Postfix increment into forbidden value throws and keeps previous
        EXPECT_THROW(constrained_value++, std::runtime_error);
        EXPECT_EQ(1, constrained_value.value());
    }

    {
        auto constrained_value = utility::ConstrainedValue<int>::Builder(1)
                                     .bounds(0, 3, true, true)
                                     .build();

        auto previous_increment = constrained_value++;
        EXPECT_EQ(1, previous_increment.value());
        EXPECT_EQ(2, constrained_value.value());

        auto previous_decrement = constrained_value--;
        EXPECT_EQ(2, previous_decrement.value());
        EXPECT_EQ(1, constrained_value.value());
    }
}

/*****************************************************************************/
TEST_F(TestConstrainedValue, reset) {
    auto constrained_value = utility::ConstrainedValue<double>::Builder(120.0)
                                 .lower_bound(0.0, true)
                                 .build();
    constrained_value = 30.0;
    EXPECT_DOUBLE_EQ(30.0, constrained_value.value());

    constrained_value.reset();
    EXPECT_DOUBLE_EQ(120.0, constrained_value.value());
}

/*****************************************************************************/
TEST_F(TestConstrainedValue, is_valid) {
    // Closed and open lower bounds
    {
        auto closed = utility::ConstrainedValue<double>::Builder(1.0)
                          .lower_bound(0.0, true)
                          .build();
        EXPECT_TRUE(closed.is_valid(0.0));
        EXPECT_TRUE(closed.is_valid(10.0));
        EXPECT_FALSE(closed.is_valid(-1e-12));

        auto open = utility::ConstrainedValue<double>::Builder(1.0)
                        .lower_bound(0.0, false)
                        .build();
        EXPECT_FALSE(open.is_valid(0.0));
        EXPECT_TRUE(open.is_valid(1e-12));
        EXPECT_FALSE(open.is_valid(-1.0));
    }

    // Closed and open upper bounds
    {
        auto closed = utility::ConstrainedValue<int>::Builder(5)
                          .upper_bound(10, true)
                          .build();
        EXPECT_TRUE(closed.is_valid(10));
        EXPECT_TRUE(closed.is_valid(-100));
        EXPECT_FALSE(closed.is_valid(11));

        auto open = utility::ConstrainedValue<int>::Builder(5)
                        .upper_bound(10, false)
                        .build();
        EXPECT_FALSE(open.is_valid(10));
        EXPECT_TRUE(open.is_valid(9));
    }

    // Combined bounds: [0, 1], (0, 1], [0, 1), (0, 1), and single-point [5, 5]
    {
        auto closed_closed = utility::ConstrainedValue<double>::Builder(0.5)
                                 .bounds(0.0, 1.0, true, true)
                                 .build();
        EXPECT_TRUE(closed_closed.is_valid(0.0));
        EXPECT_TRUE(closed_closed.is_valid(1.0));
        EXPECT_FALSE(closed_closed.is_valid(-0.01));
        EXPECT_FALSE(closed_closed.is_valid(1.01));

        auto open_closed = utility::ConstrainedValue<double>::Builder(0.5)
                               .bounds(0.0, 1.0, false, true)
                               .build();
        EXPECT_FALSE(open_closed.is_valid(0.0));
        EXPECT_TRUE(open_closed.is_valid(1.0));
        EXPECT_TRUE(open_closed.is_valid(0.5));

        auto closed_open = utility::ConstrainedValue<double>::Builder(0.5)
                               .bounds(0.0, 1.0, true, false)
                               .build();
        EXPECT_TRUE(closed_open.is_valid(0.0));
        EXPECT_FALSE(closed_open.is_valid(1.0));
        EXPECT_TRUE(closed_open.is_valid(0.5));

        auto open_open = utility::ConstrainedValue<double>::Builder(0.5)
                             .bounds(0.0, 1.0, false, false)
                             .build();
        EXPECT_FALSE(open_open.is_valid(0.0));
        EXPECT_FALSE(open_open.is_valid(1.0));
        EXPECT_TRUE(open_open.is_valid(0.5));

        auto single_point = utility::ConstrainedValue<int>::Builder(5)
                                .bounds(5, 5, true, true)
                                .build();
        EXPECT_TRUE(single_point.is_valid(5));
        EXPECT_FALSE(single_point.is_valid(4));
        EXPECT_FALSE(single_point.is_valid(6));
    }

    // Forbidden values
    {
        auto constrained_value = utility::ConstrainedValue<int>::Builder(1)
                                     .bounds(-5, 5, true, true)
                                     .forbidden_value(0)
                                     .forbidden_values({-2, 2})
                                     .build();
        EXPECT_TRUE(constrained_value.is_valid(-5));
        EXPECT_TRUE(constrained_value.is_valid(-1));
        EXPECT_TRUE(constrained_value.is_valid(1));
        EXPECT_TRUE(constrained_value.is_valid(5));
        EXPECT_FALSE(constrained_value.is_valid(0));
        EXPECT_FALSE(constrained_value.is_valid(-2));
        EXPECT_FALSE(constrained_value.is_valid(2));
    }

    // Non-finite floating point values
    {
        utility::ConstrainedValue<double> constrained_value;
        EXPECT_TRUE(
            constrained_value.is_valid(std::numeric_limits<double>::lowest()));
        EXPECT_TRUE(
            constrained_value.is_valid(std::numeric_limits<double>::max()));
        EXPECT_FALSE(constrained_value.is_valid(
            std::numeric_limits<double>::infinity()));
        EXPECT_FALSE(constrained_value.is_valid(
            -std::numeric_limits<double>::infinity()));
        EXPECT_FALSE(constrained_value.is_valid(
            std::numeric_limits<double>::quiet_NaN()));
    }
}

/*****************************************************************************/
/// Covers: name(), prefix(), full_name()
TEST_F(TestConstrainedValue, full_name) {
    {
        auto constrained_value = utility::ConstrainedValue<int>::Builder(1)
                                     .prefix("general")
                                     .name("time_max")
                                     .build();
        EXPECT_EQ("general", constrained_value.prefix());
        EXPECT_EQ("time_max", constrained_value.name());
        EXPECT_EQ("general.time_max", constrained_value.full_name());
    }

    {
        auto constrained_value =
            utility::ConstrainedValue<int>::Builder(1).name("seed").build();
        EXPECT_EQ("", constrained_value.prefix());
        EXPECT_EQ("seed", constrained_value.name());
        EXPECT_EQ("seed", constrained_value.full_name());
    }

    {
        auto constrained_value = utility::ConstrainedValue<int>::Builder(1)
                                     .prefix("general")
                                     .build();
        EXPECT_EQ("general", constrained_value.prefix());
        EXPECT_EQ("", constrained_value.name());
        EXPECT_EQ("general", constrained_value.full_name());
    }

    {
        utility::ConstrainedValue<int> constrained_value;
        EXPECT_EQ("", constrained_value.prefix());
        EXPECT_EQ("", constrained_value.name());
        EXPECT_EQ("", constrained_value.full_name());
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
