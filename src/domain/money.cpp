#include "money.h"
#include "domainerror.h"
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
Money Money::fromKopecks(std::int64_t v) {
  if (v < 0)
    throw DomainError(ErrorCode::InvalidMoney, "Money cannot be negative");
  return Money(v);
}
Money Money::fromDecimalString(std::string_view value) {
  std::string s(value);
  if (s.empty() || s.front() == '-')
    throw DomainError(ErrorCode::InvalidMoney, "Invalid money");
  auto dot = s.find('.');
  std::string w = dot == std::string::npos ? s : s.substr(0, dot),
              f = dot == std::string::npos ? "" : s.substr(dot + 1);
  if (w.empty() || f.size() > 2)
    throw DomainError(ErrorCode::InvalidMoney, "Invalid money");
  std::int64_t r = 0;
  for (char c : w) {
    if (c < '0' || c > '9' ||
        r > (std::numeric_limits<std::int64_t>::max() - (c - '0')) / 10)
      throw DomainError(ErrorCode::Overflow, "Money overflow");
    r = r * 10 + c - '0';
  }
  if (r > std::numeric_limits<std::int64_t>::max() / 100)
    throw DomainError(ErrorCode::Overflow, "Money overflow");
  r *= 100;
  for (size_t i = 0; i < f.size(); ++i) {
    if (f[i] < '0' || f[i] > '9')
      throw DomainError(ErrorCode::InvalidMoney, "Invalid money");
    r += (f[i] - '0') * (i ? 1 : 10);
  }
  return Money(r);
}
std::string Money::toDecimalString() const {
  std::ostringstream o;
  o << kopecks_ / 100 << '.' << std::setw(2) << std::setfill('0')
    << kopecks_ % 100;
  return o.str();
}
