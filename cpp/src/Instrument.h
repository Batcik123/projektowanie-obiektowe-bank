#pragma once

#include <ostream>
#include <string>

#include "Money.h"

// Instrument finansowy, np. akcje. Cenę może zmienić administrator.
// Encja: obiekty porównywane są adresem, więc nie ma operator==.
class Instrument {
public:
    Instrument(std::string symbol, std::string name, const Money& price);

    const std::string& getSymbol() const { return symbol; }
    const Money& getPrice() const { return price; }
    void setPrice(const Money& newPrice);

    friend std::ostream& operator<<(std::ostream& out, const Instrument& instrument);

private:
    std::string symbol;
    std::string name;
    Money price;
};
