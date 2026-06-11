#include <meta>
#include <print>
#include "utility.hpp"


inline constexpr struct Debug{} debug;

struct [[=debug]] nonTypeAnnotation { int a; };
struct [[=Debug]] typeAnnotation { int a; };

template<class T>
void print_annotations() {
  std::println("Annotations for {}:", identifier_of(^^T));
  template for (constexpr auto i : define_static_array(annotations_of(^^T)))
  {
    std::println("\t{}, is_annotation: {}, is_type: {}, is_variable: {}, is_value: {}, is_object: {}",
        display_string_of(i), is_annotation(i), is_type(i), is_variable(i), is_value(i), is_object(i));
    constexpr auto j = type_of(i);
    std::println("\t{}, is_annotation: {}, is_type: {}, is_variable: {}, is_value: {}, is_object: {}",
        display_string_of(j), is_annotation(j), is_type(j), is_variable(j), is_value(j), is_object(j));
    constexpr auto k = remove_cvref(j);
    std::println("\t{}, is_annotation: {}, is_type: {}, is_variable: {}, is_value: {}, is_object: {}",
        display_string_of(k), is_annotation(k), is_type(k), is_variable(k), is_value(k), is_object(k));
  }
}

template<class T>
void print_has_debug() {
  template for (constexpr auto i : define_static_array(annotations_of(^^T))) {
    if constexpr (remove_cvref(type_of(^^debug)) == remove_cvref(type_of(i))) {
      std::println("Matched on ^^{}", display_string_of(i));
    } else {
      std::println("Didn't match");
    }
  }
}

int main() {
    print_annotations<nonTypeAnnotation>();
    print_has_debug<nonTypeAnnotation>();
}

static_assert(has_annotation(^^nonTypeAnnotation, ^^debug));
static_assert(!has_annotation(^^typeAnnotation, ^^debug));
static_assert(annotated<nonTypeAnnotation, debug>);
