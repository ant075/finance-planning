#pragma once
#include <cstdint>
#include <string>
#include <string_view>
class Money {
public:
  static Money fromKopecks(std::int64_t);
  static Money fromDecimalString(std::string_view);
  std::int64_t kopecks() const noexcept { return kopecks_; }
  std::string toDecimalString() const;

private:
  explicit Money(std::int64_t v) : kopecks_(v) {}
  std::int64_t kopecks_;
};
