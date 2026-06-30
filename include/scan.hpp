#pragma once

#include "parse.hpp"
#include "types.hpp"

#include <cstddef>
#include <expected>
#include <tuple>

namespace stdx {

template <typename... Ts>
std::expected<details::scan_result<Ts...>, details::scan_error> scan(std::string_view input,
                                                                     std::string_view format) noexcept {
    auto result_of_parse_source = details::parse_sources(input, format);
    if (!result_of_parse_source)
        return std::unexpected(result_of_parse_source.error());

    auto [values, formats] = result_of_parse_source.value();

    if (sizeof...(Ts) != formats.size())
        return std::unexpected(details::scan_error("Not matched template arguments and count of placeholders"));

    details::scan_error err{""};
    std::tuple<Ts...> tmp = [&values, &formats, &err]<std::size_t... I>(std::index_sequence<I...>) {
        auto scan_value = [&err]<size_t J, typename T>(std::string_view value, std::string_view format) -> T {
            if (err.empty()) {
                auto result_of_parse = details::parse_value_with_format<T>(value, format);
                if (result_of_parse)
                    return result_of_parse.value();
                else
                    err = std::move(result_of_parse.error());
            }
            return T{};
        };

        return std::tuple<Ts...>((scan_value.template operator()<I, Ts>(values[I], formats[I]))...);
    }(std::index_sequence_for<Ts...>{});

    if (!err.empty())
        return std::unexpected(err);

    return details::scan_result<Ts...>(tmp);
}

}  // namespace stdx
