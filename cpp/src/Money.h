#pragma once

#include <iosfwd>
#include <string>

// Kwota w złotych, przechowywana jako nieujemna liczba całkowita groszy.
// Typ wartościowy: nie ma metod zmieniających pole, każde działanie zwraca nowy obiekt.
// Przypisanie (a = b) kopiuje całą wartość, tak jak dla int, więc reguła "kwota >= 0" zawsze obowiązuje.
class Money {
public:
    typedef long long Grosze;  // typedef: nazwa typu liczby groszy

    // explicit: Money nie powstanie niejawnie z liczby (np. przy porównaniu money == 5).
    explicit Money(Grosze grosze = 0);

    // Zamienia tekst, np. "12.50" lub "12,50", na obiekt Money.
    static Money parse(const std::string& text);

    Grosze getGrosze() const { return grosze; }
    bool isZero() const { return grosze == 0; }

    // --- Przeciążanie operatorów ---
    Money operator+(const Money& other) const;
    Money operator-(const Money& other) const;  // wynik ujemny zgłasza BankError
    Money operator*(long long number) const;
    Money operator/(long long number) const;    // dzielenie bez reszty: ułamki grosza są odrzucane

    bool operator==(const Money& other) const { return grosze == other.grosze; }
    bool operator!=(const Money& other) const { return !(*this == other); }
    bool operator<(const Money& other) const { return grosze < other.grosze; }
    bool operator>(const Money& other) const { return other < *this; }
    bool operator<=(const Money& other) const { return !(other < *this); }
    bool operator>=(const Money& other) const { return !(*this < other); }

    // Funkcja zaprzyjaźniona: nie jest metodą klasy, ale ma dostęp do pola prywatnego.
    // Musi być funkcją zewnętrzną, bo po lewej stronie << stoi strumień, a nie Money.
    friend std::ostream& operator<<(std::ostream& out, const Money& money);

    std::string toString() const;

private:
    Grosze grosze;
};
