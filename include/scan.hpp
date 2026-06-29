#pragma once

#include "parse.hpp"
#include "types.hpp"

#include <cstddef>
#include <expected>

namespace stdx {

template <typename... Ts>
std::expected<details::scan_result<Ts...>, details::scan_error> scan(std::string_view input, std::string_view format) {
    auto result_of_parse_source = details::parse_sources(input, format);
    if (!result_of_parse_source)
        return std::unexpected(result_of_parse_source.error());

    auto [values, formats] = result_of_parse_source.value();

    if (sizeof...(Ts) != formats.size())
        return std::unexpected(details::scan_error("Not matched template arguments and count of placeholders"));

    details::scan_result<Ts...> result;
    details::scan_error err{""};

    [&values, &formats, &err, &result]<std::size_t... I>(std::index_sequence<I...>) {
        auto scan_value = [&err, &result]<size_t J, typename T>(std::string_view value, std::string_view format) {
            if (err.empty()) {
                auto result_of_parse = details::parse_value_with_format<T>(value, format);
                if (result_of_parse)
                    result.template values<J>() = result_of_parse.value();
                else
                    err = std::move(result_of_parse.error());
            }
        };

        (scan_value.template operator()<I, Ts>(values[I], formats[I]), ...);
    }(std::index_sequence_for<Ts...>{});

    if (!err.empty())
        return std::unexpected(err);

    return result;
}

}  // namespace stdx
