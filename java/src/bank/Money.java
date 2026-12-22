package bank;

import java.util.regex.Pattern;

/**
 * Kwota w złotych, zapisana jako liczba groszy (nigdy ujemna).
 *
 * Obiektu nie da się zmienić: pole jest final, nie ma setterów, a każde działanie zwraca nowy obiekt.
 * Java nie ma przeciążania operatorów, więc działania to zwykłe metody: plus, minus, times, divide.
 */
public final class Money implements Comparable<Money> {
    public static final Money ZERO = new Money(0);

    // Dozwolony zapis: do 7 cyfr złotych, potem opcjonalnie kropka i 1-2 cyfry groszy.
    private static final Pattern FORMAT = Pattern.compile("[0-9]{1,7}(\\.[0-9]{1,2})?");

    private final long grosze;

    public Money(long grosze) {
        if (grosze < 0) {
            throw new BankException("Kwota nie może być ujemna.");
        }
        this.grosze = grosze;
    }

    /** Zamienia tekst, np. "12.50" lub "12,50", na obiekt Money. Złote i grosze liczymy osobno. */
    public static Money parse(String text) {
        String normalized = text.strip().replace(',', '.');
        if (!FORMAT.matcher(normalized).matches()) {
            throw new BankException("Niepoprawna kwota.");
        }
        String[] parts = normalized.split("\\.");
        long zlote = Long.parseLong(parts[0]);
        // Dopisujemy "0", żeby np. "12.5" dało 50 groszy, a nie 5.
        long grosze = parts.length == 2 ? Long.parseLong((parts[1] + "0").substring(0, 2)) : 0;
        return new Money(zlote * 100 + grosze);
    }

    public long getGrosze() {
        return grosze;
    }

    public boolean isZero() {
        return grosze == 0;
    }

    // --- Działania na kwotach ---

    public Money plus(Money other) {
        return new Money(grosze + other.grosze);
    }

    /** Gdy wynik byłby ujemny, konstruktor zgłosi wyjątek. */
    public Money minus(Money other) {
        return new Money(grosze - other.grosze);
    }

    public Money times(long number) {
        return new Money(grosze * number);
    }

    /** Dzielenie bez reszty: ułamki grosza są odrzucane. */
    public Money divide(long number) {
        return new Money(grosze / number);
    }

    // --- Porównywanie ---

    /** Comparable: mówi, która kwota jest mniejsza (wynik ujemny), równa (0) albo większa (dodatni). */
    @Override
    public int compareTo(Money other) {
        return Long.compare(grosze, other.grosze);
    }

    public boolean isLessThan(Money other) {
        return compareTo(other) < 0;
    }

    /** Dwie kwoty są równe, gdy mają tyle samo groszy. */
    @Override
    public boolean equals(Object other) {
        if (!(other instanceof Money)) {
            return false;
        }
        Money money = (Money) other;
        return grosze == money.grosze;
    }

    /** Równe kwoty muszą mieć równy hashCode (potrzebne np. w HashSet), więc liczymy go z groszy. */
    @Override
    public int hashCode() {
        return Long.hashCode(grosze);
    }

    @Override
    public String toString() {
        return String.format("%d.%02d zł", grosze / 100, grosze % 100);
    }
}
