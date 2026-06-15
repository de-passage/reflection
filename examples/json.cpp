#include <cassert>
#include <cstdint>
#include <limits>
#include <meta>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility.hpp>
#include <vector>
#include <charconv>

struct jsonable {
  std::string text;
  std::vector<int> integers;
  struct {
    double floating;
    bool boolean;
  } nested;
};

template <typename T> constexpr std::string_view parse_to(std::string_view str, T& out) {
  auto from = [&str] (auto ptr) {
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
    if constexpr (std::is_signed_v<T>) {
      std::intmax_t parsed;
      auto [ptr, ec] = std::from_chars(str.begin(), str.end(), parsed);
      if (ec != std::errc()) {
        throw std::runtime_error("Invalid value, expected signed integer");
      }
      if (parsed > std::numeric_limits<T>::max() || parsed < std::numeric_limits<T>::min()) {
        throw std::runtime_error("Invalid value, out of range");
      }
      out = parsed;
      return from(ptr);
    } else {
      std::uintmax_t out;
      auto [ptr, ec] = std::from_chars(str.begin(), str.end(), out);
      if (ec != std::errc()) {
        throw std::runtime_error("Invalid value, expected unsigned integer");
      }
      if (out > std::numeric_limits<T>::max()) {
        throw std::runtime_error("Invalid value, out of range");
      }
      out = static_cast<T>(out);
      return {ptr, str.end()};
    }
  }

  // Strings
  template for (constexpr auto type : define_static_array(std::vector{^^std::string, ^^std::string_view})) {
    if constexpr (remove_cvref(^^T) == type) {
      consume_spaces();
      if (str.empty() || str[0] != '"') {
        throw std::runtime_error("Unexpected character, wanted \"");
      }
      str = str.substr(1);
      std::remove_cvref_t<decltype(std::string::npos)> pos = 0;
      while (true) {
        pos = str.find_first_of('"', pos);
        if (pos == std::string::npos) {
          throw std::runtime_error("Unterminated string");
        }
        if (str[pos - 1] != '\\') {
          out = std::string_view{str.begin(), str.begin() + pos};
        }
        return from(pos+1);
      }
    }
  }



  throw "Unhandled type";
}

struct auto_parser {
  std::string_view view;
  template <class T> constexpr operator T() const { T out; parse_to<T>(view, out); return out; }
};

constexpr auto_parser parse(std::string_view str) { return auto_parser{str}; }

int main() {
  const char *integer = "12331";
  int x = parse(integer);
  assert(x == 12331);

  const char *boolean = "true";
  bool b = parse(boolean);
  assert(b);

  const char *string = "\"Hello, World!\"";
  std::string str = parse(string);
  assert(str == "Hello, World!");

  const char *with_extra = "  \"Hello\"32-1";
  auto strv = parse_to(with_extra, str);
  assert(strv == "32-1");
  strv = parse_to(with_extra, x);
  assert(strv == "-1");
  // x = parse(strv);
  // assert(x == -1);
  /*
  const unsigned char text[] = {
#embed "example.json"
  };

  jsonable json = parse_to<jsonable>(text);

  assert(json.text == "Hello, World!");
  */
}
