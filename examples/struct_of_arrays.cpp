#include "struct_of_arrays.hpp"
#include <print>

struct A {
  int a{0};
  double b{0};
};

int main() {
  struct_of_arrays<A, 20> as;
  for (std::size_t i = 0; i < as.size(); ++i) {
    as.a[i] = i;
    as.b[i] = 20.0 / i;
  }
  for (std::size_t i = 0; i < as.size(); ++i) {
    std::println("{:2}: {},{:.2}", i, *as[ i ].a, *as[i].b);
  }
}

