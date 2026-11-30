#pragma once
#include "period.h"
#include "rationalmoney.h"
class AmountConversionService {
public:
  RationalMoney convert(Money, Period, Period) const;
};
