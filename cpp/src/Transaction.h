#pragma once

#include <ostream>
#include <string>

#include "Money.h"

// Rodzaj wpisu w historii. enum class: wartości pisze się razem z nazwą typu, np. TransactionType::Fee.
enum class TransactionType { Deposit, Withdrawal, Fee };

std::string label(TransactionType type);  // nazwa po polsku, np. "wpływ"

// Jeden wpis w historii rachunku. Nie ma setterów, więc zapisanego wpisu nie da się zmienić.
class Transaction {
public:
    Transaction(int day, TransactionType kind, const Money& amount, const std::string& description);

    // Konstruktor kopiujący: robi kopię wpisu (razem z tekstem opisu).
    Transaction(const Transaction& other);
    // Konstruktor przenoszący: zabiera tekst opisu ze starego obiektu, zamiast go kopiować.
    Transaction(Transaction&& other);
    // std::sort przestawia obiekty w wektorze, więc potrzebuje też przypisania (a = b).
    Transaction& operator=(const Transaction& other) = default;
    Transaction& operator=(Transaction&& other) = default;

    int getDay() const { return day; }
    TransactionType getKind() const { return kind; }
    const Money& getAmount() const { return amount; }
    const std::string& getDescription() const { return description; }
    bool isIncome() const { return kind == TransactionType::Deposit; }

    friend std::ostream& operator<<(std::ostream& out, const Transaction& transaction);

private:
    int day;
    TransactionType kind;
    Money amount;
    std::string description;
};
