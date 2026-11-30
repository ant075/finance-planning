#pragma once
#include <string>
struct DatabaseConfig {
  std::string host, port, name, user, password;
  static DatabaseConfig fromEnvFile(const std::string &path);
};
