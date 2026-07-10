#include <memory>
#include <print>

int main() {
  std::print("{}", sizeof(std::shared_ptr<int>));
}
