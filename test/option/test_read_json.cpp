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
TEST(TestReadJSON, read_json_int_or_double) {
    using namespace printemps;
    {
        utility::json::JSONObject object;
        std::string               key       = "int";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 1);

        double parameter = 0.0;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_DOUBLE_EQ(1.0, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_DOUBLE_EQ(1.0, parameter);
    }
    {
        utility::json::JSONObject object;

        std::string key       = "double";
        std::string wrong_key = "wrong";

        object.emplace_back(key, 2.0);

        double parameter = 0.0;
        option::read_json(&parameter, key, object);
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_DOUBLE_EQ(2.0, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_DOUBLE_EQ(2.0, parameter);
    }
}

/*****************************************************************************/
TEST(TestReadJSON, read_json_int64) {
    using namespace printemps;
    const std::string KEY       = "int64_value";
    const std::string WRONG_KEY = "wrong";

    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, 42);
        int64_t parameter = 0;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(42, parameter);
        EXPECT_FALSE(option::read_json(&parameter, WRONG_KEY, object));
        EXPECT_EQ(42, parameter);
    }
    {
        utility::json::JSONObject object;
        const int64_t             LARGE_VALUE = 5000000000LL;
        object.emplace_back(KEY, LARGE_VALUE);
        int64_t parameter = 0;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(LARGE_VALUE, parameter);
    }
    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, 20000000.0);
        int64_t parameter = 0;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(20000000LL, parameter);
    }
}

/*****************************************************************************/
TEST(TestReadJSON, read_json_int_chain_move_reduce_mode) {
    using namespace printemps;
    {
        utility::json::JSONObject object;
        std::string               key       = "chain_move_reduce_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 0);  // OverlapRate

        option::chain_move_reduce_mode::ChainMoveReduceMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::chain_move_reduce_mode::OverlapRate, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::chain_move_reduce_mode::OverlapRate, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "chain_move_reduce_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 1);  // Shuffle

        option::chain_move_reduce_mode::ChainMoveReduceMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::chain_move_reduce_mode::Shuffle, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::chain_move_reduce_mode::Shuffle, parameter);
    }

    // Invalid enum string throws std::runtime_error
    {
        utility::json::JSONObject object;
        object.emplace_back("chain_move_reduce_mode",
                            std::string("InvalidMode"));
        option::chain_move_reduce_mode::ChainMoveReduceMode parameter;
        EXPECT_THROW(
            option::read_json(&parameter, "chain_move_reduce_mode", object),
            std::runtime_error);
    }

    // ConstrainedValue overload
    {
        utility::json::JSONObject object;
        object.emplace_back("limit", 42);
        option::TabuSearchOption tabu_option;
        EXPECT_TRUE(option::read_json(&tabu_option.inner_iteration_max, "limit",
                                      object));
        EXPECT_EQ(42, tabu_option.inner_iteration_max.value());
        EXPECT_FALSE(option::read_json(&tabu_option.inner_iteration_max,
                                       "missing", object));
    }

    // Vector of enum overload
    {
        utility::json::JSONObject object;
        utility::json::JSONArray  array;
        array.emplace_back(std::string("PDLP"));
        array.emplace_back(std::string("TabuSearch"));
        object.emplace_back("algorithm_sequence", array);

        std::vector<option::algorithm_type::AlgorithmType> sequence;
        EXPECT_TRUE(option::read_json(&sequence, "algorithm_sequence", object));
        ASSERT_EQ(2U, sequence.size());
        EXPECT_EQ(option::algorithm_type::AlgorithmType::PDLP, sequence[0]);
        EXPECT_EQ(option::algorithm_type::AlgorithmType::TabuSearch,
                  sequence[1]);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "chain_move_reduce_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("OverlapRate"));

        option::chain_move_reduce_mode::ChainMoveReduceMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::chain_move_reduce_mode::OverlapRate, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::chain_move_reduce_mode::OverlapRate, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "chain_move_reduce_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Shuffle"));

        option::chain_move_reduce_mode::ChainMoveReduceMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::chain_move_reduce_mode::Shuffle, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::chain_move_reduce_mode::Shuffle, parameter);
    }

    // Invalid enum string throws std::runtime_error
    {
        utility::json::JSONObject object;
        object.emplace_back("chain_move_reduce_mode",
                            std::string("InvalidMode"));
        option::chain_move_reduce_mode::ChainMoveReduceMode parameter;
        EXPECT_THROW(
            option::read_json(&parameter, "chain_move_reduce_mode", object),
            std::runtime_error);
    }

    // ConstrainedValue overload
    {
        utility::json::JSONObject object;
        object.emplace_back("limit", 42);
        option::TabuSearchOption tabu_option;
        EXPECT_TRUE(option::read_json(&tabu_option.inner_iteration_max, "limit",
                                      object));
        EXPECT_EQ(42, tabu_option.inner_iteration_max.value());
        EXPECT_FALSE(option::read_json(&tabu_option.inner_iteration_max,
                                       "missing", object));
    }

    // Vector of enum overload
    {
        utility::json::JSONObject object;
        utility::json::JSONArray  array;
        array.emplace_back(std::string("PDLP"));
        array.emplace_back(std::string("TabuSearch"));
        object.emplace_back("algorithm_sequence", array);

        std::vector<option::algorithm_type::AlgorithmType> sequence;
        EXPECT_TRUE(option::read_json(&sequence, "algorithm_sequence", object));
        ASSERT_EQ(2U, sequence.size());
        EXPECT_EQ(option::algorithm_type::AlgorithmType::PDLP, sequence[0]);
        EXPECT_EQ(option::algorithm_type::AlgorithmType::TabuSearch,
                  sequence[1]);
    }
}

