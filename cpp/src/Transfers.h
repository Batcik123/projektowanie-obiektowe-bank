#pragma once

#include <memory>
#include <ostream>
#include <string>

#include "Accounts.h"
#include "Money.h"

// Wspólna część wszystkich przelewów.
// Przebieg (chargeSender, potem deliver) jest wspólny; podklasy zmieniają
// tylko nazwę, dodatkową opłatę, opóźnienie i dodatkowe warunki.
class Transfer {
public:
    virtual ~Transfer() = default;

    BankAccount& getSource() const { return source; }
    BankAccount& getTarget() const { return target; }
    const Money& getAmount() const { return amount; }

    virtual std::string getName() const = 0;                // nazwa widoczna w historii
    virtual Money extraFee() const { return Money(0); }     // doliczana do opłaty rachunku
    virtual int deliveryDelay() const { return 0; }         // po ilu dniach dochodzą pieniądze

    // Metody bez "virtual": podklasy nie zmieniają przebiegu przelewu.
    Money chargeSender(int day);  // pobiera kwotę i opłaty od nadawcy, zwraca opłatę
    void deliver(int day);        // wpłaca odbiorcy samą kwotę

    std::string toString() const;
    friend std::ostream& operator<<(std::ostream& out, const Transfer& transfer);

protected:
    Transfer(BankAccount& source, BankAccount& target, const Money& amount);

private:
    BankAccount& source;
    BankAccount& target;
    Money amount;
};

// Między rachunkami tego samego banku, od razu i bez dodatkowej opłaty.
class InternalTransfer final : public Transfer {
public:
    InternalTransfer(BankAccount& source, BankAccount& target, const Money& amount);
    std::string getName() const override { return "Przelew wewnętrzny"; }
};

// Do innego banku; odbiorca dostaje pieniądze następnego dnia.
class ExternalTransfer final : public Transfer {
public:
    ExternalTransfer(BankAccount& source, BankAccount& target, const Money& amount);
    std::string getName() const override { return "Przelew zewnętrzny"; }
    int deliveryDelay() const override { return 1; }
};

// Do dowolnego banku, od razu, za dodatkową opłatą.
class InstantTransfer final : public Transfer {
public:
    inline static const Money FEE{500};  // 5.00 zł; "inline static": definicja w klasie (C++17)

    // Nie "using Transfer::Transfer": odziedziczony konstruktor byłby nadal protected.
    InstantTransfer(BankAccount& source, BankAccount& target, const Money& amount)
        : Transfer(source, target, amount) {}
    std::string getName() const override { return "Przelew natychmiastowy"; }
    Money extraFee() const override { return FEE; }
};

// Przelew pobrany od nadawcy, który czeka na dostarczenie.
// shared_ptr: ten sam przelew może być jednocześnie w kolejce i w przelewie cyklicznym.
// Gdy przelew cykliczny zostanie anulowany, czekający przelew nadal istnieje.
struct PendingDelivery {
    std::shared_ptr<Transfer> transfer;
    int day;  // dzień, w którym odbiorca dostanie pieniądze
};

// Przelew cykliczny: powtarza dowolny przelew co określoną liczbę dni.
// Kompozycja zamiast dziedziczenia: zawiera obiekt Transfer, więc może powtarzać każdy rodzaj przelewu.
class CyclicTransfer {
public:
    CyclicTransfer(std::shared_ptr<Transfer> transfer, int intervalDays, int currentDay);

    const Transfer& getTransfer() const { return *transfer; }
    int getNextDay() const { return nextDay; }
    bool isDue(int day) const { return day >= nextDay; }

    friend std::ostream& operator<<(std::ostream& out, const CyclicTransfer& cyclic);

private:
    // Klasa zaprzyjaźniona: tylko BankSystem może przesunąć termin i wykonać przelew.
    friend class BankSystem;
    void scheduleNext() { nextDay += intervalDays; }

    std::shared_ptr<Transfer> transfer;
    int intervalDays;
    int nextDay;
};
