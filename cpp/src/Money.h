#pragma once

#include <ostream>
#include <string>

// Kwota w złotych. Trzymamy ją jako liczbę groszy, która nie może być ujemna.
// Żadna metoda nie zmienia kwoty: każde działanie zwraca nowy obiekt Money.
class Money {
public:
    typedef long long Grosze;  // typedef: druga nazwa dla typu long long

    Money(Grosze grosze = 0);  // argument domyślny: Money() to 0 zł

    // Zamienia tekst, np. "12.50" lub "12,50", na kwotę.
    static Money parse(const std::string& text);

    Grosze getGrosze() const { return grosze; }
    bool isZero() const { return grosze == 0; }

    // --- Przeciążanie operatorów: na kwotach liczymy jak na zwykłych liczbach ---
    Money operator+(const Money& other) const;
    Money operator-(const Money& other) const;  // wynik poniżej zera zgłasza BankError
    Money operator*(long long number) const;
    Money operator/(long long number) const;    // ułamki grosza są odrzucane

    bool operator==(const Money& other) const { return grosze == other.grosze; }
    bool operator!=(const Money& other) const { return grosze != other.grosze; }
    bool operator<(const Money& other) const { return grosze < other.grosze; }
    bool operator>(const Money& other) const { return grosze > other.grosze; }
    bool operator<=(const Money& other) const { return grosze <= other.grosze; }
    bool operator>=(const Money& other) const { return grosze >= other.grosze; }

    // friend: ta funkcja nie jest metodą klasy, ale może czytać prywatne pole grosze.
    // Nie może być metodą, bo po lewej stronie << stoi strumień (np. std::cout), a nie Money.
    friend std::ostream& operator<<(std::ostream& out, const Money& money);

    std::string toString() const;

private:
    Grosze grosze;
};
