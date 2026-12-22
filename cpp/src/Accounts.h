#pragma once

#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "FeePolicy.h"
#include "Money.h"
#include "Transaction.h"

// Tu wystarczy, że kompilator wie, że takie klasy istnieją: używamy tylko referencji i wskaźników.
// (#include "Customer.h" by nie zadziałał, bo Customer.h sam dołącza ten plik.)
class Customer;
class Instrument;

// Wspólna część wszystkich rachunków. Klasa abstrakcyjna (ma metodę z "= 0").
class BankAccount {
public:
    // virtual: klient usuwa rachunki przez wskaźnik do BankAccount,
    // a dzięki virtual usunie się cały obiekt podklasy (np. razem z portfelem InvestmentAccount).
    virtual ~BankAccount() = default;

    // Rachunku nie wolno skopiować: powstałyby dwa rachunki z tym samym numerem.
    BankAccount(const BankAccount&) = delete;
    BankAccount& operator=(const BankAccount&) = delete;

    const std::string& getNumber() const { return number; }
    Customer& getOwner() const { return owner; }
    Money getBalance() const { return balance; }                    // kopia, nie referencja
    std::vector<Transaction> getHistory() const { return history; }  // kopia

    virtual std::string getTypeName() const = 0;

    Money calculateFee(const Money& amount) const;

    // Argumenty domyślne: tę samą metodę można wywołać z mniejszą liczbą argumentów.
    void deposit(int day, const Money& amount, const std::string& description = "Wpłata");
    Money withdraw(int day, const Money& amount, const std::string& description = "Wypłata",
                   const Money& extraFee = Money(0));

    // Operacje na koniec miesiąca. Tutaj nic nie robi; podklasy mogą to zmienić.
    virtual void endOfMonth(int day);

    // Szablon funkcji: warunek to dowolna lambda, która dla wpisu zwraca true albo false.
    template <typename Condition>
    std::vector<Transaction> findTransactions(Condition condition) const {
        std::vector<Transaction> result;
        for (const Transaction& transaction : history) {
            if (condition(transaction)) {
                result.push_back(transaction);
            }
        }
        return result;
    }

    std::vector<Transaction> getHistoryByAmount() const;
    std::string getContactInfo() const;
    virtual std::string toString() const;

    // operator<< woła wirtualne toString(), więc każdy rodzaj rachunku wypisze się po swojemu.
    friend std::ostream& operator<<(std::ostream& out, const BankAccount& account);

protected:
    // protected: ten konstruktor mogą wołać tylko podklasy. Rachunek dostaje własną strategię opłat.
    BankAccount(const std::string& number, Customer& owner, std::unique_ptr<FeePolicy> feePolicy);
    const FeePolicy& getFeePolicy() const { return *feePolicy; }

private:
    std::string number;
    Customer& owner;                         // referencja: rachunek zawsze ma właściciela
    std::unique_ptr<FeePolicy> feePolicy;    // kompozycja: strategia opłat należy do rachunku
    Money balance;                           // private: zmieniają je tylko deposit i withdraw
    std::vector<Transaction> history;
};

class PersonalAccount final : public BankAccount {
public:
    PersonalAccount(const std::string& number, Customer& owner);
    std::string getTypeName() const override { return "Rachunek osobisty"; }
};

class SavingsAccount final : public BankAccount {
public:
    SavingsAccount(const std::string& number, Customer& owner);
    std::string getTypeName() const override { return "Rachunek oszczędnościowy"; }
    void endOfMonth(int day) override;
};

// Opłatę (feePolicy) wybiera się przy otwieraniu rachunku.
class BusinessAccount final : public BankAccount {
public:
    BusinessAccount(const std::string& number, Customer& owner, std::unique_ptr<FeePolicy> feePolicy);
    std::string getTypeName() const override { return "Rachunek firmowy"; }
    std::string toString() const override;
};

// Rachunek z portfelem, czyli liczbą posiadanych sztuk każdego instrumentu.
class InvestmentAccount final : public BankAccount {
public:
    InvestmentAccount(const std::string& number, Customer& owner);
    std::string getTypeName() const override { return "Rachunek inwestycyjny"; }

    int getQuantity(const Instrument& instrument) const;
    void buy(int day, const Instrument& instrument, int quantity);
    void sell(int day, const Instrument& instrument, int quantity);
    Money getPortfolioValue() const;
    std::string toString() const override;

private:
    struct Holding {
        const Instrument* instrument;  // zwykły wskaźnik: instrument należy do BankSystem, nie do rachunku
        int quantity;
    };
    // map: symbol -> pozycja w portfelu. Mapa trzyma symbole posortowane alfabetycznie.
    std::map<std::string, Holding> portfolio;
};
