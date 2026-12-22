#pragma once

#include <string>

#include "Money.h"

// Strategia opłat: liczy opłatę za wypłatę lub przelew z rachunku.
// Klasa abstrakcyjna: ma metody z "= 0", więc nie można utworzyć jej obiektu.
class FeePolicy {
public:
    virtual ~FeePolicy() = default;  // virtual: obiekt usuwany przez wskaźnik do FeePolicy usunie się cały
    virtual Money calculateFee(const Money& amount) const = 0;
    virtual std::string describe() const = 0;
};

class NoFee final : public FeePolicy {
public:
    Money calculateFee(const Money& amount) const override;
    std::string describe() const override { return "brak"; }
};

// Stała opłata, taka sama dla każdej kwoty.
class FixedFee final : public FeePolicy {
public:
    FixedFee(const Money& fee) : fee(fee) {}
    Money calculateFee(const Money& amount) const override;
    std::string describe() const override { return "stała " + fee.toString(); }

private:
    Money fee;
};

// Prowizja: procent od kwoty, ułamki grosza są odrzucane.
class PercentFee final : public FeePolicy {
public:
    PercentFee(int percent) : percent(percent) {}
    Money calculateFee(const Money& amount) const override;
    std::string describe() const override { return std::to_string(percent) + "% kwoty"; }

private:
    int percent;
};
