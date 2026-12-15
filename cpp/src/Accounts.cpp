#include "Accounts.h"

#include <algorithm>
#include <sstream>
#include <utility>

#include "Bank.h"
#include "Customer.h"
#include "Errors.h"
#include "Instrument.h"

namespace {
const int YEARLY_INTEREST_PERCENT = 5;
const int MONTHS_IN_YEAR = 12;
}  // namespace

// --- BankAccount ---

BankAccount::BankAccount(std::string number, Customer& owner, std::unique_ptr<FeePolicy> feePolicy)
    : number(std::move(number)), owner(owner), feePolicy(std::move(feePolicy)) {
}

Money BankAccount::calculateFee(const Money& amount) const {
    return feePolicy->calculateFee(amount);
}

void BankAccount::deposit(int day, const Money& amount, const std::string& description) {
    if (amount.isZero()) {
        throw BankError("Kwota musi być większa od zera.");
    }
    balance = balance + amount;
    history.emplace_back(day, TransactionType::Deposit, amount, description);
}

Money BankAccount::withdraw(int day, const Money& amount, const std::string& description,
                            const Money& extraFee) {
    // Najpierw sprawdzenie, potem zmiana: po wyjątku saldo jest nietknięte.
    if (amount.isZero()) {
        throw BankError("Kwota musi być większa od zera.");
    }
    Money fee = calculateFee(amount) + extraFee;
    Money total = amount + fee;
    if (balance < total) {
        throw InsufficientFundsError("Brak środków. Potrzeba " + total.toString() + ", dostępne "
                                     + balance.toString() + ".");
    }
    balance = balance - total;
    history.emplace_back(day, TransactionType::Withdrawal, amount, description);
    if (!fee.isZero()) {
        history.emplace_back(day, TransactionType::Fee, fee, "Opłata");
    }
    return fee;
}

void BankAccount::endOfMonth(int) {
}

std::vector<Transaction> BankAccount::getHistoryByAmount() const {
    std::vector<Transaction> sorted = history;
    std::sort(sorted.begin(), sorted.end(), [](const Transaction& a, const Transaction& b) {
        return a.getAmount() > b.getAmount();  // od największej kwoty
    });
    return sorted;
}

std::string BankAccount::getContactInfo() const {
    return number + " | " + owner.getFullName() + " | " + owner.getBank().getName() + " | "
           + getTypeName();
}

std::string BankAccount::toString() const {
    return number + " | " + getTypeName() + " | saldo: " + balance.toString();
}

std::ostream& operator<<(std::ostream& out, const BankAccount& account) {
    return out << account.toString();
}

// --- Podklasy ---

PersonalAccount::PersonalAccount(std::string number, Customer& owner)
    : BankAccount(std::move(number), owner, std::make_unique<NoFee>()) {
}

SavingsAccount::SavingsAccount(std::string number, Customer& owner)
    : BankAccount(std::move(number), owner, std::make_unique<NoFee>()) {
}

void SavingsAccount::endOfMonth(int day) {
    // Kapitalizacja: dopisuje odsetki za miesiąc, czyli 1/12 z 5% salda.
    Money interest = getBalance() * YEARLY_INTEREST_PERCENT / (100 * MONTHS_IN_YEAR);
    if (!interest.isZero()) {
        deposit(day, interest, "Odsetki");
    }
}

BusinessAccount::BusinessAccount(std::string number, Customer& owner,
                                 std::unique_ptr<FeePolicy> feePolicy)
    : BankAccount(std::move(number), owner, std::move(feePolicy)) {
}

std::string BusinessAccount::toString() const {
    return BankAccount::toString() + " | opłata: " + getFeePolicy().describe();
}

InvestmentAccount::InvestmentAccount(std::string number, Customer& owner)
    : BankAccount(std::move(number), owner, std::make_unique<NoFee>()) {
}

int InvestmentAccount::getQuantity(const Instrument& instrument) const {
    auto found = portfolio.find(instrument.getSymbol());
    return found == portfolio.end() ? 0 : found->second.quantity;
}

void InvestmentAccount::buy(int day, const Instrument& instrument, int quantity) {
    Money cost = instrument.getPrice() * quantity;
    // Gdy brakuje środków, withdraw zgłasza wyjątek i portfel się nie zmienia.
    withdraw(day, cost, "Zakup " + instrument.getSymbol() + " x " + std::to_string(quantity));
    Holding& holding = portfolio[instrument.getSymbol()];  // tworzy wpis {nullptr, 0}, jeśli go nie ma
    holding.instrument = &instrument;
    holding.quantity += quantity;
}

void InvestmentAccount::sell(int day, const Instrument& instrument, int quantity) {
    int owned = getQuantity(instrument);
    if (owned < quantity) {
        throw BankError("Za mało sztuk w portfelu. Posiadane: " + std::to_string(owned) + ".");
    }
    deposit(day, instrument.getPrice() * quantity,
            "Sprzedaż " + instrument.getSymbol() + " x " + std::to_string(quantity));
    if (owned == quantity) {
        portfolio.erase(instrument.getSymbol());
    } else {
        portfolio[instrument.getSymbol()].quantity = owned - quantity;
    }
}

Money InvestmentAccount::getPortfolioValue() const {
    Money value;
    for (const auto& [symbol, holding] : portfolio) {  // wiązanie strukturalne (C++17)
        value = value + holding.instrument->getPrice() * holding.quantity;
    }
    return value;
}

std::string InvestmentAccount::toString() const {
    std::ostringstream items;
    for (const auto& [symbol, holding] : portfolio) {
        items << (items.tellp() > 0 ? " " : "") << symbol << " x " << holding.quantity;
    }
    std::string itemsText = portfolio.empty() ? "pusty" : items.str();
    Money value = getPortfolioValue();
    return BankAccount::toString() + " | portfel: " + itemsText + " | wartość portfela: "
           + value.toString() + " | razem: " + (getBalance() + value).toString();
}
