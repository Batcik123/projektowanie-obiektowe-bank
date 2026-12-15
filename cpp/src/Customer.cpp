#include "Customer.h"

#include <iomanip>
#include <sstream>

#include "Bank.h"

Customer::Customer(int id, std::string firstName, std::string lastName, Bank& bank)
    : id(id), firstName(std::move(firstName)), lastName(std::move(lastName)), bank(bank) {
    // Każdy nowy klient od razu dostaje rachunek osobisty.
    openAccount<PersonalAccount>();
}

std::string Customer::getFormattedId() const {
    std::ostringstream text;
    text << std::setw(4) << std::setfill('0') << id;
    return text.str();
}

Customer::AccountList Customer::getAccounts() const {
    AccountList result;
    for (const std::unique_ptr<BankAccount>& account : accounts) {
        result.push_back(account.get());
    }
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
