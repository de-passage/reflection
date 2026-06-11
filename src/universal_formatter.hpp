#pragma once

#include <format>
#include <meta>

struct universal_formatter {

  constexpr auto parse(auto& ctx) { return ctx.begin(); }

  template<typename T>
    auto format(const T& t, auto& ctx) const {
      auto out = std::format_to(ctx.out(), "{}{{", has_identifier(^^T) ? identifier_of(^^T) : "(unnamed type)");

      auto delim = [&out, first=true] () mutable {
        if (!first) {
          *out++ = ',';
          *out++ = ' ';
        }
        first = false;
      };

      constexpr auto acc_ctx = std::meta::access_context::unchecked();
      template for (constexpr auto base : define_static_array(bases_of(^^T, acc_ctx))) {
        delim();
        out = std::format_to(out, "{}", (typename [: type_of(base) :] const&)(t));
      }

      template for (constexpr auto mem : define_static_array(nonstatic_data_members_of(^^T, acc_ctx))) {
        delim();
        std::string_view mem_label = has_identifier(mem) ? identifier_of(mem) : "(unnamed-member)";
        out = std::format_to(out, ".{}={}", mem_label, t.[:mem:]);
      }

      *out++ = '}';
      return out;
    }
};
