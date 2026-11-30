#pragma once
#include "money.h"
#include <boost/multiprecision/cpp_int.hpp>
#include <string>
class RationalMoney {
public:
  RationalMoney();
  RationalMoney(const boost::multiprecision::cpp_int &,
                const boost::multiprecision::cpp_int &);
  static RationalMoney fromMoney(Money);
  RationalMoney operator+(const RationalMoney &) const;
  RationalMoney operator*(const RationalMoney &) const;
  Money roundToMoney() const;

private:
  boost::multiprecision::cpp_int n_, d_;
  void normalize();
};
