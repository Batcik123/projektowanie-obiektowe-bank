#include "Accounts.h"

#include <algorithm>
#include <utility>

#include "Bank.h"
#include "Customer.h"
#include "Errors.h"
#include "Instrument.h"

const int YEARLY_INTEREST_PERCENT = 5;
const int MONTHS_IN_YEAR = 12;

// --- BankAccount ---

// std::move: strategia opłat przechodzi na własność rachunku.
BankAccount::BankAccount(const std::string& number, Customer& owner,
                         std::unique_ptr<FeePolicy> feePolicy)
    : number(number), owner(owner), feePolicy(std::move(feePolicy)) {
}

Money BankAccount::calculateFee(const Money& amount) const {
    return feePolicy->calculateFee(amount);
}

void BankAccount::deposit(int day, const Money& amount, const std::string& description) {
    if (amount.isZero()) {
        throw BankError("Kwota musi być większa od zera.");
    }
    balance = balance + amount;
    history.push_back(Transaction(day, TransactionType::Deposit, amount, description));
}

Money BankAccount::withdraw(int day, const Money& amount, const std::string& description,
                            const Money& extraFee) {
    // Najpierw sprawdzamy, potem zmieniamy saldo: po błędzie saldo zostaje bez zmian.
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
    history.push_back(Transaction(day, TransactionType::Withdrawal, amount, description));
    if (!fee.isZero()) {
        history.push_back(Transaction(day, TransactionType::Fee, fee, "Opłata"));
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

PersonalAccount::PersonalAccount(const std::string& number, Customer& owner)
    : BankAccount(number, owner, std::make_unique<NoFee>()) {
}

SavingsAccount::SavingsAccount(const std::string& number, Customer& owner)
    : BankAccount(number, owner, std::make_unique<NoFee>()) {
}

void SavingsAccount::endOfMonth(int day) {
    // Odsetki za miesiąc: 1/12 z 5% salda.
    Money interest = getBalance() * YEARLY_INTEREST_PERCENT / (100 * MONTHS_IN_YEAR);
    if (!interest.isZero()) {
        deposit(day, interest, "Odsetki");
    }
}

BusinessAccount::BusinessAccount(const std::string& number, Customer& owner,
                                 std::unique_ptr<FeePolicy> feePolicy)
    : BankAccount(number, owner, std::move(feePolicy)) {
}

std::string BusinessAccount::toString() const {
    return BankAccount::toString() + " | opłata: " + getFeePolicy().describe();
}

InvestmentAccount::InvestmentAccount(const std::string& number, Customer& owner)
    : BankAccount(number, owner, std::make_unique<NoFee>()) {
}

int InvestmentAccount::getQuantity(const Instrument& instrument) const {
    if (portfolio.count(instrument.getSymbol()) == 0) {
        return 0;
    }
    return portfolio.at(instrument.getSymbol()).quantity;
}

void InvestmentAccount::buy(int day, const Instrument& instrument, int quantity) {
    Money cost = instrument.getPrice() * quantity;
    // Gdy brakuje pieniędzy, withdraw zgłasza wyjątek i portfel się nie zmienia.
    withdraw(day, cost, "Zakup " + instrument.getSymbol() + " x " + std::to_string(quantity));
    Holding& holding = portfolio[instrument.getSymbol()];  // gdy symbolu nie ma, [] dodaje wpis z liczbą 0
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
    for (const auto& [symbol, holding] : portfolio) {  // każdy wpis mapy to para: symbol i pozycja
        value = value + holding.instrument->getPrice() * holding.quantity;
    }
    return value;
}

std::string InvestmentAccount::toString() const {
    std::string itemsText;
    for (const auto& [symbol, holding] : portfolio) {
        if (!itemsText.empty()) {
            itemsText += " ";
        }
        itemsText += symbol + " x " + std::to_string(holding.quantity);
    }
    if (itemsText.empty()) {
        itemsText = "pusty";
    }
    Money value = getPortfolioValue();
    return BankAccount::toString() + " | portfel: " + itemsText + " | wartość portfela: "
           + value.toString() + " | razem: " + (getBalance() + value).toString();
}
