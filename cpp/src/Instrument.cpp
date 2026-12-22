#include "Instrument.h"

#include "Errors.h"

Instrument::Instrument(const std::string& symbol, const std::string& name, const Money& price)
    : symbol(symbol), name(name) {
    setPrice(price);  // przez setter, więc cena jest sprawdzana także tutaj
}

void Instrument::setPrice(const Money& newPrice) {
    // Money nie może być ujemne, więc wystarczy odrzucić zero.
    if (newPrice.isZero()) {
        throw BankError("Cena musi być większa od zera.");
    }
    price = newPrice;
}

std::ostream& operator<<(std::ostream& out, const Instrument& instrument) {
    return out << instrument.symbol << " | " << instrument.name << " | cena: " << instrument.price;
}
