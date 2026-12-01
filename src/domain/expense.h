#pragma once
#include "money.h"
#include "period.h"
#include <cstdint>
#include <string>
#include <vector>
struct Tag {
  std::int64_t id{};
  std::string name;
};
struct Expense {
  std::int64_t id{};
  std::string name;
  Money amount = Money::fromKopecks(0);
  Period period = Period::Month;
  bool isActive = true;
  std::vector<Tag> tags;
};
