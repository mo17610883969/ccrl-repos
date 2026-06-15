#include "test_matcher.hpp"

#include <match/ops.hpp>

#include <catch2/catch_test_macros.hpp>

#include <type_traits>

using namespace match;

namespace {
// Recursively detects an always_t/never_t node anywhere in a matcher tree. A
// correctly simplified expression built from non-constant predicates must hold
// none: `always` is the identity of `and`, `never` the identity of `or`, so
// both should be folded away during simplification rather than surviving as a
// redundant node.
template <typename> constexpr bool contains_constant_v = false;
template <> constexpr bool contains_constant_v<always_t> = true;
template <> constexpr bool contains_constant_v<never_t> = true;
template <matcher L, matcher R>
constexpr bool contains_constant_v<and_t<L, R>> =
    contains_constant_v<L> or contains_constant_v<R>;
template <matcher L, matcher R>
constexpr bool contains_constant_v<or_t<L, R>> =
    contains_constant_v<L> or contains_constant_v<R>;
template <matcher M>
constexpr bool contains_constant_v<not_t<M>> = contains_constant_v<M>;

template <typename T> using bare = std::remove_cvref_t<T>;
} // namespace

// Positive controls: the detector must actually flag constants, otherwise the
// negative checks below would be vacuously true.
TEST_CASE("detector flags bare constants", "[match simplify constant]") {
    STATIC_REQUIRE(contains_constant_v<always_t>);
    STATIC_REQUIRE(contains_constant_v<never_t>);
}

TEST_CASE("detector flags constants nested inside operators",
          "[match simplify constant]") {
    STATIC_REQUIRE(contains_constant_v<and_t<always_t, test_matcher>>);
    STATIC_REQUIRE(contains_constant_v<or_t<test_matcher, never_t>>);
    STATIC_REQUIRE(contains_constant_v<not_t<never_t>>);
    STATIC_REQUIRE(
        contains_constant_v<and_t<test_m<0>, or_t<test_m<1>, always_t>>>);
}

// all(X) seeds the fold with `always` (all == simplify(always & ... & ms)); the
// always node must be eliminated, leaving exactly X.
TEST_CASE("all(X) leaves no always node", "[match simplify constant]") {
    constexpr auto s = all(test_m<0>{});
    STATIC_REQUIRE(std::is_same_v<decltype(s), test_m<0> const>);
    STATIC_REQUIRE(not contains_constant_v<bare<decltype(s)>>);
}

// any(X) seeds the fold with `never` (any == simplify(never | ... | ms)); the
// never node must be eliminated, leaving exactly X.
TEST_CASE("any(X) leaves no never node", "[match simplify constant]") {
    constexpr auto s = any(test_m<0>{});
    STATIC_REQUIRE(std::is_same_v<decltype(s), test_m<0> const>);
    STATIC_REQUIRE(not contains_constant_v<bare<decltype(s)>>);
}

TEST_CASE("all(X, Y) leaves no constant node", "[match simplify constant]") {
    constexpr auto s = all(test_m<0>{}, test_m<1>{});
    STATIC_REQUIRE(not contains_constant_v<bare<decltype(s)>>);
}

TEST_CASE("any(X, Y) leaves no constant node", "[match simplify constant]") {
    constexpr auto s = any(test_m<0>{}, test_m<1>{});
    STATIC_REQUIRE(not contains_constant_v<bare<decltype(s)>>);
}

// Mixed nesting drives the recursive detector through both and_t and or_t.
TEST_CASE("nested all/any leaves no constant node",
          "[match simplify constant]") {
    constexpr auto s = all(test_m<0>{}, any(test_m<1>{}, test_m<2>{}));
    STATIC_REQUIRE(not contains_constant_v<bare<decltype(s)>>);
}

// Direct operator-level confirmation of the user-facing identity always & X.
TEST_CASE("always & X simplifies to X", "[match simplify constant]") {
    constexpr auto s = simplify(and_t<always_t, test_m<0>>{});
    STATIC_REQUIRE(std::is_same_v<decltype(s), test_m<0> const>);
    STATIC_REQUIRE(not contains_constant_v<bare<decltype(s)>>);
}

// ... and its dual never | X.
TEST_CASE("never | X simplifies to X", "[match simplify constant]") {
    constexpr auto s = simplify(or_t<never_t, test_m<0>>{});
    STATIC_REQUIRE(std::is_same_v<decltype(s), test_m<0> const>);
    STATIC_REQUIRE(not contains_constant_v<bare<decltype(s)>>);
}
