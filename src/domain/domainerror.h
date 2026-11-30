#pragma once
#include <stdexcept>
#include <string>
enum class ErrorCode {
  DivisionByZero,
  Overflow,
  InvalidRational,
  InvalidMoney
};
class DomainError : public std::runtime_error {
public:
  DomainError(ErrorCode code, const std::string &message)
      : std::runtime_error(message), code_(code) {}
  ErrorCode code() const noexcept { return code_; }

private:
  ErrorCode code_;
};
