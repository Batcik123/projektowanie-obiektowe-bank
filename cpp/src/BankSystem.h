#pragma once

#include <memory>
#include <set>
#include <string>
#include <vector>

#include "Accounts.h"
#include "Bank.h"
#include "Customer.h"
#include "Instrument.h"
#include "Money.h"
#include "Repository.h"
#include "Transfers.h"

// Łączy wszystkie banki: nadaje numery klientom, wykonuje przelewy i liczy dni.
class BankSystem {
public:
    using AccountList = Customer::AccountList;

    static const int MAX_CUSTOMERS = 9999;
    static const int DAYS_IN_MONTH = 30;

    BankSystem() = default;
    ~BankSystem();  // destruktor: przy usuwaniu systemu sam wywołuje close()

    // Systemu nie wolno skopiować.
    BankSystem(const BankSystem&) = delete;
    BankSystem& operator=(const BankSystem&) = delete;

    // Dostarcza przelewy, które są jeszcze w drodze. Drugie wywołanie nic nie robi.
    void close();
    int getDay() const { return day; }

    // --- Banki i klienci ---
    Bank& addBank(const std::string& name);
    std::vector<Bank*> getBanks() const { return banks.getAll(); }
    Customer& addCustomer(const std::string& firstName, const std::string& lastName, Bank& bank);
    std::vector<Customer*> getCustomers() const { return customers.getAll(); }

    // Przeciążanie metod: ta sama nazwa, a kompilator wybiera wersję po typie argumentu.
    Customer& getCustomer(int id) const;
    Customer& getCustomer(const std::string& text) const;  // numer wpisany przez użytkownika, np. "0001"

    AccountList getAccounts(const Bank& bank) const { return bank.getAccounts(); }
    AccountList getAccounts(const Customer& customer) const { return customer.getAccounts(); }
    AccountList getAllAccounts() const;

    // --- Instrumenty finansowe ---
    Instrument& addInstrument(const std::string& symbol, const std::string& name, const Money& price);
    std::vector<Instrument*> getInstruments() const { return instruments.getAll(); }

    // --- Listy odbiorców ---
    AccountList getInternalTargets(const BankAccount& source) const;  // ten sam bank, bez nadawcy
    AccountList getExternalTargets(const BankAccount& source) const;  // inne banki
    AccountList getAllTargets(const BankAccount& source) const;       // wszystkie, bez nadawcy

    // --- Przelewy ---
    // Wykonuje dowolny przelew i zwraca opłatę. Opłatę i opóźnienie podaje sam przelew (polimorfizm).
    Money executeTransfer(const std::shared_ptr<Transfer>& transfer);

    CyclicTransfer& addCyclicTransfer(BankAccount& source, BankAccount& target, const Money& amount,
                                      int intervalDays);
    std::vector<CyclicTransfer*> getCyclicTransfers(const Customer& customer) const;
    void cancelCyclicTransfer(const CyclicTransfer& cyclic) { cyclicTransfers.remove(cyclic); }

    // --- Czas ---
    // Zaczyna nowy dzień i zwraca komunikaty o przelewach cyklicznych.
    std::vector<std::string> nextDay();

private:
    void ensureOpen() const;
    std::string runCyclicTransfer(CyclicTransfer& cyclic);
    void deliverPending();

    // Kolejność pól ma znaczenie: przy usuwaniu systemu pola znikają od ostatniego,
    // więc przelewy znikają przed rachunkami, na które wskazują.
    Repository<Bank> banks;
    Repository<Customer> customers;
    Repository<Instrument> instruments;
    std::set<std::string> instrumentSymbols;  // zbiór: każdy symbol może wystąpić tylko raz
    std::vector<PendingDelivery> pending;      // przelewy w drodze
    Repository<CyclicTransfer> cyclicTransfers;
    int day = 1;
    bool closed = false;
};
