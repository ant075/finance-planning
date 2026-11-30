#include "databaseconfig.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>
static std::string trim(std::string s) {
  auto a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
DatabaseConfig DatabaseConfig::fromEnvFile(const std::string &path) {
  std::ifstream in(path);
  if (!in)
    throw std::runtime_error("Cannot open .env: " + path);
  DatabaseConfig c;
  std::string line;
  while (std::getline(in, line)) {
    line = trim(line);
    if (line.empty() || line[0] == '#')
      continue;
    auto p = line.find('=');
    if (p == std::string::npos)
      continue;
    auto k = trim(line.substr(0, p)), v = trim(line.substr(p + 1));
    if (v.size() >= 2 && ((v.front() == '"' && v.back() == '"') ||
                          (v.front() == '\'' && v.back() == '\'')))
      v = v.substr(1, v.size() - 2);
    if (k == "DB_HOST")
      c.host = v;
    else if (k == "DB_PORT")
      c.port = v;
    else if (k == "DB_NAME")
      c.name = v;
    else if (k == "DB_USER")
      c.user = v;
    else if (k == "DB_PASSWORD")
      c.password = v;
  }
  if (c.host.empty() || c.port.empty() || c.name.empty() || c.user.empty())
    throw std::runtime_error(
        ".env must define DB_HOST, DB_PORT, DB_NAME and DB_USER");
  return c;
}
