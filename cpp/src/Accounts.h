#pragma once

#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "FeePolicy.h"
#include "Money.h"
#include "Transaction.h"

// Deklaracje zapowiadające: wystarczą, bo tu używamy tylko referencji i wskaźników do tych klas.
// Pełne #include "Customer.h" dałoby cykl: Customer.h dołącza ten plik.
class Customer;
class Instrument;

// Wspólna część wszystkich rachunków. Klasa abstrakcyjna (ma metodę czysto wirtualną).
class BankAccount {
public:
    // Wirtualny destruktor: Customer usuwa rachunki przez unique_ptr<BankAccount>.
    // Bez "virtual" destruktor podklasy (np. portfel InvestmentAccount) by się nie wykonał.
    virtual ~BankAccount() = default;

    // Rachunek to encja z tożsamością: kopia miałaby ten sam numer i własną historię.
    BankAccount(const BankAccount&) = delete;
    BankAccount& operator=(const BankAccount&) = delete;

    const std::string& getNumber() const { return number; }
    Customer& getOwner() const { return owner; }
    Money getBalance() const { return balance; }                    // kopia, nie referencja
    std::vector<Transaction> getHistory() const { return history; }  // kopia

    virtual std::string getTypeName() const = 0;

    Money calculateFee(const Money& amount) const;

    // Argumenty domyślne: jedna metoda, kilka sposobów wywołania.
    void deposit(int day, const Money& amount, const std::string& description = "Wpłata");
    Money withdraw(int day, const Money& amount, const std::string& description = "Wypłata",
                   const Money& extraFee = Money(0));

    // Operacje na koniec miesiąca. Domyślnie nic; podklasy mogą to zmienić.
    virtual void endOfMonth(int day);

    // Szablon funkcji: warunek to dowolna lambda Transaction -> bool.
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

    // Wypisanie wywołuje wirtualne toString(), więc działa polimorficznie dla każdej podklasy.
    friend std::ostream& operator<<(std::ostream& out, const BankAccount& account);

protected:
    // protected: obiekt tworzą tylko podklasy. Rachunek przejmuje strategię opłat na własność.
    BankAccount(std::string number, Customer& owner, std::unique_ptr<FeePolicy> feePolicy);
    const FeePolicy& getFeePolicy() const { return *feePolicy; }

private:
    std::string number;
    Customer& owner;                         // referencja: rachunek zawsze ma właściciela
    std::unique_ptr<FeePolicy> feePolicy;    // kompozycja: rachunek jest właścicielem strategii
    Money balance;                           // private: zmieniają je tylko deposit i withdraw
    std::vector<Transaction> history;
};

class PersonalAccount final : public BankAccount {
public:
    PersonalAccount(std::string number, Customer& owner);
    std::string getTypeName() const override { return "Rachunek osobisty"; }
};

class SavingsAccount final : public BankAccount {
public:
    SavingsAccount(std::string number, Customer& owner);
    std::string getTypeName() const override { return "Rachunek oszczędnościowy"; }
    void endOfMonth(int day) override;
};

// Opłata (feePolicy) jest wybierana przy otwieraniu rachunku.
class BusinessAccount final : public BankAccount {
public:
    BusinessAccount(std::string number, Customer& owner, std::unique_ptr<FeePolicy> feePolicy);
    std::string getTypeName() const override { return "Rachunek firmowy"; }
    std::string toString() const override;
};

// Rachunek z portfelem, czyli liczbą posiadanych sztuk każdego instrumentu.
class InvestmentAccount final : public BankAccount {
public:
    InvestmentAccount(std::string number, Customer& owner);
    std::string getTypeName() const override { return "Rachunek inwestycyjny"; }

    int getQuantity(const Instrument& instrument) const;
    void buy(int day, const Instrument& instrument, int quantity);
    void sell(int day, const Instrument& instrument, int quantity);
    Money getPortfolioValue() const;
    std::string toString() const override;

private:
    struct Holding {
        const Instrument* instrument;  // wskaźnik bez własności: instrumentem zarządza BankSystem
        int quantity;
    };
    // Klucz to symbol (unikalny w systemie), więc portfel jest uporządkowany alfabetycznie.
    std::map<std::string, Holding> portfolio;
};
