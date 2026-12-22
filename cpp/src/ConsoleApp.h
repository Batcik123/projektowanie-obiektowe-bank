#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "BankSystem.h"

// Menu tekstowe: ekran startowy, panel administratora i panel klienta.
class ConsoleApp {
public:
    ConsoleApp(BankSystem& system) : system(system) {}

    void run();

private:
    // Pozycja menu: tekst i akcja. std::function może przechować dowolną funkcję lub lambdę.
    struct MenuOption {
        std::string label;
        std::function<void()> action;
    };

    void runMenu(const std::function<void()>& printHeader, const std::vector<MenuOption>& options,
                 const std::string& exitLabel);

    // Ekran startowy
    void logIn();
    void registerCustomer();
    void moveTime();

    // Administrator
    void runAdminPanel();
    void changePrice();

    // Klient
    void runCustomerPanel();
    void printCustomerHeader();
    void openAccount();
    std::unique_ptr<FeePolicy> chooseFeePolicy();
    void deposit();
    void withdraw();
    void showHistory();

    // Przelewy
    void runTransfersMenu();
    void internalTransfer();
    void externalTransfer();
    void instantTransfer();
    void send(const std::shared_ptr<Transfer>& transfer);  // wykonuje przelew i wypisuje wynik
    void addCyclicTransfer();
    void showCyclicTransfers();
    void cancelCyclicTransfer();

    // Inwestycje
    void runInvestmentsMenu();
    void printInvestmentsHeader();
    void openInvestmentAccount();
    void buyInstrument();
    void sellInstrument();
    std::vector<InvestmentAccount*> getInvestmentAccounts() const;
    InvestmentAccount& chooseInvestmentAccount();

    // Pobieranie danych
    std::string readText(const std::string& prompt);
    Money readMoney();
    int readNumber(const std::string& prompt, int maximum);
    // Szablon metody: wypisuje ponumerowaną listę i zwraca wybrany element.
    // describe to lambda, która zamienia jeden element na tekst.
    template <typename T, typename Describe>
    T choose(const std::vector<T>& items, Describe describe);
    BankAccount& chooseMyAccount(const std::string& question);
    BankAccount& chooseTarget(const BankSystem::AccountList& targets);

    BankSystem& system;
    Customer* customer = nullptr;  // zalogowany klient; nullptr, gdy nikt nie jest zalogowany
};
