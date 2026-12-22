#include "Customer.h"

#include <iomanip>
#include <sstream>
#include <utility>

#include "Bank.h"

Customer::Customer(int id, const std::string& firstName, const std::string& lastName, Bank& bank)
    : id(id), firstName(firstName), lastName(lastName), bank(bank) {
    // Każdy nowy klient od razu dostaje rachunek osobisty.
    openPersonalAccount();
}

std::string Customer::getFormattedId() const {
    std::ostringstream text;
    text << std::setw(4) << std::setfill('0') << id;
    return text.str();
}

Customer::AccountList Customer::getAccounts() const {
    AccountList result;
    for (const std::unique_ptr<BankAccount>& account : accounts) {
        result.push_back(account.get());  // get() daje zwykły wskaźnik, rachunek dalej należy do klienta
    }
    return result;
}

// Wszystkie cztery metody działają tak samo: tworzą rachunek (z *this, czyli tym klientem
// jako właścicielem), zapamiętują referencję, oddają rachunek do wektora i zwracają referencję.

PersonalAccount& Customer::openPersonalAccount() {
    auto account = std::make_unique<PersonalAccount>(createAccountNumber(), *this);
    PersonalAccount& result = *account;
    accounts.push_back(std::move(account));  // std::move: własność rachunku przechodzi do wektora
    return result;
}

SavingsAccount& Customer::openSavingsAccount() {
    auto account = std::make_unique<SavingsAccount>(createAccountNumber(), *this);
    SavingsAccount& result = *account;
    accounts.push_back(std::move(account));  // własność przechodzi do wektora
    return result;
}

BusinessAccount& Customer::openBusinessAccount(std::unique_ptr<FeePolicy> feePolicy) {
    auto account =
        std::make_unique<BusinessAccount>(createAccountNumber(), *this, std::move(feePolicy));
    BusinessAccount& result = *account;
    accounts.push_back(std::move(account));  // własność przechodzi do wektora
    return result;
}

InvestmentAccount& Customer::openInvestmentAccount() {
    auto account = std::make_unique<InvestmentAccount>(createAccountNumber(), *this);
    InvestmentAccount& result = *account;
    accounts.push_back(std::move(account));  // własność przechodzi do wektora
    return result;
}

std::string Customer::createAccountNumber() const {
    // Numer klienta i kolejny numer rachunku, np. 0001-2.
    return getFormattedId() + "-" + std::to_string(accounts.size() + 1);
}

std::ostream& operator<<(std::ostream& out, const Customer& customer) {
    return out << customer.getFormattedId() << " | " << customer.getFullName() << " | "
               << customer.bank.getName();
}
