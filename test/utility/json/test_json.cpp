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
TEST(TestJSON, parse_json_object) {
    using JSONObject = utility::json::JSONObject;
    using JSONArray  = utility::json::JSONArray;

    /// Basic object
    {
        std::string str =
            "{\"key_0\":1,\"key_1\":3.14,\"key_2\":\"hoge "
            "hoge\",\"key_3\":{\"key_3_1\":null},\"key_4\":[1,2]}";

        auto object = utility::json::parse_json_object(str);

        EXPECT_EQ(1, object.get<int>("key_0"));
        EXPECT_DOUBLE_EQ(3.14, object.get<double>("key_1"));
        EXPECT_EQ("hoge hoge", object.get<std::string>("key_2"));
        EXPECT_EQ(nullptr, object.get<JSONObject>("key_3").get<std::nullptr_t>(
                               "key_3_1"));
        EXPECT_EQ(1, object.get<JSONArray>("key_4").get<int>(0));
        EXPECT_EQ(2, object.get<JSONArray>("key_4").get<int>(1));
    }

    /// Empty object
    {
        auto empty_object = utility::json::parse_json_object("{}");
        EXPECT_FALSE(empty_object.find("missing"));
        EXPECT_THROW(empty_object.get<int>("missing"), std::out_of_range);
    }

    /// Booleans, negative numbers, scientific notation, 64-bit integers,
    /// escapes, and whitespace/CRLF
    {
        const std::string JSON_TEXT =
            "{\r\n"
            "  \"flag_true\": true,\r\n"
            "  \"flag_false\": false,\r\n"
            "  \"negative_int\": -42,\r\n"
            "  \"large_int\": 5000000000,\r\n"
            "  \"scientific\": -3.5e-2,\r\n"
            "  \"escaped\": \"a\\\"b\\\\c\\nd\\te\"\r\n"
            "}";
        auto object = utility::json::parse_json_object(JSON_TEXT);
        EXPECT_TRUE(object.get<bool>("flag_true"));
        EXPECT_FALSE(object.get<bool>("flag_false"));
        EXPECT_EQ(-42, object.get<int>("negative_int"));
        EXPECT_EQ(5000000000LL, object.get<long long>("large_int"));
        EXPECT_NEAR(-0.035, object.get<double>("scientific"), 1e-12);
        EXPECT_EQ("a\"b\\c\nd\te", object.get<std::string>("escaped"));
    }

    /// UTF-8 BOM prefix is handled cleanly
    {
        const std::string BOM_JSON = "\xEF\xBB\xBF{\"a\": 42}";
        auto              parsed   = utility::json::parse_json_object(BOM_JSON);
        EXPECT_EQ(42, parsed.get<int>("a"));
    }
}

/*****************************************************************************/
TEST(TestJSON, parse_json_object_throws) {
    /// Excessive nesting depth throws std::runtime_error instead of overflowing
    {
        const int   EXCEED = utility::json::JSONParser::MAX_RECURSION_DEPTH + 1;
        std::string deep_object;
        deep_object.reserve(EXCEED * 6 + 1);
        for (int i = 0; i < EXCEED; i++) {
            deep_object += "{\"a\":";
        }
        deep_object += "1";
        for (int i = 0; i < EXCEED; i++) {
            deep_object += "}";
        }
        EXPECT_THROW(utility::json::parse_json_object(deep_object),
                     std::runtime_error);
    }

    /// Malformed JSON object throws std::runtime_error
    EXPECT_THROW(utility::json::parse_json_object(""), std::runtime_error);
    EXPECT_THROW(utility::json::parse_json_object("{"), std::runtime_error);
    EXPECT_THROW(utility::json::parse_json_object("{\"a\": ---}"),
                 std::runtime_error);
    EXPECT_THROW(utility::json::parse_json_object("{\"a\": 1.2.3}"),
                 std::runtime_error);
    EXPECT_THROW(utility::json::parse_json_object("{\"a\": 1-2}"),
                 std::runtime_error);
    EXPECT_THROW(utility::json::parse_json_object("{\"a\": \"unterminated}"),
                 std::runtime_error);
    EXPECT_THROW(utility::json::parse_json_object("{\"a\": tru}"),
                 std::runtime_error);
    EXPECT_THROW(utility::json::parse_json_object("{\"a\" 1}"),
                 std::runtime_error);
}

