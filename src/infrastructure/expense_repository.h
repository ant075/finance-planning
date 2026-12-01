#pragma once
#include "../domain/expense.h"
#include <QSqlDatabase>
#include <QString>
#include <vector>
class ExpenseRepository {
public:
  explicit ExpenseRepository(QSqlDatabase db) : db_(db) {}
  std::vector<Expense> findAll() const;
  std::vector<Expense> findByAllTags(const std::vector<std::int64_t> &) const;
  std::vector<std::int64_t>
  findTagIdsByNames(const std::vector<std::string> &) const;
  std::int64_t create(const Expense &, QString *error = nullptr);
  bool update(const Expense &, QString *error = nullptr);
  bool setActive(std::int64_t id, bool active, QString *error = nullptr);
  void remove(std::int64_t);

private:
  QSqlDatabase db_;
  std::vector<Expense> load(QSqlQuery &) const;
};
