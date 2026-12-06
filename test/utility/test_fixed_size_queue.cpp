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
class TestFixedSizeQueue : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, constructor) {
    utility::FixedSizeQueue<int> default_queue;
    EXPECT_EQ(0, default_queue.size());
    EXPECT_EQ(0, default_queue.max_size());
    EXPECT_THROW(default_queue.min(), std::logic_error);
    EXPECT_THROW(default_queue.max(), std::logic_error);
    EXPECT_THROW(default_queue.average(), std::logic_error);

    utility::FixedSizeQueue<double> sized_queue(10);
    EXPECT_EQ(0, sized_queue.size());
    EXPECT_EQ(10, sized_queue.max_size());
    EXPECT_THROW(sized_queue.min(), std::logic_error);
    EXPECT_THROW(sized_queue.max(), std::logic_error);
    EXPECT_THROW(sized_queue.average(), std::logic_error);
}

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, initialize) {
    utility::FixedSizeQueue<int> queue(10);
    queue.push(1);
    queue.push(2);
    queue.initialize();

    EXPECT_EQ(0, queue.size());
    EXPECT_EQ(0, queue.max_size());
    EXPECT_THROW(queue.min(), std::logic_error);
    EXPECT_THROW(queue.max(), std::logic_error);
    EXPECT_THROW(queue.average(), std::logic_error);
}

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, setup) {
    utility::FixedSizeQueue<int> queue;
    queue.setup(5);
    EXPECT_EQ(0, queue.size());
    EXPECT_EQ(5, queue.max_size());

    queue.setup(-3);
    EXPECT_EQ(0, queue.size());
    EXPECT_EQ(0, queue.max_size());
}

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, clear) {
    utility::FixedSizeQueue<int> queue(300);
    for (int i = 0; i < 350; i++) {
        queue.push(i);
    }
    EXPECT_EQ(300, queue.size());
    EXPECT_EQ(50, queue.min());
    EXPECT_EQ(349, queue.max());

    queue.clear();
    EXPECT_EQ(0, queue.size());
    EXPECT_EQ(300, queue.max_size());
    EXPECT_THROW(queue.min(), std::logic_error);
    EXPECT_THROW(queue.max(), std::logic_error);
    EXPECT_THROW(queue.average(), std::logic_error);

    queue.push(42);
    EXPECT_EQ(1, queue.size());
    EXPECT_EQ(42, queue.min());
    EXPECT_EQ(42, queue.max());
    EXPECT_DOUBLE_EQ(42.0, queue.average());
}

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, push) {
    /// Large window (> 256) monotonic deque path verified against exact
    /// brute-force sliding window over multiple full wraps
    const int WINDOW_SIZE = 300;
    const int TOTAL_STEPS = 950;

    utility::FixedSizeQueue<double> queue(WINDOW_SIZE);
    std::deque<double>              reference;
    utility::UniformRandom<std::uniform_int_distribution<int>, int> random(
        -1000, 1000, 0);

    for (int step = 0; step < TOTAL_STEPS; step++) {
        double value = 0.0;
        if (step < 320) {
            value = static_cast<double>(step);
        } else if (step < 640) {
            value = static_cast<double>(640 - step);
        } else {
            value = static_cast<double>(random.generate_random()) * 0.25;
        }

        queue.push(value);
        if (static_cast<int>(reference.size()) == WINDOW_SIZE) {
            reference.pop_front();
        }
        reference.push_back(value);

        double expected_sum = 0.0;
        double expected_min = reference.front();
        double expected_max = reference.front();
        for (const double element : reference) {
            expected_sum += element;
            expected_min = std::min(expected_min, element);
            expected_max = std::max(expected_max, element);
        }
        const double EXPECTED_AVERAGE =
            expected_sum / static_cast<double>(reference.size());

        ASSERT_EQ(static_cast<int>(reference.size()), queue.size());
        EXPECT_NEAR(EXPECTED_AVERAGE, queue.average(), 1e-9);
        EXPECT_DOUBLE_EQ(expected_max, queue.max());
        EXPECT_DOUBLE_EQ(expected_min, queue.min());
    }
}

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, size) {
    utility::FixedSizeQueue<int> queue(100);
    EXPECT_EQ(100, queue.max_size());
    EXPECT_EQ(0, queue.size());
    for (int i = 0; i < 100; i++) {
        queue.push(i);
        EXPECT_EQ(i + 1, queue.size());
    }
    for (int i = 0; i < 10; i++) {
        queue.push(i);
        EXPECT_EQ(100, queue.size());
    }
}

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, max_size) {
    /// This test is covered by size().
}

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, min) {
    {
        utility::FixedSizeQueue<int> queue(10);

        double sum = 0.0;

        for (int i = 0; i < 100; i++) {
            queue.push(i);
            sum += i;
            if (i < 10) {
                EXPECT_EQ(0, queue.min());
                EXPECT_EQ(sum / (i + 1), queue.average());
            }
            EXPECT_EQ(i, queue.max());
        }
    }
    {
        utility::FixedSizeQueue<double> queue(110);

        double sum = 0.0;

        for (int i = 0; i < 100; i++) {
            queue.push(i * 1.0);
            sum += i * 1.0;
            if (i < 10) {
                EXPECT_EQ(0, queue.min());
                EXPECT_EQ(sum / (i + 1), queue.average());
            }
            EXPECT_EQ(i, queue.max());
        }
    }

    /// Ring-buffer wrap-around check for small linear-scan queue
    {
        utility::FixedSizeQueue<int> queue(10);
        for (int i = 0; i < 30; i++) {
            queue.push(i);
            const int EXPECTED_MIN = std::max(0, i - 9);
            EXPECT_EQ(EXPECTED_MIN, queue.min());
            EXPECT_EQ(i, queue.max());
        }
    }

    /// Boundary: max_size == 0 (push is a no-op)
    {
        utility::FixedSizeQueue<int> queue(0);
        queue.push(10);
        EXPECT_EQ(0, queue.size());
    }

    /// Boundary: max_size == 1 (wraps on every push)
    {
        utility::FixedSizeQueue<int> queue(1);
        queue.push(5);
        EXPECT_EQ(5, queue.min());
        EXPECT_EQ(5, queue.max());
        queue.push(2);
        EXPECT_EQ(2, queue.min());
        EXPECT_EQ(2, queue.max());
        EXPECT_EQ(1, queue.size());
    }

    /// Boundary: LINEAR_SCAN_THRESHOLD (256 vs 257 monotonic deque transition)
    for (const int CAPACITY : {256, 257}) {
        utility::FixedSizeQueue<int> queue(CAPACITY);
        for (int i = 0; i < CAPACITY + 50; i++) {
            queue.push(i);
            const int EXPECTED_MIN = std::max(0, i - CAPACITY + 1);
            EXPECT_EQ(EXPECTED_MIN, queue.min());
            EXPECT_EQ(i, queue.max());
        }
        /// Constant values in deque path
        for (int i = 0; i < CAPACITY; i++) {
            queue.push(42);
        }
        EXPECT_EQ(42, queue.min());
        EXPECT_EQ(42, queue.max());
        EXPECT_DOUBLE_EQ(42.0, queue.average());
    }
}

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, max) {
    /// This test is covered by min() and push().
}

/*****************************************************************************/
TEST_F(TestFixedSizeQueue, average) {
    /// This test is covered by min() and push().
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
