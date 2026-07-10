#pragma once

#include <meta>

consteval std::meta::info member_of(std::meta::info source,
                                    std::string_view id) {
  for (auto f : nonstatic_data_members_of(
           source, std::meta::access_context::current())) {
    if (id == identifier_of(f)) {
      return f;
    }
  }
  throw "No member matching this identifier";
}

// GCC 15 doesn't have has_annotation
consteval bool has_annotation(std::meta::info target,
                              std::meta::info annotation_type) {
  for (auto a : annotations_of(target)) {
    if (remove_cvref(type_of(a)) == annotation_type) {
      return true;
    }
  }
  return false;
}

consteval std::meta::info annotation_of(std::meta::info target,
                                        std::meta::info annotation_type) {
  for (auto a : annotations_of(target)) {
    if (remove_cvref(type_of(a)) == annotation_type) {
      return a;
    }
  }
  throw "No annotation matching this type";
}

consteval bool has_member(std::meta::info t, std::string_view name) {
  auto ctx = std::meta::access_context::current();
  for (auto member : std::meta::members_of(t, ctx)) {
    if (std::meta::has_identifier(member) &&
        std::meta::identifier_of(member) == name) {
      return true;
    }
  }
  return false;
}

template <class T, class U>
concept annotated = has_annotation(^^T, ^^U);
