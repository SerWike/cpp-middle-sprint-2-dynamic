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

    template <size_t I>
    auto &values() {
        return std::get<I>(this->data_);
    }

private:
    std::tuple<Ts...> data_;
};

}  // namespace stdx::details