/*****************************************************************************/
TEST(TestJSON, parse_json_array) {
    using JSONObject = utility::json::JSONObject;
    using JSONArray  = utility::json::JSONArray;

    /// Basic array
    {
        std::string str =
            "[{\"key_0\":1},{\"key_1\":3.14},{\"key_2\":\"hoge "
            "hoge\"},{\"key_3\":null},{\"key_4\":[1,2]}]";

        auto array = utility::json::parse_json_array(str);

        EXPECT_EQ(1, array.get<JSONObject>(0).get<int>("key_0"));
        EXPECT_DOUBLE_EQ(3.14, array.get<JSONObject>(1).get<double>("key_1"));
        EXPECT_EQ("hoge hoge",
                  array.get<JSONObject>(2).get<std::string>("key_2"));
        EXPECT_EQ(nullptr,
                  array.get<JSONObject>(3).get<std::nullptr_t>("key_3"));
        EXPECT_EQ(1,
                  array.get<JSONObject>(4).get<JSONArray>("key_4").get<int>(0));
        EXPECT_EQ(2,
                  array.get<JSONObject>(4).get<JSONArray>("key_4").get<int>(1));
    }

    /// Empty array
    {
        auto empty_array = utility::json::parse_json_array("[]");
        EXPECT_EQ(0u, empty_array.body.size());
    }
}

/*****************************************************************************/
TEST(TestJSON, parse_json_array_throws) {
    /// Excessive nesting depth throws std::runtime_error instead of overflowing
    {
        const int   EXCEED = utility::json::JSONParser::MAX_RECURSION_DEPTH + 1;
        std::string deep_array(EXCEED, '[');
        deep_array += '1';
        deep_array.append(EXCEED, ']');
        EXPECT_THROW(utility::json::parse_json_array(deep_array),
                     std::runtime_error);
    }

    /// Malformed JSON array throws std::runtime_error
    EXPECT_THROW(utility::json::parse_json_array("["), std::runtime_error);
    EXPECT_THROW(utility::json::parse_json_array("[1, 2"), std::runtime_error);
}

/*****************************************************************************/
TEST(TestJSON, add_integer_item) {
    using JSONObject = utility::json::JSONObject;
    using JSONArray  = utility::json::JSONArray;
    JSONObject object;
    object.emplace_back("key", 0);

    EXPECT_EQ(0, object.get<int>("key"));
    EXPECT_EQ(0, std::any_cast<int>(object["key"]));

    ASSERT_THROW(object.get<double>("key"), std::runtime_error);
    ASSERT_THROW(object.get<std::string>("key"), std::runtime_error);
    ASSERT_THROW(object.get<JSONArray>("key"), std::runtime_error);
    ASSERT_THROW(object.get<JSONObject>("key"), std::runtime_error);
}

/*****************************************************************************/
TEST(TestJSON, add_double_item) {
    using JSONObject = utility::json::JSONObject;
    using JSONArray  = utility::json::JSONArray;
    JSONObject object;
    object.emplace_back("key", 3.14);

    EXPECT_DOUBLE_EQ(3.14, object.get<double>("key"));
    EXPECT_DOUBLE_EQ(3.14, std::any_cast<double>(object["key"]));

    ASSERT_THROW(object.get<int>("key"), std::runtime_error);
    ASSERT_THROW(object.get<std::string>("key"), std::runtime_error);
    ASSERT_THROW(object.get<JSONArray>("key"), std::runtime_error);
    ASSERT_THROW(object.get<JSONObject>("key"), std::runtime_error);
}

/*****************************************************************************/
TEST(TestJSON, add_string_item) {
    using JSONObject = utility::json::JSONObject;
    using JSONArray  = utility::json::JSONArray;
    JSONObject object;
    object.emplace_back("key", std::string("value"));

    EXPECT_EQ("value", object.get<std::string>("key"));
    EXPECT_EQ("value", std::any_cast<std::string>(object["key"]));

    ASSERT_THROW(object.get<int>("key"), std::runtime_error);
    ASSERT_THROW(object.get<double>("key"), std::runtime_error);
    ASSERT_THROW(object.get<JSONArray>("key"), std::runtime_error);
    ASSERT_THROW(object.get<JSONObject>("key"), std::runtime_error);
}

/*****************************************************************************/
TEST(TestJSON, add_json_object_item) {
    using JSONObject = utility::json::JSONObject;
    using JSONArray  = utility::json::JSONArray;
    JSONObject object;
    JSONObject sub;
    sub.emplace_back("sub_0", 0);
    sub.emplace_back("sub_1", 3.14);
    sub.emplace_back("sub_2", std::string("value"));
    object.emplace_back("key", sub);

    EXPECT_EQ(0, object.get<JSONObject>("key").get<int>("sub_0"));
    EXPECT_DOUBLE_EQ(3.14, object.get<JSONObject>("key").get<double>("sub_1"));
    EXPECT_EQ("value", object.get<JSONObject>("key").get<std::string>("sub_2"));

    ASSERT_THROW(object.get<int>("key"), std::runtime_error);
    ASSERT_THROW(object.get<double>("key"), std::runtime_error);
    ASSERT_THROW(object.get<std::string>("key"), std::runtime_error);
    ASSERT_THROW(object.get<JSONArray>("key"), std::runtime_error);
}

