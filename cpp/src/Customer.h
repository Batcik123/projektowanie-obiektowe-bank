#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "Accounts.h"

class Bank;

// Klient: numer, dane, bank i rachunki. Klient jest właścicielem swoich rachunków.
class Customer {
public:
    using AccountList = std::vector<BankAccount*>;  // alias typu: lista rachunków bez własności

    Customer(int id, std::string firstName, std::string lastName, Bank& bank);

    // Rachunki trzymają referencję do klienta, więc klient nie może zmienić adresu:
    // kopiowanie i przenoszenie są zablokowane.
    Customer(const Customer&) = delete;
    Customer& operator=(const Customer&) = delete;

    int getId() const { return id; }
    std::string getFormattedId() const;  // np. "0001"
    std::string getFullName() const { return firstName + " " + lastName; }
    Bank& getBank() const { return bank; }
    AccountList getAccounts() const;

    // Szablon zmiennoargumentowy: tworzy rachunek typu AccountType.
    // Dodatkowe argumenty trafiają do jego konstruktora, np. openAccount<BusinessAccount>(opłata).
    template <typename AccountType, typename... Args>
    AccountType& openAccount(Args&&... args) {
        static_assert(std::is_base_of_v<BankAccount, AccountType>,
                      "Można otworzyć tylko rachunek (podklasę BankAccount).");
        auto account = std::make_unique<AccountType>(createAccountNumber(), *this,
                                                     std::forward<Args>(args)...);
        AccountType& result = *account;
        accounts.push_back(std::move(account));  // własność przechodzi do wektora
        return result;
    }

    friend std::ostream& operator<<(std::ostream& out, const Customer& customer);

private:
    std::string createAccountNumber() const;

    int id;
    std::string firstName;
    std::string lastName;
    Bank& bank;
    std::vector<std::unique_ptr<BankAccount>> accounts;  // kompozycja: rachunki giną razem z klientem
};
