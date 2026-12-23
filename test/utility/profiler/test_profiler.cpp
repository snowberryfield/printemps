/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

#include <chrono>
#include <fstream>
#include <thread>
#include "common/scoped_working_directory.h"

namespace {
using namespace printemps;
/*****************************************************************************/
class TestProfiler : public ::testing::Test {
   protected:
    utility::profiler::Profiler profiler;

    virtual void SetUp(void) {
        utility::profiler::set_active_profiler(&profiler);
    }
    virtual void TearDown(void) {
        utility::profiler::set_active_profiler(nullptr);
    }
};

/*****************************************************************************/
TEST_F(TestProfiler, to_json_and_print_report) {
    PROFILE("outer") {
        PROFILE("inner") {
            // ...
        }
    }

    const auto JSON_OBJECT = profiler.to_json();
    EXPECT_FALSE(JSON_OBJECT.body.empty());

    // Verify print_report outputs table when enabled and nothing when disabled
    testing::internal::CaptureStdout();
    profiler.print_report(false);
    EXPECT_TRUE(testing::internal::GetCapturedStdout().empty());

    testing::internal::CaptureStdout();
    profiler.print_report(true);
    const std::string REPORT_OUTPUT = testing::internal::GetCapturedStdout();
    EXPECT_NE(std::string::npos, REPORT_OUTPUT.find("outer"));
    EXPECT_NE(std::string::npos, REPORT_OUTPUT.find("inner"));

    // Verify write_json writes valid output
    {
        test_utility::ScopedWorkingDirectory working_directory;
        const std::string                    JSON_PATH =
            working_directory.path("profile_output.json");
        profiler.write_json(JSON_PATH);
        std::ifstream input_stream(JSON_PATH);
        ASSERT_TRUE(input_stream.is_open());
        std::string content((std::istreambuf_iterator<char>(input_stream)),
                            std::istreambuf_iterator<char>());
        EXPECT_NE(std::string::npos, content.find("outer"));
    }

    // Verify reset zeroes recorded counts and durations
    ASSERT_FALSE(profiler.root()->children.empty());
    EXPECT_EQ(1LL, profiler.root()->children.front()->count);
    profiler.reset();
    EXPECT_EQ(0LL, profiler.root()->children.front()->count);
    EXPECT_DOUBLE_EQ(0.0, profiler.root()->children.front()->total_time);
}

/*****************************************************************************/
TEST_F(TestProfiler, create_report_table_truncation_and_width) {
    PROFILE("level_0") {
        PROFILE("level_1") {
            PROFILE("extremely_long_block_name_that_definitely_exceeds_width") {
                // ...
            }
        }
    }

    const std::string  TABLE = profiler.create_report_table();
    std::istringstream input_stream(TABLE);
    std::string        line;
    bool               found_trimmed = false;
    bool               found_indent  = false;
    bool               found_other   = false;

    while (std::getline(input_stream, line)) {
        EXPECT_EQ(80u, line.size()) << "Unexpected line length: " << line;
        if (line[0] != '-') {
            EXPECT_EQ('|', line[46]) << line;
            EXPECT_EQ('|', line[58]) << line;
            EXPECT_EQ('|', line[70]) << line;
        }
        if (line.find("  level_1 ") == 0) {
            found_indent = true;
        }
        if (line.find("   extremely_long_block_name_that_definite... |") == 0) {
            found_trimmed = true;
        }
        if (line.find("   (other)") == 0) {
            found_other = true;
        }
    }

    EXPECT_TRUE(found_indent);
    EXPECT_TRUE(found_trimmed);
    EXPECT_TRUE(found_other);
}

/*****************************************************************************/
TEST_F(TestProfiler, basic_scope) {
    PROFILE("block_1") {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    auto* root = profiler.root();
    ASSERT_EQ(root->children.size(), 1u);
    EXPECT_EQ(root->children[0]->name, "block_1");
    EXPECT_EQ(root->children[0]->count, 1);
    EXPECT_GT(root->children[0]->total_time, 0.003);
}

/*****************************************************************************/
TEST_F(TestProfiler, nested_hierarchy_and_other_time) {
    PROFILE("parent") {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        PROFILE("child_1") {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        PROFILE("child_2") {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    auto* root = profiler.root();
    ASSERT_EQ(root->children.size(), 1u);

    auto* parent = root->children[0];
    EXPECT_EQ(parent->name, "parent");
    EXPECT_EQ(parent->count, 1);
    ASSERT_EQ(parent->children.size(), 2u);

    auto* child_1 = parent->children[0];
    EXPECT_EQ(child_1->name, "child_1");
    EXPECT_EQ(child_1->count, 1);
    EXPECT_GT(child_1->total_time, 0.003);

    auto* child_2 = parent->children[1];
    EXPECT_EQ(child_2->name, "child_2");
    EXPECT_EQ(child_2->count, 1);
    EXPECT_GT(child_2->total_time, 0.003);

    // other_time should be parent's total_time - (child_1 + child_2)
    const double OTHER = parent->other_time();
    EXPECT_GT(OTHER, 0.005);
    EXPECT_NEAR(parent->total_time,
                child_1->total_time + child_2->total_time + OTHER, 1e-6);
}

/*****************************************************************************/
TEST_F(TestProfiler, same_label_different_parent) {
    PROFILE("section_A") {
        PROFILE("common_block") {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }

    PROFILE("section_B") {
        PROFILE("common_block") {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }

    auto* root = profiler.root();
    ASSERT_EQ(root->children.size(), 2u);

    auto* sec_A = root->children[0];
    auto* sec_B = root->children[1];
    EXPECT_EQ(sec_A->name, "section_A");
    EXPECT_EQ(sec_B->name, "section_B");

    ASSERT_EQ(sec_A->children.size(), 1u);
    ASSERT_EQ(sec_B->children.size(), 1u);

    EXPECT_EQ(sec_A->children[0]->name, "common_block");
    EXPECT_EQ(sec_B->children[0]->name, "common_block");
    EXPECT_NE(sec_A->children[0], sec_B->children[0]);  // Different nodes!
}

/*****************************************************************************/
TEST_F(TestProfiler, loop_accumulation) {
    for (int i = 0; i < 10; i++) {
        PROFILE("loop_block") {
            // fast loop
        }
    }

    auto* root = profiler.root();
    ASSERT_EQ(root->children.size(), 1u);
    EXPECT_EQ(root->children[0]->name, "loop_block");
    EXPECT_EQ(root->children[0]->count, 10);
}

/*****************************************************************************/
TEST_F(TestProfiler, disabled_profiler) {
    profiler.set_enabled(false);

    PROFILE("should_not_record") {
        // ...
    }

    auto* root = profiler.root();
    EXPECT_TRUE(root->children.empty());
}

/*****************************************************************************/
TEST_F(TestProfiler, solver_integration) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, -100, 100);
    auto&          g = model.create_constraints("g", 2);

    g(0) = 66 * x(0) + 14 * x(1) >= 1430;
    g(1) = -82 * x(0) + 28 * x(1) >= 1306;
    model.minimize(x(0) + 10 * x(1));

    x(0) = 18;
    x(1) = 50;

    option::Option option;
    option.output.verbose = option::verbose::Off;

    solver::IPSolver solver(&model, option);

    utility::profiler::Profiler local_profiler;
    utility::profiler::set_active_profiler(&local_profiler);

    auto result = solver.solve();

    utility::profiler::set_active_profiler(nullptr);

    // Verify profiler captured the hierarchy
    auto* root = local_profiler.root();
    EXPECT_FALSE(root->children.empty());

    // Expect top-level "preprocess" and "tabu_search"
    bool found_tabu_search = false;
    for (const auto* child : root->children) {
        if (child->name == "tabu_search") {
            found_tabu_search = true;
            // Tabu search should have sub-phases: preprocess, iterations, etc.
            EXPECT_FALSE(child->children.empty());
        }
    }
    EXPECT_TRUE(found_tabu_search);

    // Verify create_report_table generates non-empty formatted output
    std::string table = local_profiler.create_report_table();
    EXPECT_FALSE(table.empty());
    EXPECT_NE(table.find("Section"), std::string::npos);
    EXPECT_NE(table.find("Total"), std::string::npos);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
