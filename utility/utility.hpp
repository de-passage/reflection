#pragma once

#include <meta>

consteval std::meta::info member_of(std::meta::info source, std::string_view id) {
  for (auto f : nonstatic_data_members_of(source, std::meta::access_context::current())) {
    if (id == identifier_of(f)) {
      return f;
    }
  }
  throw "No member matching this identifier";
}

// GCC 15 doesn't have has_annotation
consteval bool has_annotation(std::meta::info target, std::meta::info annotation) {
  for (auto a : annotations_of(target)){
    if (type_of(annotation) == type_of(a)) {
      return true;
    }
  }
  return false;
}

template<class T, auto A>
concept annotated = has_annotation(^^T, std::meta::reflect_constant(A));
