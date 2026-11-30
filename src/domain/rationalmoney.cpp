#include "rationalmoney.h"
#include "domainerror.h"
#include <limits>
#include <stdexcept>
using boost::multiprecision::cpp_int;
static cpp_int gcd(cpp_int a, cpp_int b) {
  if (a < 0)
    a = -a;
  if (b < 0)
    b = -b;
  while (b != 0) {
    cpp_int r = a % b;
    a = b;
    b = r;
  }
  return a;
}
RationalMoney::RationalMoney() : n_(0), d_(1) {}
RationalMoney::RationalMoney(const cpp_int &n, const cpp_int &d)
    : n_(n), d_(d) {
  normalize();
}
void RationalMoney::normalize() {
  if (d_ == 0)
    throw DomainError(ErrorCode::InvalidRational,
                      "Rational denominator cannot be zero");
  if (d_ < 0) {
    n_ = -n_;
    d_ = -d_;
  }
  auto g = gcd(n_, d_);
  n_ /= g;
  d_ /= g;
}
RationalMoney RationalMoney::fromMoney(Money v) {
  return RationalMoney(v.kopecks(), 1);
}
RationalMoney RationalMoney::operator+(const RationalMoney &o) const {
  return RationalMoney(n_ * o.d_ + o.n_ * d_, d_ * o.d_);
}
RationalMoney RationalMoney::operator*(const RationalMoney &o) const {
  return RationalMoney(n_ * o.n_, d_ * o.d_);
}
Money RationalMoney::roundToMoney() const {
  if (n_ < 0)
    throw DomainError(ErrorCode::InvalidMoney, "Money cannot be negative");
  cpp_int r = (n_ * 2 + d_) / (d_ * 2);
  if (r > std::numeric_limits<std::int64_t>::max())
    throw DomainError(ErrorCode::Overflow, "Money overflow");
  return Money::fromKopecks(r.convert_to<std::int64_t>());
}
