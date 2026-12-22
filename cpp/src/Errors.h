#pragma once

#include <stdexcept>
#include <string>

// Błąd biznesowy, np. zła kwota. Jego komunikat widzi użytkownik.
class BankError : public std::runtime_error {
public:
    BankError(const std::string& message) : std::runtime_error(message) {}
};

// Na rachunku jest za mało pieniędzy.
class InsufficientFundsError : public BankError {
public:
    InsufficientFundsError(const std::string& message) : BankError(message) {}
};
