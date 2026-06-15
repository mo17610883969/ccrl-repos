#include "test_matcher.hpp"

#include <match/ops.hpp>

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <type_traits>

using namespace match;

// Verify that implies works correctly between always_t/never_t and custom
// matchers (rel_matcher has its own implies overloads).

TEST_CASE("implies: custom matcher => always", "[match simplify identity]") {
    STATIC_REQUIRE(implies(rel_matcher<std::less<>, 5>{}, always));
}

TEST_CASE("implies: never => custom matcher", "[match simplify identity]") {
    STATIC_REQUIRE(implies(never, rel_matcher<std::less<>, 5>{}));
}

TEST_CASE("implies: always does not imply custom matcher",
          "[match simplify identity]") {
    STATIC_REQUIRE(not implies(always, rel_matcher<std::less<>, 5>{}));
}

TEST_CASE("implies: custom matcher does not imply never",
          "[match simplify identity]") {
    STATIC_REQUIRE(not implies(rel_matcher<std::less<>, 5>{}, never));
}

// Verify that all() with rel_matcher produces a type free of always_t.

TEST_CASE("all() with single rel_matcher has no always_t residue",
          "[match simplify identity]") {
    constexpr auto m = all(rel_matcher<std::less<>, 5>{});
    STATIC_REQUIRE(
        std::is_same_v<decltype(m), rel_matcher<std::less<>, 5> const>);
}

TEST_CASE("all() with two rel_matchers has no always_t residue",
          "[match simplify identity]") {
    constexpr auto m =
        all(rel_matcher<std::less<>, 5>{}, rel_matcher<std::less<>, 10>{});
    STATIC_REQUIRE(
        std::is_same_v<decltype(m), rel_matcher<std::less<>, 5> const>);
}

// Verify that any() with rel_matcher produces a type free of never_t.

TEST_CASE("any() with single rel_matcher has no never_t residue",
          "[match simplify identity]") {
    constexpr auto m = any(rel_matcher<std::less<>, 5>{});
    STATIC_REQUIRE(
        std::is_same_v<decltype(m), rel_matcher<std::less<>, 5> const>);
}

TEST_CASE("any() with two rel_matchers has no never_t residue",
          "[match simplify identity]") {
    constexpr auto m =
        any(rel_matcher<std::less<>, 5>{}, rel_matcher<std::less<>, 10>{});
    STATIC_REQUIRE(
        std::is_same_v<decltype(m), rel_matcher<std::less<>, 10> const>);
}

// Verify and_t identity simplification with rel_matcher.

TEST_CASE("AND identity: rel_matcher ∧ T -> rel_matcher",
          "[match simplify identity]") {
    constexpr auto e = and_t<rel_matcher<std::less<>, 5>, always_t>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(
        std::is_same_v<decltype(s), rel_matcher<std::less<>, 5> const>);
}

TEST_CASE("AND identity: T ∧ rel_matcher -> rel_matcher",
          "[match simplify identity]") {
    constexpr auto e = and_t<always_t, rel_matcher<std::less<>, 5>>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(
        std::is_same_v<decltype(s), rel_matcher<std::less<>, 5> const>);
}

// Verify and_t annihilation with rel_matcher.

TEST_CASE("AND annihilation: rel_matcher ∧ F -> F",
          "[match simplify identity]") {
    constexpr auto e = and_t<rel_matcher<std::less<>, 5>, never_t>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(std::is_same_v<decltype(s), never_t const>);
}

TEST_CASE("AND annihilation: F ∧ rel_matcher -> F",
          "[match simplify identity]") {
    constexpr auto e = and_t<never_t, rel_matcher<std::less<>, 5>>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(std::is_same_v<decltype(s), never_t const>);
}

// Verify or_t identity simplification with rel_matcher.

TEST_CASE("OR identity: rel_matcher ∨ F -> rel_matcher",
          "[match simplify identity]") {
    constexpr auto e = or_t<rel_matcher<std::less<>, 5>, never_t>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(
        std::is_same_v<decltype(s), rel_matcher<std::less<>, 5> const>);
}

TEST_CASE("OR identity: F ∨ rel_matcher -> rel_matcher",
          "[match simplify identity]") {
    constexpr auto e = or_t<never_t, rel_matcher<std::less<>, 5>>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(
        std::is_same_v<decltype(s), rel_matcher<std::less<>, 5> const>);
}

// Verify or_t annihilation with rel_matcher.

TEST_CASE("OR annihilation: rel_matcher ∨ T -> T",
          "[match simplify identity]") {
    constexpr auto e = or_t<rel_matcher<std::less<>, 5>, always_t>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(std::is_same_v<decltype(s), always_t const>);
}

TEST_CASE("OR annihilation: T ∨ rel_matcher -> T",
          "[match simplify identity]") {
    constexpr auto e = or_t<always_t, rel_matcher<std::less<>, 5>>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(std::is_same_v<decltype(s), always_t const>);
}

// Verify recursive simplification eliminates always_t/never_t from nested
// expressions.

TEST_CASE("recursive AND: rel_matcher ∧ (rel_matcher ∧ T) simplifies",
          "[match simplify identity]") {
    constexpr auto e = and_t<rel_matcher<std::less<>, 5>,
                             and_t<rel_matcher<std::less<>, 5>, always_t>>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(
        std::is_same_v<decltype(s), rel_matcher<std::less<>, 5> const>);
}

TEST_CASE("recursive OR: rel_matcher ∨ (rel_matcher ∨ F) simplifies",
          "[match simplify identity]") {
    constexpr auto e = or_t<rel_matcher<std::less<>, 5>,
                            or_t<rel_matcher<std::less<>, 5>, never_t>>{};
    constexpr auto s = simplify(e);
    STATIC_REQUIRE(
        std::is_same_v<decltype(s), rel_matcher<std::less<>, 5> const>);
}
