#include <gtest/gtest.h>

#include "scan.hpp"

#include "parse.hpp"

/* ------------------------------------------------------------------------------------------------------------------ */

TEST(ParseValueWithformatTest, ValidType) {
    std::string input = "42", format = "%u";

    auto result = stdx::details::parse_value_with_format<uint8_t>(input, format);

    ASSERT_TRUE(result) << result.error().message_;

    ASSERT_TRUE((std::is_same<uint8_t &, decltype(result.value())>::value));

    ASSERT_EQ(42, *result);
}

TEST(ParseValueWithformatTest, InvalidType) {
    std::string input = "42", format = "%s";

    auto result = stdx::details::parse_value_with_format<int8_t>(input, format);

    ASSERT_FALSE(result);

    ASSERT_TRUE(result.error().message_.contains("doesn't match required type:"));
}

TEST(ParseValueWithformatTest, NotSupportedType) {
    std::string input = "42", format = "%d";

    auto result = stdx::details::parse_value_with_format<char>(input, format);

    ASSERT_FALSE(result);

    ASSERT_EQ("Not supported type", result.error().message_);
}

TEST(ParseValueWithformatTest, PtrType) {
    std::string input = "42", format = "%d";

    auto result = stdx::details::parse_value_with_format<int8_t *>(input, format);

    ASSERT_FALSE(result);

    ASSERT_EQ("Not supported type", result.error().message_);
}

TEST(ParseValueWithformatTest, ConstType) {
    std::string input = "42.5", format = "%f";

    auto result = stdx::details::parse_value_with_format<const float>(input, format);

    ASSERT_TRUE(result) << result.error().message_;

    ASSERT_TRUE((std::is_same<const float &, decltype(result.value())>::value));

    ASSERT_FLOAT_EQ(42.5, *result);
}

/* ------------------------------------------------------------------------------------------------------------------ */

TEST(ParseNumberTest, NegativeArgument) {
    std::string input = "-42", format = "%d";

    auto result = stdx::details::parse_value_with_format<int32_t>(input, format);

    ASSERT_TRUE(result) << result.error().message_;

    ASSERT_TRUE((std::is_same<int32_t &, decltype(result.value())>::value));

    ASSERT_EQ(-42, *result);
}

TEST(ParseNumberTest, InvalidArgument) {
    std::string input = "string", format = "%d";

    auto result = stdx::details::parse_value_with_format<int64_t>(input, format);

    ASSERT_FALSE(result);

    ASSERT_TRUE(result.error().message_.contains("Failed to convert"));
}

TEST(ParseNumberTest, MoreThenMax) {
    std::string input = "70000", format = "%d";

    auto result = stdx::details::parse_value_with_format<int8_t>(input, format);

    ASSERT_FALSE(result);

    ASSERT_TRUE(result.error().message_.contains("not enough space for"));
}

TEST(ParseNumberTest, LessThenMin) {
    std::string input = "-40000", format = "%d";

    auto result = stdx::details::parse_value_with_format<int8_t>(input, format);

    ASSERT_FALSE(result);

    ASSERT_TRUE(result.error().message_.contains("not enough space for"));
}

/* ------------------------------------------------------------------------------------------------------------------ */

TEST(ParseSourceTest, ValidPlaceholders) {
    std::string input = "I want to sum 42 and 3.14 numbers.", format = "I want to sum {} and {%f} numbers.";

    auto result = stdx::details::parse_sources(input, format);

    ASSERT_TRUE(result) << result.error().message_;

    ASSERT_EQ(result->first.size(), result->second.size());
    ASSERT_EQ(2, result->first.size());

    ASSERT_EQ(std::vector<std::string_view>({"42", "3.14"}), result->first);
    ASSERT_EQ(std::vector<std::string_view>({"", "%f"}), result->second);
}

TEST(ParseSourceTest, NotComparedInputAndFormat) {
    std::string input = "I am 10 age", format = "I am not {%d} age";

    auto result = stdx::details::parse_sources(input, format);

    ASSERT_FALSE(result);
}

TEST(ParseSourceTest, PlaceholderFirst) {
    std::string input = "VALUE something", format = "{} something";

    auto result = stdx::details::parse_sources(input, format);

    ASSERT_TRUE(result) << result.error().message_;

    ASSERT_EQ(result->first.size(), result->second.size());
    ASSERT_EQ(1, result->first.size());

    ASSERT_EQ(std::vector<std::string_view>{"VALUE"}, result->first);
    ASSERT_EQ(std::vector<std::string_view>{""}, result->second);
}

TEST(ParseSourceTest, PlaceholderLast) {
    std::string input = "something VALUE", format = "something {}";

    auto result = stdx::details::parse_sources(input, format);

    ASSERT_TRUE(result) << result.error().message_;

    ASSERT_EQ(result->first.size(), result->second.size());
    ASSERT_EQ(1, result->first.size());

    ASSERT_EQ(std::vector<std::string_view>{"VALUE"}, result->first);
    ASSERT_EQ(std::vector<std::string_view>{""}, result->second);
}

/* ------------------------------------------------------------------------------------------------------------------ */

TEST(ScanTest, ValidInputAndFormat) {
    std::string input = "I want to sum 42 and 3.14 numbers.", format = "I want to sum {} and {%f} numbers.";

    auto result = stdx::scan<int8_t, float>(input, format);

    ASSERT_TRUE(result) << result.error().message_;

    ASSERT_EQ(2, result->size());

    ASSERT_TRUE((std::is_same<int8_t &, decltype(result->values<0>())>::value));
    ASSERT_EQ(42, result->values<0>());

    ASSERT_TRUE((std::is_same<float &, decltype(result->values<1>())>::value));
    ASSERT_FLOAT_EQ(3.14, result->values<1>());
}

TEST(ScanTest, ValidConstInputAndFormat) {
    std::string input = "I want to sum 42 and 3.14 numbers.", format = "I want to sum {} and {%f} numbers.";

    auto result = stdx::scan<const int8_t, const float>(input, format);

    ASSERT_TRUE(result) << result.error().message_;

    ASSERT_EQ(2, result->size());

    ASSERT_TRUE((std::is_same<const int8_t &, decltype(result->values<0>())>::value));
    ASSERT_EQ(42, result->values<0>());

    ASSERT_TRUE((std::is_same<const float &, decltype(result->values<1>())>::value));
    ASSERT_FLOAT_EQ(3.14, result->values<1>());
}

TEST(ScanTest, EmptyInputType) {
    std::string input = "I want to sum 42 and 3.14 numbers.", format = "I want to sum 42 and 3.14 numbers.";

    auto result = stdx::scan<>(input, format);

    ASSERT_TRUE(result) << result.error().message_;

    ASSERT_EQ(0, result->size());
}

TEST(ScanTest, NotMatchedTypesAndFormats) {
    std::string input = "I want to sum 42 and 3.14 numbers.", format = "I want to {%s} {} and {%f} numbers.";

    auto result = stdx::scan<int8_t, float>(input, format);

    ASSERT_FALSE(result);

    ASSERT_EQ("Not matched template arguments and count of placeholders", result.error().message_);
}

TEST(ScanTest, InvalidType) {
    std::string input = "I want to sum 42 and 3.14 numbers.", format = "I want to sum {} and {%f} numbers.";

    auto result = stdx::scan<int8_t, char>(input, format);

    ASSERT_FALSE(result);

    ASSERT_EQ("Not supported type", result.error().message_);
}