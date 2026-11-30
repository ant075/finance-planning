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
  if (!q.exec("SELECT 1 FROM schema_migrations WHERE version=1")) {
    if (error)
      *error = q.lastError().text();
    return false;
  }
  if (q.next())
    return true;
  QFile f(":/migrations/0001_init.sql");
  if (!f.open(QIODevice::ReadOnly)) {
    if (error)
      *error = f.errorString();
    return false;
  }
  if (!db_.transaction()) {
    if (error)
      *error = db_.lastError().text();
    return false;
  }
  qInfo() << "Applying migration 1";
  if (!q.exec("SET LOCAL client_min_messages TO warning")) {
    db_.rollback();
    if (error)
      *error = q.lastError().text();
    return false;
  }
  if (!q.exec(QString::fromUtf8(f.readAll())) ||
      !q.exec("INSERT INTO schema_migrations(version) VALUES(1)")) {
    db_.rollback();
    if (error)
      *error = q.lastError().text();
    return false;
  }
  if (!db_.commit()) {
    if (error)
      *error = db_.lastError().text();
    return false;
  }
  qInfo() << "Migration 1 applied";
  return true;
}
