#include "utility.hpp"
#include <cstddef>
#include <meta>

namespace detail {
template <typename T, size_t N> struct struct_of_arrays_impl {
  struct impl;

  struct ref_type;
  struct const_ref_type;

  consteval {
    auto ctx = std::meta::access_context::current();

    auto fields = nonstatic_data_members_of(^^T, ctx);
    std::vector<std::meta::info> specs{};
    std::vector<std::meta::info> proxy_specs{};
    std::vector<std::meta::info> const_proxy_specs{};
    for (auto f : fields) {
      auto array_type = substitute(
          ^^std::array, std::vector{
                            type_of(f), std::meta::reflect_constant(N)});
      specs.push_back(data_member_spec(array_type, {.name = identifier_of(f)}));
      proxy_specs.push_back(data_member_spec(add_pointer(type_of(f)),
                                             {.name = identifier_of(f)}));
      const_proxy_specs.push_back(data_member_spec(
          add_pointer(add_const(type_of(f))), {.name = identifier_of(f)}));
    }
    define_aggregate(^^impl, specs);
    define_aggregate(^^ref_type, proxy_specs);
    define_aggregate(^^const_ref_type, const_proxy_specs);
  }

  struct impler : impl {
    constexpr const_ref_type operator[](size_t s) const {
      const_ref_type result;
      constexpr auto ctx = std::meta::access_context::unchecked();
      template for (constexpr auto f : std::define_static_array(
                        nonstatic_data_members_of(^^impl, ctx))) {
        constexpr auto id = identifier_of(f);
        result.[:member_of(^^const_ref_type, id):] = std::addressof(
                                                       this->[:f:][s]);
      }
      return result;
    }

    constexpr ref_type operator[](size_t s) {
      ref_type result;
      constexpr auto ctx = std::meta::access_context::unchecked();
      template for (constexpr auto f : std::define_static_array(
                        nonstatic_data_members_of(^^impl, ctx))) {
        constexpr auto id = identifier_of(f);
        result.[:member_of(^^ref_type, id):] = std::addressof(this->[:f:][s]);
      }
      return result;
    }

    constexpr std::size_t size() const { return N; }
  };
};
} // namespace detail

template <typename T, size_t N>
using struct_of_arrays = detail::struct_of_arrays_impl<T, N>::impler;
