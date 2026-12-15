#pragma once

#include <ostream>
#include <string>

#include "Money.h"

// Rodzaj wpisu w historii. "enum class": wartości nie mieszają się z liczbami ani innymi enumami.
enum class TransactionType { Deposit, Withdrawal, Fee };

std::string label(TransactionType type);

// Jeden wpis w historii. Nie ma setterów, a historia zwraca kopie, więc zapisanego wpisu nie można zmienić.
class Transaction {
public:
    Transaction(int day, TransactionType kind, Money amount, std::string description);

    // Konstruktor kopiujący i przenoszący, napisane jawnie, żeby pokazać różnicę.
    // Kompilator wygenerowałby takie same ("reguła zera"); skoro piszemy je sami,
    // deklarujemy też przypisania ("reguła pięciu"). std::sort potrzebuje przypisania przenoszącego.
    Transaction(const Transaction& other);       // kopiuje opis
    Transaction(Transaction&& other) noexcept;   // przejmuje bufor opisu, bez kopiowania znaków
    Transaction& operator=(const Transaction& other) = default;
    Transaction& operator=(Transaction&& other) noexcept = default;
    ~Transaction() = default;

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
