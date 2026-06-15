#pragma once

#include <match/concepts.hpp>

#include <type_traits>
#include <utility>

namespace match {
// Identity elements of the matcher algebra, forward-declared so that the
// default `implies` below can recognise them directly. `never` is the identity
// of `or` and `always` is the identity of `and`; encoding their implications
// here (rather than via separate greedy overloads) keeps the simplifier's
// identity-element handling unambiguous and shared by both or_t and and_t.
struct always_t;
struct never_t;

constexpr inline class implies_t {
    template <matcher X, matcher Y>
    [[nodiscard]] friend constexpr auto tag_invoke(implies_t, X const &,
                                                   Y const &) -> bool {
        // false (never) implies anything; anything implies true (always).
        if constexpr (std::is_same_v<X, never_t> or
                      std::is_same_v<Y, always_t>) {
            return true;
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
