#include "amountconversionservice.h"
RationalMoney AmountConversionService::convert(Money a, Period s,
                                               Period t) const {
  struct Ratio {
    long long n;
    long long d;
  };
  static const Ratio table[7][7] = {
      {{1, 1}, {7, 1}, {30, 1}, {61, 1}, {91, 1}, {182, 1}, {365, 1}},
      {{1, 7}, {1, 1}, {30, 7}, {61, 7}, {91, 7}, {182, 7}, {365, 7}},
      {{1, 30}, {7, 30}, {1, 1}, {2, 1}, {3, 1}, {6, 1}, {12, 1}},
      {{1, 61}, {7, 61}, {1, 2}, {1, 1}, {3, 2}, {3, 1}, {6, 1}},
      {{1, 91}, {7, 91}, {1, 3}, {2, 3}, {1, 1}, {2, 1}, {4, 1}},
      {{1, 182}, {7, 182}, {1, 6}, {1, 3}, {1, 2}, {1, 1}, {2, 1}},
      {{1, 365}, {7, 365}, {1, 12}, {1, 6}, {1, 4}, {1, 2}, {1, 1}}};
  const auto r = table[static_cast<int>(s)][static_cast<int>(t)];
  return RationalMoney::fromMoney(a) * RationalMoney(r.n, r.d);
}
