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
TEST(TestBidirectionalMap, initialize) {
    utility::BidirectionalMap<int, std::string> bmap;

    EXPECT_TRUE(bmap.empty());
}

/*****************************************************************************/
TEST(TestBidirectionalMap, size) {
    /// This test is covered by insert().
}

/*****************************************************************************/
TEST(TestBidirectionalMap, empty) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestBidirectionalMap, insert) {
    utility::BidirectionalMap<int, std::string> bidirectional_map;

    bidirectional_map.insert(0, "zero");
    bidirectional_map.insert(1, "one");
    bidirectional_map.insert(10, "ten");

    EXPECT_EQ("zero", bidirectional_map.forward_at(0));
    EXPECT_EQ("one", bidirectional_map.forward_at(1));
    EXPECT_EQ("ten", bidirectional_map.forward_at(10));

    EXPECT_EQ(0, bidirectional_map.reverse_at("zero"));
    EXPECT_EQ(1, bidirectional_map.reverse_at("one"));
    EXPECT_EQ(10, bidirectional_map.reverse_at("ten"));

    EXPECT_TRUE(bidirectional_map.contains_first(0));
    EXPECT_FALSE(bidirectional_map.contains_first(99));
    EXPECT_TRUE(bidirectional_map.contains_second("one"));
    EXPECT_FALSE(bidirectional_map.contains_second("missing"));

    EXPECT_EQ(3u, bidirectional_map.forward().size());
    EXPECT_EQ(3u, bidirectional_map.reverse().size());
    EXPECT_EQ(3, bidirectional_map.size());

    /// Duplicate key or value throws std::logic_error
    EXPECT_THROW(bidirectional_map.insert(0, "duplicate_first"),
                 std::logic_error);
    EXPECT_THROW(bidirectional_map.insert(2, "one"), std::logic_error);

    /// Erase by first and second
    bidirectional_map.erase_by_first(0);
    EXPECT_FALSE(bidirectional_map.contains_first(0));
    EXPECT_FALSE(bidirectional_map.contains_second("zero"));
    EXPECT_EQ(2, bidirectional_map.size());

    bidirectional_map.erase_by_second("ten");
    EXPECT_FALSE(bidirectional_map.contains_first(10));
    EXPECT_FALSE(bidirectional_map.contains_second("ten"));
    EXPECT_EQ(1, bidirectional_map.size());
}

/*****************************************************************************/
TEST(TestBidirectionalMap, erase_by_first) {
    /// This test is covered by insert().
}

/*****************************************************************************/
TEST(TestBidirectionalMap, erase_by_second) {
    /// This test is covered by insert().
}

/*****************************************************************************/
TEST(TestBidirectionalMap, contains_first) {
    /// This test is covered by insert().
}

/*****************************************************************************/
TEST(TestBidirectionalMap, contains_second) {
    /// This test is covered by insert().
}

/*****************************************************************************/
TEST(TestBidirectionalMap, forward_at) {
    /// This test is covered by insert().
}

/*****************************************************************************/
TEST(TestBidirectionalMap, reverse_at) {
    /// This test is covered by insert().
}

/*****************************************************************************/
TEST(TestBidirectionalMap, forward) {
    /// This test is covered by insert().
}

/*****************************************************************************/
TEST(TestBidirectionalMap, reverse) {
    /// This test is covered by insert().
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/