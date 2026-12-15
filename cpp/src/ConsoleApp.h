#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "BankSystem.h"

// Menu tekstowe: ekran startowy, panel administratora i panel klienta.
class ConsoleApp {
public:
    explicit ConsoleApp(BankSystem& system) : system(system) {}

    void run();

    // Sesja klienta: logowanie, panel, wylogowanie (publiczne dla testów).
    void withSession(Customer& loggedIn, const std::function<void()>& panel);
    Customer* getLoggedInCustomer() const { return customer; }

private:
    // Pozycja menu: tekst i akcja. std::function przechowuje dowolną funkcję lub lambdę.
    struct MenuOption {
        std::string label;
        std::function<void()> action;
    };
    using TransferFactory =
        std::function<std::shared_ptr<Transfer>(BankAccount&, BankAccount&, const Money&)>;
    using TargetsGetter = std::function<BankSystem::AccountList(const BankAccount&)>;

    // RAII zamiast finally: konstruktor loguje klienta, destruktor wylogowuje,
    // także gdy panel przerwie wyjątek.
    class CustomerSession {
    public:
        CustomerSession(ConsoleApp& app, Customer& customer);
        ~CustomerSession();
        CustomerSession(const CustomerSession&) = delete;
        CustomerSession& operator=(const CustomerSession&) = delete;

    private:
        ConsoleApp& app;
        Customer& customer;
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
    void makeTransfer(const TransferFactory& create, const TargetsGetter& getTargets);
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
    // Szablony metod: wypisują ponumerowaną listę i zwracają wybrany element.
    template <typename T, typename Describe>
    T choose(const std::vector<T>& items, Describe describe);
    template <typename T>
    T choose(const std::vector<T>& items);
    BankAccount& chooseMyAccount(const std::string& question);
    BankAccount& chooseTarget(const BankSystem::AccountList& targets);

    BankSystem& system;
    Customer* customer = nullptr;  // zalogowany klient; nullptr, gdy nikt nie jest zalogowany
};