/*****************************************************************************/
TEST(TestReadJSON, read_json_int_selection_mode) {
    using namespace printemps;
    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 0);  // Off

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Off, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Off, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 1);  // Defined

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Defined, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Defined, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 2);  // Smaller

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Smaller, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Smaller, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 3);  // Larger

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Larger, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Larger, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 4);  // Independent

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Independent, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Independent, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 5);  // UserDefined

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::UserDefined, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::UserDefined, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Off"));

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Off, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Off, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Defined"));

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Defined, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Defined, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Smaller"));

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Smaller, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Smaller, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Larger"));

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Larger, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Larger, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Independent"));

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::Independent, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::Independent, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "selection_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("UserDefined"));

        option::selection_mode::SelectionMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::selection_mode::UserDefined, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::selection_mode::UserDefined, parameter);
    }
}

/*****************************************************************************/
TEST(TestReadJSON, read_json_improvability_screening_mode) {
    using namespace printemps;
    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 0);  // Off

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Off, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Off, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 1);  // Soft

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Soft, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Soft, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 2);  // Aggressive

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Aggressive, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Aggressive, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 3);  // Intensive

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Intensive, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Intensive, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 4);  // Automatic

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Automatic, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Automatic, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Off"));

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Off, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Off, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Soft"));

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Soft, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Soft, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Aggressive"));

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Aggressive, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Aggressive, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Intensive"));

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Intensive, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Intensive, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "improvability_screening_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Automatic"));

        option::improvability_screening_mode::ImprovabilityScreeningMode
            parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::improvability_screening_mode::Automatic, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::improvability_screening_mode::Automatic, parameter);
    }
}

/*****************************************************************************/
TEST(TestReadJSON, read_json_verbose) {
    using namespace printemps;
    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 0);  // Off

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Off, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Off, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 1);  // Warning

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Warning, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Warning, parameter);
    }
    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 2);  // Minimal

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Minimal, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Minimal, parameter);
    }
    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 3);  // Outer

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Outer, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Outer, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 4);  // Inner

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Inner, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Inner, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 5);  // Full

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Full, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Full, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 6);  // Debug

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Debug, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Debug, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Off"));

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Off, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Off, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Warning"));

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Warning, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Warning, parameter);
    }
    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Minimal"));

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Minimal, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Minimal, parameter);
    }
    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Outer"));

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Outer, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Outer, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Full"));

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Full, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Full, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "verbose";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Debug"));  // Debug

        option::verbose::Verbose parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::verbose::Debug, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::verbose::Debug, parameter);
    }
}

