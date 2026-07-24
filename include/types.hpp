#pragma once

#include <cstddef>
#include <string>
#include <tuple>

namespace stdx::details {

// Класс для хранения ошибки неуспешного сканирования
struct scan_error {
    std::string message_;

    const bool empty() const noexcept { return this->message_.empty(); }
};

// Шаблонный класс для хранения результатов успешного сканирования
template <typename... Ts>
struct scan_result {

    scan_result(const std::tuple<Ts...> &other) : data_(other) {}

    template <size_t I>
    decltype(auto) values() {
        return std::get<I>(this->data_);
    }

    const size_t size() const noexcept { return std::tuple_size_v<decltype(this->data_)>; }

private:
    std::tuple<Ts...> data_;
};

}  // namespace stdx::details
