#pragma once

#include <stdexcept>
#include <string>

// Naruszenie reguły biznesowej, pokazywane użytkownikowi.
class BankError : public std::runtime_error {
public:
    // Dziedziczymy konstruktory klasy bazowej (BankError("komunikat")).
    using std::runtime_error::runtime_error;
};

// Na rachunku jest za mało środków.
class InsufficientFundsError : public BankError {
public:
    using BankError::BankError;
};
