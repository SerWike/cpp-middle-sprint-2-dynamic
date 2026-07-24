#pragma once

#include <charconv>
#include <cstdint>
#include <expected>
#include <format>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeinfo>
#include <vector>

#include "types.hpp"

namespace stdx::details {

/* ------------------------------------------------------------------------------------------------------------------ */

template <typename T>
concept IsInteger = std::is_same_v<std::remove_cv_t<T>, int8_t> || std::is_same_v<std::remove_cv_t<T>, std::int16_t> ||
                    std::is_same_v<std::remove_cv_t<T>, int32_t> || std::is_same_v<std::remove_cv_t<T>, int64_t>;

template <typename T>
concept IsString =
    std::is_same_v<std::remove_cv_t<T>, std::string> || std::is_same_v<std::remove_cv_t<T>, std::string_view>;

template <typename T>
concept IsNaturalInteger =
    std::is_same_v<std::remove_cv_t<T>, uint8_t> || std::is_same_v<std::remove_cv_t<T>, std::uint16_t> ||
    std::is_same_v<std::remove_cv_t<T>, uint32_t> || std::is_same_v<std::remove_cv_t<T>, uint64_t>;

template <typename T>
concept IsFloat = std::is_same_v<std::remove_cv_t<T>, float> || std::is_same_v<std::remove_cv_t<T>, double>;

/* ------------------------------------------------------------------------------------------------------------------ */

template <typename T>
std::expected<T, scan_error> parse_number(std::string_view number_str) noexcept {
    std::remove_cv_t<T> value{};

    auto [ptr, err] = std::from_chars(number_str.begin(), number_str.end(), value);
    if (err == std::errc())
        return value;
    else if (err == std::errc::invalid_argument)
        return std::unexpected(scan_error(std::format("Failed to convert {} to {}", number_str, typeid(T).name())));
    else if (err == std::errc::result_out_of_range)
        return std::unexpected(
            scan_error(std::format("In required type ({}) not enough space for {}", typeid(T).name(), number_str)));
    else
        return std::unexpected(scan_error("Invalid fail"));
}

// Функция для парсинга значения с учетом спецификатора формата
template <typename T>
std::expected<T, scan_error> parse_value_with_format(std::string_view input, std::string_view fmt) noexcept {
    if constexpr (IsInteger<T>) {
        if (fmt != "" && fmt != "%d")
            return std::unexpected(scan_error(std::format(
                "Specification from placeholder ({}) doesn't match required type: {}", fmt, typeid(T).name())));

        return parse_number<T>(input);
    } else if constexpr (IsString<T>) {
        if (fmt != "" && fmt != "%s")
            return std::unexpected(scan_error(std::format(
                "Specification from placeholder ({}) doesn't match required type: {}", fmt, typeid(T).name())));

        T value(input.begin(), input.end());
        return value;
    } else if constexpr (IsNaturalInteger<T>) {
        if (fmt != "" && fmt != "%u")
            return std::unexpected(scan_error(std::format(
                "Specification from placeholder ({}) doesn't match required type: {}", fmt, typeid(T).name())));

        return parse_number<T>(input);
    } else if constexpr (IsFloat<T>) {
        if (fmt != "" && fmt != "%f")
            return std::unexpected(scan_error(std::format(
                "Specification from placeholder ({}) doesn't match required type: {}", fmt, typeid(T).name())));

        return parse_number<T>(input);
    } else {
        return std::unexpected(scan_error("Not supported type"));
    }
}

/* ------------------------------------------------------------------------------------------------------------------ */

// Функция для проверки корректности входных данных и выделения из обеих строк интересующих данных для парсинга
static std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, scan_error>
parse_sources(std::string_view input, std::string_view format) noexcept {
    std::vector<std::string_view> format_parts;  // Части формата между {}
    std::vector<std::string_view> input_parts;
    size_t start = 0;
    while (true) {
        size_t open = format.find('{', start);
        if (open == std::string_view::npos) {
            break;
        }
        size_t close = format.find('}', open);
        if (close == std::string_view::npos) {
            break;
        }

        // Если между предыдущей } и текущей { есть текст,
        // проверяем его наличие во входной строке
        if (open > start) {
            std::string_view between = format.substr(start, open - start);
            auto pos = input.find(between);
            if (input.size() < between.size() || pos == std::string_view::npos) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            if (start != 0) {
                input_parts.emplace_back(input.substr(0, pos));
            }

            input = input.substr(pos + between.size());
        }

        // Сохраняем спецификатор формата (то, что между {})
        format_parts.push_back(format.substr(open + 1, close - open - 1));
        start = close + 1;
    }

    // Проверяем оставшийся текст после последней }
    if (start < format.size()) {
        std::string_view remaining_format = format.substr(start);
        auto pos = input.find(remaining_format);
        if (input.size() < remaining_format.size() || pos == std::string_view::npos) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }
        input_parts.emplace_back(input.substr(0, pos));
        input = input.substr(pos + remaining_format.size());
    } else {
        input_parts.emplace_back(input);
    }

    return std::pair{input_parts, format_parts};
}

}  // namespace stdx::details