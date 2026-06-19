#include "is_template_instance.hpp"
#include <bitset>
#include <cassert>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <format>
#include <limits>
#include <meta>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility.hpp>
#include <vector>

struct jsonable {
  std::string text;
  std::vector<int> integers;
  struct {
    double floating;
    bool boolean;
  } nested;
};

template <typename T>
constexpr std::string_view parse_to(std::string_view str, T &out) {
  auto advance = [&str](size_t n = 1) {
    str = str.substr(n);
  };
  auto from = [&str](auto ptr) {
    if constexpr (std::is_integral_v<decltype(ptr)>) {
      return std::string_view{str.begin() + ptr};
    } else {
      return std::string_view{ptr, str.end()};
    }
  };
  auto consume_spaces = [&] {
    auto pos = str.find_first_not_of(" \t\n\r\u0A20");
    if (pos == std::string::npos) {
      str = from(str.end());
    } else {
      str = from(pos);
    }
  };

  // Booleans
  if constexpr (std::is_same_v<T, bool>) {
    consume_spaces();
    if (str.substr(0, 4) == "true") {
      out = true;
      return from(+4);
    } else if (str.substr(0, 5) == "false") {
      out = false;
      return from(+5);
    }
    throw std::runtime_error("Invalid value, expected integer");
  }

  // Numbers
  if constexpr (std::is_integral_v<T>) {
    consume_spaces();
    if constexpr (std::is_signed_v<T>) {
      std::intmax_t parsed;
      auto [ptr, ec] = std::from_chars(str.begin(), str.end(), parsed);
      if (ec != std::errc()) {
        throw std::runtime_error("Invalid value, expected signed integer");
      }
      if (parsed > std::numeric_limits<T>::max() ||
          parsed < std::numeric_limits<T>::min()) {
        throw std::runtime_error("Invalid value, out of range");
      }
      out = parsed;
      return from(ptr);
    } else {
      std::uintmax_t parsed;
      auto [ptr, ec] = std::from_chars(str.begin(), str.end(), parsed);
      if (ec != std::errc()) {
        throw std::runtime_error("Invalid value, expected unsigned integer");
      }
      if (parsed > std::numeric_limits<T>::max()) {
        throw std::runtime_error("Invalid value, out of range");
      }
      out = static_cast<T>(parsed);
      return {ptr, str.end()};
    }
  }
  if constexpr (std::is_floating_point_v<T>) {
    consume_spaces();
    long double parsed;
    auto [ptr, ec] = std::from_chars(str.begin(), str.end(), parsed);
    if (ec != std::errc()) {
      throw std::runtime_error("Invalid value, expected floating point number");
    }
    if (parsed > std::numeric_limits<T>::max() ||
        parsed < std::numeric_limits<T>::lowest()) {
      throw std::runtime_error("Invalid value, out of range");
    }
    out = static_cast<T>(parsed);
    return {ptr, str.end()};
  }

  // Strings
  template for (constexpr auto type : define_static_array(
                    std::vector{^^std::string, ^^std::string_view})) {
    if constexpr (remove_cvref(^^T) == type) {
      consume_spaces();
      if (str.empty() || str[0] != '"') {
        throw std::runtime_error("Unexpected character, wanted \"");
      }
      advance();
      std::remove_cvref_t<decltype(std::string::npos)> pos = 0;
      while (true) {
        pos = str.find_first_of('"', pos);
        if (pos == std::string::npos) {
          throw std::runtime_error("Unterminated string");
        }
        if (str[pos - 1] != '\\') {
          out = std::string_view{str.begin(), str.begin() + pos};
        }
        return from(pos + 1);
      }
    }
  }

  // Arrays
  if constexpr (dpsg::is_template_instance_v<T, std::vector>) {
    consume_spaces();
    if (str.empty() || str[0] != '[') {
      throw std::runtime_error("Unexpected character, wanted [");
    }
    advance();
    bool first = true;

    while (true) {
      consume_spaces();
      if (str.empty()) {
        throw std::runtime_error("Unexpected end of stream");
      }

      if (str[0] == ']') {
        return from(+1);
      } else if (str[0] == ',') {
        if (first) {
          throw std::runtime_error("Unexpected character ,");
        }
        advance();
        consume_spaces();
      }

      typename T::value_type parsed;
      str = parse_to(str, parsed);
      out.emplace_back(std::move(parsed));
      first = false;
    }
  }

  // Substructure
  if constexpr (std::is_class_v<T>) {
    constexpr auto ctx = std::meta::access_context::current();
    static constexpr auto members =
        define_static_array(nonstatic_data_members_of(^^T, ctx));
    auto member_set = std::bitset<members.size()>{};

    consume_spaces();
    if (str.empty() || str[0] != '{') {
      throw std::runtime_error("Unexpected character, wanted {");
    }
    advance();
    bool first = true;

    while (true) {
      consume_spaces();
      if (str.empty()) {
        throw std::runtime_error("Unexpected end of stream");
      }

      if (str[0] == '}') {
        if (!member_set.all()) {
          throw std::runtime_error("Missing fields");
        }

        return from(+1);

      } else if (str[0] == ',') {
        if (first) {
          throw std::runtime_error("Unexpected character ,");
        }
        advance();
      }
      first = false;

      std::string_view key;
      str = parse_to(str, key);
      consume_spaces();
      if (str[0] != ':') {
        throw std::runtime_error("Unexpected character, wanted :");
      }
      advance();

      int x = 0;
      template for (constexpr auto mem : members) {
        if (identifier_of(mem) == key) {
          if (member_set.test(x)) {
            throw std::runtime_error(std::format("Duplicate member {}", key));
          }
          str = parse_to(str, out.[:mem:]);
          member_set.set(x);
        }
        ++x;
      }
    }
  }

  throw std::runtime_error(
      std::format("Unhandled type {}", display_string_of(^^T)));
}

