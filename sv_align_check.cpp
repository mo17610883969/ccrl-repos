#include "include/chaiscript/utility/stack_vector.hpp"
#include <cstddef>

// For every real C++ type, sizeof(T) is already a multiple of alignof(T),
// so the corrected aligned_size must equal sizeof(T): compact, never doubled,
// and always a valid multiple of the type's alignment.
template <typename T>
constexpr void check() {
  using SV = Stack_Vector<T, 4>;
  static_assert(SV::aligned_size == sizeof(T), "stride must be compact (== sizeof), not doubled");
  static_assert(SV::aligned_size % std::alignment_of_v<T> == 0, "stride must be a multiple of alignof");
}

struct Two { int a; int b; };                   // size 8, align 4  (sizeof != alignof)
struct Mixed { char c; int i; };                // size 8, align 4
struct alignas(16) Over { int x; };             // size 16, align 16
struct alignas(8) SmallOver { char c; };        // size 8,  align 8

int main() {
  check<char>();
  check<int>();
  check<double>();
  check<long double>();
  check<void *>();
  check<Two>();
  check<Mixed>();
  check<Over>();
  check<SmallOver>();

  // Regression checks for the "doubling" symptom (old '&' formula gave 2x):
  static_assert(Stack_Vector<int, 4>::aligned_size == 4, "int stride must be 4, not 8");
  static_assert(Stack_Vector<double, 4>::aligned_size == 8, "double stride must be 8, not 16");
  static_assert(Stack_Vector<char, 4>::aligned_size == 1, "char stride must be 1, not 2");
  static_assert(sizeof(Stack_Vector<int, 4>::data) == 16, "backing array must be sizeof(T)*MaxSize");
  return 0;
}
