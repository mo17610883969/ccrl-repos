#pragma once

#include <match/concepts.hpp>
#include <match/implies.hpp>
#include <match/negate.hpp>

#include <stdx/ct_string.hpp>

// NOTE: the identity-element implications (`never` implies anything; anything
// implies `always`) live in the default `implies` implementation in
// implies.hpp, so they are handled there rather than via overloads here.

namespace match {
struct always_t {
    using is_matcher = void;

    [[nodiscard]] constexpr auto operator()(auto const &) const -> bool {
        return true;
    }
    [[nodiscard]] constexpr static auto describe() {
        using namespace stdx::literals;
        return "true"_ctst;
    }
    [[nodiscard]] constexpr static auto describe_match(auto const &) {
        return describe();
    }
};

struct never_t {
    using is_matcher = void;

    [[nodiscard]] constexpr auto operator()(auto const &) const -> bool {
        return false;
    }
    [[nodiscard]] constexpr static auto describe() {
        using namespace stdx::literals;
        return "false"_ctst;
    }
    [[nodiscard]] constexpr static auto describe_match(auto const &) {
        return describe();
    }

  private:
    [[nodiscard]] friend constexpr auto tag_invoke(negate_t, never_t)
        -> always_t {
        return {};
    }
};

[[nodiscard]] constexpr auto tag_invoke(negate_t, always_t) -> never_t {
    return {};
}

constexpr always_t always{};
constexpr never_t never{};
} // namespace match
