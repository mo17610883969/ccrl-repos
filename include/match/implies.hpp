#pragma once

#include <match/concepts.hpp>

#include <type_traits>
#include <utility>

namespace match {
struct always_t;
struct never_t;

constexpr inline class implies_t {
    template <matcher X, matcher Y>
    [[nodiscard]] friend constexpr auto tag_invoke(implies_t, X const &,
                                                   Y const &) -> bool {
        if constexpr (std::is_same_v<Y, always_t>) {
            return true; // X => true
        } else if constexpr (std::is_same_v<X, never_t>) {
            return true; // false => X
        } else {
            return std::is_same_v<X, Y>;
        }
    }

  public:
    template <typename... Ts>
    constexpr auto operator()(Ts &&...ts) const
        noexcept(noexcept(tag_invoke(std::declval<implies_t>(),
                                     std::forward<Ts>(ts)...)))
            -> decltype(tag_invoke(*this, std::forward<Ts>(ts)...)) {
        return tag_invoke(*this, std::forward<Ts>(ts)...);
    }
} implies{};
} // namespace match
