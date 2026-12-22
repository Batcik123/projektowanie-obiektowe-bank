#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "Accounts.h"

class Bank;  // wystarczy, że kompilator wie, że taka klasa istnieje

// Klient: numer, imię i nazwisko, bank i rachunki. Klient jest właścicielem swoich rachunków.
class Customer {
public:
    using AccountList = std::vector<BankAccount*>;  // using: krótsza nazwa typu "lista rachunków"

    Customer(int id, const std::string& firstName, const std::string& lastName, Bank& bank);

    // Klienta nie wolno skopiować: jego rachunki pamiętają, do kogo należą.
    Customer(const Customer&) = delete;
    Customer& operator=(const Customer&) = delete;

    int getId() const { return id; }
    std::string getFormattedId() const;  // np. "0001"
    std::string getFullName() const { return firstName + " " + lastName; }
    Bank& getBank() const { return bank; }
    AccountList getAccounts() const;

    // Każda z tych metod otwiera nowy rachunek i zwraca referencję do niego.
    PersonalAccount& openPersonalAccount();
    SavingsAccount& openSavingsAccount();
    BusinessAccount& openBusinessAccount(std::unique_ptr<FeePolicy> feePolicy);
    InvestmentAccount& openInvestmentAccount();

    friend std::ostream& operator<<(std::ostream& out, const Customer& customer);

private:
    std::string createAccountNumber() const;

    int id;
    std::string firstName;
    std::string lastName;
    Bank& bank;
    std::vector<std::unique_ptr<BankAccount>> accounts;  // kompozycja: rachunki giną razem z klientem
};
