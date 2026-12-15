#include <exception>
#include <iostream>
#include <memory>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#include "BankSystem.h"
#include "ConsoleApp.h"

namespace {

void addSampleData(BankSystem& system) {
    Bank& north = system.addBank("Bank Północny");
    Bank& south = system.addBank("Bank Południowy");

    Customer& jan = system.addCustomer("Jan", "Kowalski", north);
    Customer& anna = system.addCustomer("Anna", "Nowak", north);
    Customer& piotr = system.addCustomer("Piotr", "Zieliński", south);

    // Pierwszy rachunek (osobisty) ma indeks 0. Kwoty w groszach: 100000 = 1000.00 zł
    int day = system.getDay();
    jan.getAccounts()[0]->deposit(day, Money(100000));
    jan.openAccount<SavingsAccount>().deposit(day, Money(500000));
    anna.getAccounts()[0]->deposit(day, Money(200000));
    anna.openAccount<InvestmentAccount>().deposit(day, Money(300000));
    piotr.getAccounts()[0]->deposit(day, Money(300000));
    piotr.openAccount<BusinessAccount>(std::make_unique<FixedFee>(Money(200)))
        .deposit(day, Money(1000000));

    system.addInstrument("ABC", "Akcje ABC", Money(5000));
    system.addInstrument("XYZ", "Fundusz XYZ", Money(12000));
}

}  // namespace

int main() {
#ifdef _WIN32
    // Konsola Windows: polskie znaki w kodowaniu UTF-8 (pliki kompilujemy z /utf-8).
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        // Obiekt na stosie: destruktor ~BankSystem() wywoła close() przy wyjściu z bloku,
        // także gdy poleci wyjątek (RAII).
        BankSystem system;
        addSampleData(system);
        ConsoleApp(system).run();
    } catch (const std::exception& error) {
        std::cout << "\nProgram przerwany: " << error.what() << '\n';
        std::cout << "System bankowy został zamknięty.\n";
        return 1;
    }
    std::cout << "System bankowy został zamknięty.\n";
    return 0;
}
