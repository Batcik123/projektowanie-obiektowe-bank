#pragma once

#include <string>
#include <vector>

#include "Customer.h"

// Jeden bank i jego klienci.
class Bank {
public:
    explicit Bank(std::string name) : name(std::move(name)) {}

    const std::string& getName() const { return name; }
    void addCustomer(Customer& customer) { customers.push_back(&customer); }

    // Rachunki wszystkich klientów tego banku.
    Customer::AccountList getAccounts() const;

private:
    std::string name;
    // Agregacja: bank zna swoich klientów, ale ich nie posiada (właścicielem jest BankSystem).
    std::vector<Customer*> customers;
};
