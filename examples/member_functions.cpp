#include "utility.hpp"
#include <bit>
#include <meta>
#include <print>
#include <string>
#include <vector>

template <typename F, size_t Offset, typename Source>
struct function_object : F {
  template <typename... Args>
  constexpr decltype(auto) operator()(Args &&...args) & {
    return F::operator()(
        *std::bit_cast<Source *>(std::bit_cast<char *>(this) - Offset),
        std::forward<Args>(args)...);
  }
  template <typename... Args>
  constexpr decltype(auto) operator()(Args &&...args) const & {
    return F::operator()(*std::bit_cast<const Source *>(
                             std::bit_cast<const char *>(this) - Offset),
                         std::forward<Args>(args)...);
  }

  template <typename... Args>
  constexpr decltype(auto) operator()(Args &&...args) && {
    return F::operator()(
        std::bit_cast<Source &&>(*std::bit_cast<Source *>(
            std::bit_cast<char *>(this) - Offset)),
        std::forward<Args>(args)...);
  }
  template <typename... Args>
  constexpr decltype(auto) operator()(Args &&...args) const && {
    return F::operator()(
        std::bit_cast<const Source &&>(*std::bit_cast<const Source *>(
            std::bit_cast<const char *>(this) - Offset)),
        std::forward<Args>(args)...);
  }
};

template <typename T, auto... Fs> struct attach_functions {
private:
  struct offset_calculator;

public:
  struct impl;

  consteval {
    std::vector<std::meta::info> mems;
    auto ctx = std::meta::access_context::current();
    for (auto mem : nonstatic_data_members_of(^^T, ctx)) {
      mems.push_back(
          data_member_spec(type_of(mem), {.name = identifier_of(mem)}));
    }

    std::vector<std::meta::info> mems_without_offsets = mems;
    for (auto f : {Fs...}) {
      auto wrapper_type = substitute(
          ^^function_object, {
                                 remove_cvref(type_of(f)),
                                 std::meta::reflect_constant(0), ^^impl});

      mems_without_offsets.push_back(data_member_spec(
          wrapper_type, {.name = identifier_of(f), .no_unique_address = true}));
    }
    define_aggregate(^^offset_calculator, mems_without_offsets);

    for (auto f : {Fs...}) {
      size_t offset =
          offset_of(member_of(^^offset_calculator, identifier_of(f))).bytes;

      auto wrapper_type = substitute(
          ^^function_object, {
                                 remove_cvref(type_of(f)),
                                 std::meta::reflect_constant(offset), ^^impl});

      mems.push_back(data_member_spec(
          wrapper_type, {.name = identifier_of(f), .no_unique_address = true}));
    }
    define_aggregate(^^impl, mems);
  };

};

template <typename T, auto... Fs>
using attach_functions_t = typename attach_functions<T, Fs...>::impl;

struct test {
  int a;
  std::string b;
};

constexpr auto print = [](const auto &self) {
  if constexpr (has_member(remove_cvref(^^decltype(self)), "a")) {
    std::print("A struct with an a: ");
    std::println("{} / {}", self.a, self.b);
  }
  if constexpr (has_member(remove_cvref(^^decltype(self)), "x")) {
    std::print("A struct with an x: ");
    std::println("{}", self.x);
  }
};

constexpr auto set_a = [](auto &self, int x) { self.a = x; };

constexpr auto set_b = [](auto &self, std::string_view text) { self.b = text; };

constexpr auto set_both_then_print = [](auto &self, int x,
                                        std::string_view text) {
  self.set_a(x);
  self.set_b(text);
  self.print();
};

struct counter {
  int x{0};

  int operator()([[maybe_unused]] auto &self) { return x++; }
} constexpr increment;

using print_test = attach_functions_t<test, ^^print, ^^set_a, ^^set_b,
                                      ^^set_both_then_print, ^^increment>;

struct test2 { int x; };
using other_print_test = attach_functions_t<test2, ^^print>;

int main() {
  print_test p;

  p.set_both_then_print(42, "Hello World!");

  std::println("raw size: {}\tdecorated_size: {}", sizeof(test),
               sizeof(print_test));
  std::println("counter: {}", p.increment());
  std::println("counter: {}", p.increment());
  std::println("counter: {}", p.increment());

  const auto &p2 = p;
  // p2.set_a(1); // This doesn't compile
  p2.print();

  other_print_test t{24};
  t.print();
}
