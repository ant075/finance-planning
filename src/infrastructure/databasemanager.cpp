#include "databasemanager.h"
#include <QFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QDebug>

bool DatabaseManager::open(const DatabaseConfig &c, QString *error) {
  db_ = QSqlDatabase::addDatabase("QPSQL");
  db_.setHostName(QString::fromStdString(c.host));
  db_.setPort(QString::fromStdString(c.port).toInt());
  db_.setDatabaseName(QString::fromStdString(c.name));
  db_.setUserName(QString::fromStdString(c.user));
  db_.setPassword(QString::fromStdString(c.password));
  if (db_.open())
    return true;
  if (error)
    *error = db_.lastError().text();
  return false;
}

bool DatabaseManager::migrate(QString *error) {
  QSqlQuery q(db_);
  if (!q.exec("SELECT to_regclass('public.schema_migrations')")) {
    if (error)
      *error = q.lastError().text();
    return false;
  }
  if (!q.next()) {
    if (error)
      *error = "Cannot inspect schema_migrations";
    return false;
  }
  if (q.value(0).isNull() &&
      !q.exec("CREATE TABLE schema_migrations(version INTEGER PRIMARY KEY, "
              "applied_at TIMESTAMPTZ NOT NULL DEFAULT now())")) {
    if (error)
      *error = q.lastError().text();
    return false;
  }
  const auto applyMigration = [&](int version, const QString &resource) {
    QSqlQuery check(db_);
    check.prepare("SELECT 1 FROM schema_migrations WHERE version=:version");
    check.bindValue(":version", version);
    if (!check.exec()) {
      if (error) *error = check.lastError().text();
      return false;
    }
    if (check.next())
      return true;
    QFile file(resource);
    if (!file.open(QIODevice::ReadOnly)) {
      if (error) *error = file.errorString();
      return false;
    }
    if (!db_.transaction()) {
      if (error) *error = db_.lastError().text();
      return false;
    }
    qInfo() << "Applying migration" << version;
    QSqlQuery migration(db_);
    const bool success = migration.exec("SET LOCAL client_min_messages TO warning") &&
                         migration.exec(QString::fromUtf8(file.readAll())) &&
                         migration.exec("INSERT INTO schema_migrations(version) VALUES(" + QString::number(version) + ")");
    if (!success || !db_.commit()) {
      db_.rollback();
      if (error) *error = migration.lastError().text().isEmpty() ? db_.lastError().text() : migration.lastError().text();
      return false;
    }
    qInfo() << "Migration" << version << "applied";
    return true;
  };
  return applyMigration(1, ":/migrations/0001_init.sql") &&
         applyMigration(2, ":/migrations/0002_add_is_active.sql");
}