static_assert(dpsg::template_instance_of<std::vector<int>, std::vector>);

template<class T>
constexpr T parse(std::string_view str) {
  T out;
  parse_to<T>(str, out);
  return out;
 }
struct auto_parser {
  std::string_view view;
  template <class T> constexpr operator T() const {
    return parse<T>(view);
  }
};

constexpr auto_parser parse(std::string_view str) { return auto_parser{str}; }

int main() {
  const char *integer = "12331";
  int x = parse(integer);
  assert(x == 12331);

  const char *boolean = "true";
  bool b = parse(boolean);
  assert(b);

  const char *string = "\"Hello, World!\"leftover";
  std::string str = parse(string);
  assert(str == "Hello, World!");

  const char *with_extra = "  \"Hello\"32-1.432";
  auto strv = parse_to(with_extra, str);
  assert(strv == "32-1.432");
  strv = parse_to(strv, x);
  assert(strv == "-1.432");
  double d;
  strv = parse_to(strv, d);
  assert(std::fabs(d - -1.432) < std::numeric_limits<double>::epsilon());

  const char *array = "[ 1, 2, 3 ]";
  std::vector<int> v = parse(array);
  assert(v.size() == 3);
  for (size_t i = 0; i < 3; ++i) {
    assert(v[i] == (int)(i + 1));
  }

  const char *basic_struct = "{ \"key\": \"value\" }";
  struct basic {
    std::string key;
  } basic = parse(basic_struct);

  const char text[] = {
#embed "example.json"
  };

  jsonable json = parse(std::string_view{text});

  assert(json.text == "Hello, World!");
  assert(json.integers.size() == 3);
  for (size_t i = 0; i < 3; ++i) {
    assert(json.integers[i] == (int)(i + 1));
  }
  assert(json.nested.boolean);
  assert(json.nested.floating == 3.14159);
}
