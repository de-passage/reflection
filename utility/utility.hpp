#pragma once

#include <meta>

consteval std::meta::info member_of(std::meta::info source, std::string_view id) {
  for (auto f : nonstatic_data_members_of(source, std::meta::access_context::current())) {
    if (id == identifier_of(f)) {
      return f;
    }
  }
}

