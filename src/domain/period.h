#pragma once
#include <array>
#include <cstdint>
#include <string_view>
enum class Period : std::int16_t {
  Day = 0,
  Week,
  Month,
  TwoMonths,
  Quarter,
  HalfYear,
  Year
};
constexpr std::array<Period, 7> allPeriods = {
    Period::Day,     Period::Week,     Period::Month, Period::TwoMonths,
    Period::Quarter, Period::HalfYear, Period::Year};
constexpr std::string_view periodName(Period p) {
  switch (p) {
  case Period::Day:
    return "day";
  case Period::Week:
    return "week";
  case Period::Month:
    return "month";
  case Period::TwoMonths:
    return "two months";
  case Period::Quarter:
    return "quarter";
  case Period::HalfYear:
    return "half-year";
  case Period::Year:
    return "year";
  }
  return "unknown";
}
