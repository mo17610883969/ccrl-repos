// Standalone verifier (no stdx/Catch2) for the match:: implies / simplify fix.
// Models the FIXED overload set: identity elements live in the default
// `implies`, and the greedy auto&& friends are gone. static_assert makes
// compilation itself the test. Build: g++ -std=c++20 repro_implies.cpp
#include <cstdio>
#include <type_traits>
#include <utility>

namespace match {
template <typename T>
concept matcher = requires { typename std::remove_cvref_t<T>::is_matcher; };

struct always_t; // fwd (mirrors implies.hpp)
struct never_t;

// ---- implies CPO: identities baked into the shared default ----
constexpr inline class implies_t {
    template <matcher X, matcher Y>
    [[nodiscard]] friend constexpr auto tag_invoke(implies_t, X const &,
                                                   Y const &) -> bool {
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
        -> decltype(tag_invoke(*this, std::forward<Ts>(ts)...)) {
        return tag_invoke(*this, std::forward<Ts>(ts)...);
    }
} implies{};

// ---- negate CPO ----
template <matcher> struct not_t;
constexpr inline class negate_t {
    template <matcher M>
    [[nodiscard]] friend constexpr auto tag_invoke(negate_t, M const &)
        -> not_t<M> {
        return {};
    }

  public:
    template <typename... Ts>
    constexpr auto operator()(Ts &&...ts) const
        -> decltype(tag_invoke(*this, std::forward<Ts>(ts)...)) {
        return tag_invoke(*this, std::forward<Ts>(ts)...);
    }
} negate{};
template <matcher M> struct not_t {
    using is_matcher = void;
    M m;
};

// ---- always / never: NO implies friends anymore ----
struct always_t {
    using is_matcher = void;
};
struct never_t {
    using is_matcher = void;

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

// ---- or_t / and_t with the EXACT simplify branch structure ----
template <matcher L, matcher R> struct or_t {
    using is_matcher = void;
    L lhs;
    R rhs;
};
template <matcher L, matcher R> struct and_t {
    using is_matcher = void;
    L lhs;
    R rhs;
};

template <matcher L, matcher R>
[[nodiscard]] constexpr auto simplify_or(or_t<L, R> const &m) {
    auto l = m.lhs;
    auto r = m.rhs;
    if constexpr (implies(l, r)) {
        return r;
    } else if constexpr (implies(r, l)) {
        return l;
    } else if constexpr (implies(negate(l), r) or implies(negate(r), l)) {
        return always;
    } else {
        return or_t<L, R>{l, r};
    }
}
template <matcher L, matcher R>
[[nodiscard]] constexpr auto simplify_and(and_t<L, R> const &m) {
    auto l = m.lhs;
    auto r = m.rhs;
    if constexpr (implies(l, r)) {
        return l;
    } else if constexpr (implies(r, l)) {
        return r;
    } else if constexpr (implies(l, negate(r)) or implies(r, negate(l))) {
        return never;
    } else {
        return and_t<L, R>{l, r};
    }
}
} // namespace match

// ---- Leaf A: plain leaf, NO own implies (like test_matcher) ----
template <int V> struct plain {
    using is_matcher = void;
};
// ---- Leaf B: leaf WITH its own implies overload (like msg::equal_to) ----
template <int V> struct eq {
    using is_matcher = void;
};
template <int X, int Y>
[[nodiscard]] constexpr auto tag_invoke(match::implies_t, eq<X> const &,
                                        eq<Y> const &) -> bool {
    return X == Y;
}

template <typename A, typename B>
inline constexpr bool same = std::is_same_v<std::remove_const_t<A>, B>;

int main() {
    using namespace match;

    // The user's reported case: any(M) == simplify(never | M) must yield M,
    // for both a plain leaf and a self-implying leaf.
    static_assert(same<decltype(simplify_or(or_t{never, plain<5>{}})), plain<5>>);
    static_assert(same<decltype(simplify_or(or_t{never, eq<5>{}})), eq<5>>);
    static_assert(same<decltype(simplify_or(or_t{plain<5>{}, never})), plain<5>>);
    static_assert(same<decltype(simplify_or(or_t{eq<5>{}, never})), eq<5>>);

    // and_t identity (always): all(M) == simplify(always & M) must yield M.
    static_assert(same<decltype(simplify_and(and_t{always, plain<5>{}})), plain<5>>);
    static_assert(same<decltype(simplify_and(and_t{always, eq<5>{}})), eq<5>>);
    static_assert(same<decltype(simplify_and(and_t{plain<5>{}, always})), plain<5>>);
    static_assert(same<decltype(simplify_and(and_t{eq<5>{}, always})), eq<5>>);

    // Disambiguation that previously needed a dedicated overload: still compiles
    // (single viable candidate) and is true.
    static_assert(implies(never, always));
    static_assert(implies(never, eq<5>{}));
    static_assert(implies(eq<5>{}, always));
    static_assert(not implies(eq<5>{}, never));
    static_assert(not implies(always, eq<5>{}));
    static_assert(implies(eq<5>{}, eq<5>{}));
    static_assert(not implies(eq<5>{}, eq<7>{}));

    std::puts("ALL STATIC CHECKS PASSED");
}
