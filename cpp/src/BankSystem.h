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

// Łączy wszystkie banki: nadaje numery klientów, wykonuje przelewy i liczy czas.
class BankSystem {
public:
    using AccountList = Customer::AccountList;

    static const int MAX_CUSTOMERS = 9999;
    static const int DAYS_IN_MONTH = 30;

    BankSystem() = default;
    // RAII: destruktor wywołuje się sam przy wyjściu z zakresu, także po wyjątku.
    ~BankSystem();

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

    // Przeciążanie metod: kompilator wybiera wersję według typu argumentu.
    Customer& getCustomer(int id) const;
    Customer& getCustomer(const std::string& text) const;  // numer wpisany przez użytkownika, np. "0001"
    Customer& getCustomer(const char* text) const { return getCustomer(std::string(text)); }
    // bool zamieniłby się niejawnie na int i zwrócił klienta nr 1. "= delete" zamienia to w błąd kompilacji.
    Customer& getCustomer(bool) const = delete;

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
    // Wykonuje dowolny przelew i zwraca opłatę. Opłatę i opóźnienie podaje sam obiekt (polimorfizm).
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

    // Kolejność pól ma znaczenie: pola są niszczone od ostatniego do pierwszego,
    // więc przelewy znikają przed rachunkami, do których mają referencje.
    Repository<Bank> banks;
    Repository<Customer> customers;
    Repository<Instrument> instruments;
    std::set<std::string> instrumentSymbols;  // zbiór: symbol może wystąpić tylko raz
    std::vector<PendingDelivery> pending;
    Repository<CyclicTransfer> cyclicTransfers;
    int day = 1;
    bool closed = false;
};