/*****************************************************************************/
TEST(TestJSON, add_json_array_item) {
    using JSONObject = utility::json::JSONObject;
    using JSONArray  = utility::json::JSONArray;
    JSONObject object;
    JSONArray  sub;
    sub.emplace_back(0);
    sub.emplace_back(3.14);
    sub.emplace_back(std::string("value"));
    object.emplace_back("key", sub);

    EXPECT_EQ(0, object.get<JSONArray>("key").get<int>(0));
    EXPECT_DOUBLE_EQ(3.14, object.get<JSONArray>("key").get<double>(1));
    EXPECT_EQ("value", object.get<JSONArray>("key").get<std::string>(2));

    ASSERT_THROW(object.get<int>("key"), std::runtime_error);
    ASSERT_THROW(object.get<double>("key"), std::runtime_error);
    ASSERT_THROW(object.get<std::string>("key"), std::runtime_error);
    ASSERT_THROW(object.get<JSONObject>("key"), std::runtime_error);
}

/*****************************************************************************/
TEST(TestJSON, find) {
    using JSONObject = utility::json::JSONObject;
    JSONObject object;
    object.emplace_back("key", 0);

    EXPECT_TRUE(object.find("key"));
    EXPECT_FALSE(object.find("key_key"));
}

/*****************************************************************************/
TEST(TestJSON, serialize_json_object) {
    using JSONObject = utility::json::JSONObject;
    using JSONArray  = utility::json::JSONArray;

    /// Round-trip serialization
    {
        JSONObject object;
        object.emplace_back("integer", 123);
        object.emplace_back("floating", 2.5);
        object.emplace_back("flag", true);
        object.emplace_back("text", std::string("hello"));
        JSONArray array;
        array.emplace_back(1);
        array.emplace_back(2);
        object.emplace_back("list", array);

        std::ostringstream output_stream;
        utility::json::serialize_json_object(output_stream, object, 0);
        const std::string SERIALIZED = output_stream.str();
        auto              parsed = utility::json::parse_json_object(SERIALIZED);
        EXPECT_EQ(123, parsed.get<int>("integer"));
        EXPECT_DOUBLE_EQ(2.5, parsed.get<double>("floating"));
        EXPECT_TRUE(parsed.get<bool>("flag"));
        EXPECT_EQ("hello", parsed.get<std::string>("text"));
        EXPECT_EQ(2u, parsed.get<JSONArray>("list").body.size());
    }

    /// Non-finite floating-point values serialize as null (RFC 8259)
    {
        JSONObject object;
        object.emplace_back("positive_infinity",
                            std::numeric_limits<double>::infinity());
        object.emplace_back("negative_infinity",
                            -std::numeric_limits<double>::infinity());
        object.emplace_back("not_a_number",
                            std::numeric_limits<double>::quiet_NaN());

        std::ostringstream output_stream;
        utility::json::serialize_json_object(output_stream, object, 0);
        const std::string SERIALIZED = output_stream.str();
        EXPECT_EQ(std::string::npos, SERIALIZED.find(": inf"));
        EXPECT_EQ(std::string::npos, SERIALIZED.find(": -inf"));
        EXPECT_EQ(std::string::npos, SERIALIZED.find(": nan"));

        auto parsed = utility::json::parse_json_object(SERIALIZED);
        EXPECT_TRUE(parsed.at("positive_infinity").type() ==
                    typeid(std::nullptr_t));
        EXPECT_TRUE(parsed.at("negative_infinity").type() ==
                    typeid(std::nullptr_t));
        EXPECT_TRUE(parsed.at("not_a_number").type() == typeid(std::nullptr_t));
    }

    /// Special characters in keys and string values are properly escaped
    {
        JSONObject        object;
        const std::string KEY = "bad\"key\\with\nnewline\tctrl";
        const std::string VALUE =
            std::string("quote\"slash\\bs\bff\fnl\ncr\rtab\tctrl") +
            static_cast<char>(0x01) + static_cast<char>(0x1f);
        object.emplace_back(KEY, VALUE);

        std::ostringstream output_stream;
        utility::json::serialize_json_object(output_stream, object, 0);
        const std::string SERIALIZED = output_stream.str();

        /// Must not contain raw unescaped control chars inside strings
        EXPECT_NE(std::string::npos, SERIALIZED.find("\\\""));
        EXPECT_NE(std::string::npos, SERIALIZED.find("\\\\"));
        EXPECT_NE(std::string::npos, SERIALIZED.find("\\u0001"));
        EXPECT_NE(std::string::npos, SERIALIZED.find("\\u001f"));

        /// Round-trip parse of standard escapes
        JSONObject        round_trip_object;
        const std::string ROUND_TRIP_KEY   = "k\"\\a\nb\tc";
        const std::string ROUND_TRIP_VALUE = "v\"\\a\bb\fc\nd\re\tf";
        round_trip_object.emplace_back(ROUND_TRIP_KEY, ROUND_TRIP_VALUE);
        std::ostringstream round_trip_stream;
        utility::json::serialize_json_object(round_trip_stream,
                                             round_trip_object, 0);
        auto parsed = utility::json::parse_json_object(round_trip_stream.str());
        EXPECT_EQ(ROUND_TRIP_VALUE, parsed.get<std::string>(ROUND_TRIP_KEY));
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
