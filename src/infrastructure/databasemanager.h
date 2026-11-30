#pragma once
#include "databaseconfig.h"
#include <QSqlDatabase>
class DatabaseManager {
public:
  bool open(const DatabaseConfig &, QString *error = nullptr);
  bool migrate(QString *error = nullptr);
  QSqlDatabase database() const { return db_; }

private:
  QSqlDatabase db_;
};
