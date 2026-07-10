#include "universal_formatter.hpp"
#include "utility.hpp"
#include <print>
#include <meta>

struct B { int m0 = 0; };
struct X { int m1 = 1; };
struct Y { int m2 = 2; };
class Z : public X, private Y { int m3 = 3; int m4 = 4; };

template <> struct std::formatter<B> : universal_formatter { };
template <> struct std::formatter<X> : universal_formatter { };
template <> struct std::formatter<Y> : universal_formatter { };
template <> struct std::formatter<Z> : universal_formatter { };

constexpr static inline struct Debug{} debug;

template<annotated<Debug> T>
struct std::formatter<T> : universal_formatter { };

struct [[=debug]] A : public B, public Z {};
static_assert(has_annotation(^^A, ^^Debug));
static_assert(annotated<A, Debug>);

int main() {
    std::println("{}", Z());
    std::println("{}", A{});
}
