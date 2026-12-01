#include "expense_repository.h"
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
static Expense readExpense(QSqlQuery &q) {
  Expense e;
  e.id = q.value("id").toLongLong();
  e.name = q.value("name").toString().toStdString();
  e.amount =
      Money::fromDecimalString(q.value("amount").toString().toStdString());
  e.period = static_cast<Period>(q.value("period").toInt());
  e.isActive = q.value("is_active").toBool();
  return e;
}
std::vector<Expense> ExpenseRepository::load(QSqlQuery &q) const {
  std::vector<Expense> out;
  while (q.next()) {
    auto e = readExpense(q);
    QSqlQuery t(db_);
    t.prepare("SELECT t.id,t.name FROM tags t JOIN expense_tags et ON "
              "et.tag_id=t.id WHERE et.expense_id=:id ORDER BY t.name");
    t.bindValue(":id", QVariant::fromValue<qlonglong>(e.id));
    if (t.exec())
      while (t.next()) {
        Tag tag;
        tag.id = t.value(0).toLongLong();
        tag.name = t.value(1).toString().toStdString();
        e.tags.push_back(tag);
      }
    out.push_back(std::move(e));
  }
  return out;
}
std::vector<Expense> ExpenseRepository::findAll() const {
  QSqlQuery q(db_);
  q.exec("SELECT id,name,amount,period,is_active FROM expenses ORDER BY id");
  return load(q);
}
std::vector<Expense>
ExpenseRepository::findByAllTags(const std::vector<std::int64_t> &ids) const {
  if (ids.empty())
    return findAll();
  QStringList marks;
  for (size_t i = 0; i < ids.size(); ++i)
    marks << QString(":t%1").arg(i);
  QSqlQuery q(db_);
  q.prepare(
      "SELECT e.id,e.name,e.amount,e.period,e.is_active FROM expenses e JOIN expense_tags "
      "et ON et.expense_id=e.id WHERE et.tag_id IN (" +
      marks.join(',') +
      ") GROUP BY e.id HAVING COUNT(DISTINCT et.tag_id)=:count ORDER BY e.id");
  for (size_t i = 0; i < ids.size(); ++i)
    q.bindValue(marks[static_cast<int>(i)],
                QVariant::fromValue<qlonglong>(ids[i]));
  q.bindValue(":count", QVariant::fromValue(static_cast<int>(ids.size())));
  q.exec();
  return load(q);
}
std::vector<std::int64_t> ExpenseRepository::findTagIdsByNames(
    const std::vector<std::string> &names) const {
  std::vector<std::int64_t> ids;
  for (const auto &raw : names) {
    const auto name = QString::fromStdString(raw).trimmed();
    if (name.isEmpty())
      continue;
    QSqlQuery q(db_);
    q.prepare("SELECT id FROM tags WHERE lower(name)=lower(:name)");
    q.bindValue(":name", name);
    if (q.exec() && q.next())
      ids.push_back(q.value(0).toLongLong());
  }
  return ids;
}
std::int64_t ExpenseRepository::create(const Expense &e, QString *error) {
  if (!db_.transaction()) {
    if (error)
      *error = db_.lastError().text();
    return 0;
  }
  QSqlQuery q(db_);
  q.prepare("INSERT INTO expenses(name,amount,period,is_active) "
            "VALUES(:name,:amount,:period,:active) RETURNING id");
  q.bindValue(":name", QVariant(QString::fromStdString(e.name)));
  q.bindValue(":amount",
              QVariant(QString::fromStdString(e.amount.toDecimalString())));
  q.bindValue(":period", QVariant::fromValue(static_cast<int>(e.period)));
  q.bindValue(":active", e.isActive);
  if (!q.exec() || !q.next()) {
    if (error)
      *error = q.lastError().text();
    db_.rollback();
    return 0;
  }
  const auto id = q.value(0).toLongLong();
  for (const auto &tag : e.tags) {
    QString name = QString::fromStdString(tag.name).trimmed();
    if (name.isEmpty()) {
      if (error)
        *error = "Пустое имя тега";
      db_.rollback();
      return 0;
    }
    QSqlQuery t(db_);
    t.prepare("INSERT INTO tags(name) VALUES(:name) ON CONFLICT "
              "((lower(name))) DO UPDATE SET name=EXCLUDED.name RETURNING id");
    t.bindValue(":name", name);
    if (!t.exec() || !t.next()) {
      if (error)
        *error = t.lastError().text();
      db_.rollback();
      return 0;
    }
    QSqlQuery link(db_);
    link.prepare(
        "INSERT INTO expense_tags(expense_id,tag_id) VALUES(:expense,:tag)");
    link.bindValue(":expense", QVariant::fromValue<qlonglong>(id));
    link.bindValue(":tag",
                   QVariant::fromValue<qlonglong>(t.value(0).toLongLong()));
    if (!link.exec()) {
      if (error)
        *error = link.lastError().text();
      db_.rollback();
      return 0;
    }
  }
  if (!db_.commit()) {
    if (error)
      *error = db_.lastError().text();
    return 0;
  }
  return id;
}
bool ExpenseRepository::update(const Expense &e, QString *error) {
  if (!db_.transaction()) {
    if (error)
      *error = db_.lastError().text();
    return false;
  }
  QSqlQuery q(db_);
  q.prepare("UPDATE expenses SET name=:name,amount=:amount,period=:period,is_active=:active "
            "WHERE id=:id");
  q.bindValue(":name", QString::fromStdString(e.name));
  q.bindValue(":amount", QString::fromStdString(e.amount.toDecimalString()));
  q.bindValue(":period", static_cast<int>(e.period));
  q.bindValue(":active", e.isActive);
  q.bindValue(":id", QVariant::fromValue<qlonglong>(e.id));
  if (!q.exec()) {
    if (error)
      *error = q.lastError().text();
    db_.rollback();
    return false;
  }
  QSqlQuery del(db_);
  del.prepare("DELETE FROM expense_tags WHERE expense_id=:id");
  del.bindValue(":id", QVariant::fromValue<qlonglong>(e.id));
  if (!del.exec()) {
    if (error)
      *error = del.lastError().text();
    db_.rollback();
    return false;
  }
  for (const auto &tag : e.tags) {
    QString name = QString::fromStdString(tag.name).trimmed();
    QSqlQuery t(db_);
    t.prepare("INSERT INTO tags(name) VALUES(:name) ON CONFLICT "
              "((lower(name))) DO UPDATE SET name=EXCLUDED.name RETURNING id");
    t.bindValue(":name", name);
    if (!t.exec() || !t.next()) {
      if (error)
        *error = t.lastError().text();
      db_.rollback();
      return false;
    }
    QSqlQuery link(db_);
    link.prepare(
        "INSERT INTO expense_tags(expense_id,tag_id) VALUES(:expense,:tag)");
    link.bindValue(":expense", QVariant::fromValue<qlonglong>(e.id));
    link.bindValue(":tag",
                   QVariant::fromValue<qlonglong>(t.value(0).toLongLong()));
    if (!link.exec()) {
      if (error)
        *error = link.lastError().text();
      db_.rollback();
      return false;
    }
  }
  if (!db_.commit()) {
    if (error)
      *error = db_.lastError().text();
    return false;
  }
  return true;
}
bool ExpenseRepository::setActive(std::int64_t id, bool active, QString *error) {
  QSqlQuery q(db_);
  q.prepare("UPDATE expenses SET is_active=:active WHERE id=:id");
  q.bindValue(":active", active);
  q.bindValue(":id", QVariant::fromValue<qlonglong>(id));
  if (q.exec())
    return true;
  if (error)
    *error = q.lastError().text();
  return false;
}
void ExpenseRepository::remove(std::int64_t id) {
  QSqlQuery q(db_);
  q.prepare("DELETE FROM expenses WHERE id=:id");
  q.bindValue(":id", QVariant::fromValue<qlonglong>(id));
  q.exec();
}
