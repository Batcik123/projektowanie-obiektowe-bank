#include "Money.h"

#include <iomanip>
#include <regex>
#include <sstream>

#include "Errors.h"

Money::Money(Grosze grosze) : grosze(grosze) {
    if (grosze < 0) {
        throw BankError("Kwota nie może być ujemna.");
    }
}

Money Money::parse(const std::string& text) {
    // Bez double (liczby z przecinkiem bywają niedokładne): złote i grosze czytamy osobno.
    std::string normalized = text;
    for (char& c : normalized) {
        if (c == ',') {
            c = '.';
        }
    }
    // Od 1 do 7 cyfr złotych, potem opcjonalnie kropka i 1-2 cyfry groszy.
    static const std::regex format("[0-9]{1,7}(\\.[0-9]{1,2})?");
    if (!std::regex_match(normalized, format)) {
        throw BankError("Niepoprawna kwota.");
    }
    std::size_t dot = normalized.find('.');
    Grosze zlote = std::stoll(normalized.substr(0, dot));
    Grosze grosze = 0;
    if (dot != std::string::npos) {
        std::string fraction = normalized.substr(dot + 1) + "0";  // "5" -> "50" groszy
        grosze = std::stoll(fraction.substr(0, 2));
    }
    return Money(zlote * 100 + grosze);
}

Money Money::operator+(const Money& other) const {
    return Money(grosze + other.grosze);
}

Money Money::operator-(const Money& other) const {
    return Money(grosze - other.grosze);
}

Money Money::operator*(long long number) const {
    return Money(grosze * number);
}

Money Money::operator/(long long number) const {
    return Money(grosze / number);
}

std::ostream& operator<<(std::ostream& out, const Money& money) {
    // money.grosze to pole prywatne: wolno je czytać dzięki friend.
    return out << money.grosze / 100 << '.' << std::setw(2) << std::setfill('0')
               << money.grosze % 100 << std::setfill(' ') << " zł";
}

std::string Money::toString() const {
    std::ostringstream out;
    out << *this;
    return out.str();
}