/*****************************************************************************/
TEST(TestReadJSON, read_json_int_tabu_mode) {
    using namespace printemps;
    {
        utility::json::JSONObject object;
        std::string               key       = "tabu_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 0);  // All

        option::tabu_mode::TabuMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::tabu_mode::All, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::tabu_mode::All, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "tabu_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 1);  // Any

        option::tabu_mode::TabuMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::tabu_mode::Any, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::tabu_mode::Any, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "tabu_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("All"));

        option::tabu_mode::TabuMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::tabu_mode::All, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::tabu_mode::All, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "tabu_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Any"));

        option::tabu_mode::TabuMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::tabu_mode::Any, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::tabu_mode::Any, parameter);
    }
}

/*****************************************************************************/
TEST(TestReadJSON, read_json_int_cdcl_restart_mode) {
    using namespace printemps;
    {
        utility::json::JSONObject object;
        std::string               key       = "restart_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 0);  // Geometric

        option::cdcl_restart_mode::CDCLRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Geometric, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Geometric, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "restart_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 1);  // Luby

        option::cdcl_restart_mode::CDCLRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Luby, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Luby, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "restart_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, 2);  // Adaptive

        option::cdcl_restart_mode::CDCLRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Adaptive, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Adaptive, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "restart_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Geometric"));

        option::cdcl_restart_mode::CDCLRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Geometric, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Geometric, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "restart_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Luby"));

        option::cdcl_restart_mode::CDCLRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Luby, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Luby, parameter);
    }

    {
        utility::json::JSONObject object;
        std::string               key       = "restart_mode";
        std::string               wrong_key = "wrong";

        object.emplace_back(key, std::string("Adaptive"));

        option::cdcl_restart_mode::CDCLRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Adaptive, parameter);

        EXPECT_FALSE(option::read_json(&parameter, wrong_key, object));
        EXPECT_EQ(option::cdcl_restart_mode::Adaptive, parameter);
    }
}

/*****************************************************************************/
TEST(TestReadJSON, read_json_tabu_search_restart_mode) {
    using namespace printemps;
    const std::string KEY       = "restart_mode";
    const std::string WRONG_KEY = "wrong";

    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, 0);
        option::tabu_search_restart_mode::TabuSearchRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(option::tabu_search_restart_mode::Simple, parameter);
        EXPECT_FALSE(option::read_json(&parameter, WRONG_KEY, object));
    }
    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, 1);
        option::tabu_search_restart_mode::TabuSearchRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(option::tabu_search_restart_mode::Smart, parameter);
    }
    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, std::string("Simple"));
        option::tabu_search_restart_mode::TabuSearchRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(option::tabu_search_restart_mode::Simple, parameter);
    }
    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, std::string("Smart"));
        option::tabu_search_restart_mode::TabuSearchRestartMode parameter;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(option::tabu_search_restart_mode::Smart, parameter);
    }
}

/*****************************************************************************/
TEST(TestReadJSON, read_json_pdlp_target) {
    using namespace printemps;
    const std::string KEY       = "target";
    const std::string WRONG_KEY = "wrong";

    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, 0);
        option::pdlp_target::PDLPTarget parameter;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(option::pdlp_target::Binary, parameter);
        EXPECT_FALSE(option::read_json(&parameter, WRONG_KEY, object));
        EXPECT_EQ(option::pdlp_target::Binary, parameter);
    }
    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, 1);
        option::pdlp_target::PDLPTarget parameter;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(option::pdlp_target::All, parameter);
    }
    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, std::string("Binary"));
        option::pdlp_target::PDLPTarget parameter;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(option::pdlp_target::Binary, parameter);
    }
    {
        utility::json::JSONObject object;
        object.emplace_back(KEY, std::string("All"));
        option::pdlp_target::PDLPTarget parameter;
        EXPECT_TRUE(option::read_json(&parameter, KEY, object));
        EXPECT_EQ(option::pdlp_target::All, parameter);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
