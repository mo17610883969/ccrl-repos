// Compile-time and runtime test for Thread_Storage const correctness.
// Build with threads:    g++ -std=c++17 -Iinclude test_thread_storage_const.cpp -pthread -o test_ts_threads
// Build without threads: g++ -std=c++17 -Iinclude -DCHAISCRIPT_NO_THREADS -DCHAISCRIPT_NO_THREADS_WARNING test_thread_storage_const.cpp -o test_ts_nothreads

#include "chaiscript/chaiscript_threading.hpp"
#include <type_traits>
#include <cassert>
#include <cstdio>

using TS = chaiscript::detail::threading::Thread_Storage<int>;

// ── Compile-time: non-const overloads must return mutable pointer / reference ──
static_assert(std::is_same_v<decltype(std::declval<TS>().operator->()), int *>,
              "non-const operator->() must return T*");
static_assert(std::is_same_v<decltype(*std::declval<TS>()), int &>,
              "non-const operator*() must return T&");

// ── Compile-time: const overloads must return const pointer / reference ──
static_assert(std::is_same_v<decltype(std::declval<const TS>().operator->()), const int *>,
              "const operator->() must return const T*");
static_assert(std::is_same_v<decltype(*std::declval<const TS>()), const int &>,
              "const operator*() must return const T&");

int main() {
  // Runtime: mutable access through non-const object
  TS ts;
  *ts = 42;
  assert(*ts == 42);

  // Runtime: const access through const reference
  const TS &cts = ts;
  assert(*cts == 42);

  // The following must NOT compile (uncomment to verify manually):
  // *cts = 99;                       // error: assignment of read-only reference
  // int &ref = *cts;                 // error: binding const int& to int&

  std::puts("All Thread_Storage const-correctness tests passed.");
  return 0;
}
