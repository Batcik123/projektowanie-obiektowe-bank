#pragma once

#include <string>

#include "Money.h"

// Strategia naliczania opłaty za wypłatę lub przelew z rachunku.
// Klasa abstrakcyjna: ma metodę czysto wirtualną (= 0), więc nie można utworzyć jej obiektu.
class FeePolicy {
public:
    virtual ~FeePolicy() = default;  // wirtualny destruktor: usuwanie przez wskaźnik do klasy bazowej
    virtual Money calculateFee(const Money& amount) const = 0;
    virtual std::string describe() const = 0;
};

class NoFee final : public FeePolicy {
public:
    Money calculateFee(const Money& amount) const override;
    std::string describe() const override { return "brak"; }
};

// Stała opłata, niezależna od kwoty.
class FixedFee final : public FeePolicy {
public:
    explicit FixedFee(const Money& fee) : fee(fee) {}
    Money calculateFee(const Money& amount) const override;
    std::string describe() const override { return "stała " + fee.toString(); }

private:
    Money fee;
};

// Prowizja: procent od kwoty, ułamki grosza są odrzucane.
class PercentFee final : public FeePolicy {
public:
    explicit PercentFee(int percent) : percent(percent) {}
    Money calculateFee(const Money& amount) const override;
    std::string describe() const override { return std::to_string(percent) + "% kwoty"; }

private:
    int percent;
};
