#include "Transaction.h"

#include <utility>

#include "Errors.h"

std::string label(TransactionType type) {
    switch (type) {
        case TransactionType::Deposit: return "wpływ";
        case TransactionType::Withdrawal: return "wydatek";
        case TransactionType::Fee: return "opłata";
    }
    return "";
}

Transaction::Transaction(int day, TransactionType kind, const Money& amount,
                         const std::string& description)
    : day(day), kind(kind), amount(amount), description(description) {
    if (day < 1) {
        throw BankError("Dzień musi być liczbą od 1.");
    }
    if (amount.isZero()) {
        throw BankError("Transakcja musi mieć kwotę większą od zera.");
    }
}

Transaction::Transaction(const Transaction& other)
    : day(other.day), kind(other.kind), amount(other.amount), description(other.description) {
}

// std::move: tekst opisu przechodzi do nowego obiektu, a w starym zostaje pusty.
Transaction::Transaction(Transaction&& other)
    : day(other.day), kind(other.kind), amount(other.amount), description(std::move(other.description)) {
}

std::ostream& operator<<(std::ostream& out, const Transaction& transaction) {
    const char* sign = transaction.isIncome() ? "+" : "-";
    return out << "Dzień " << transaction.day << " | " << label(transaction.kind) << " | " << sign
               << transaction.amount << " | " << transaction.description;
}
