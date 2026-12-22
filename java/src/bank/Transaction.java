package bank;

/**
 * Jeden wpis w historii. Rekord: kompilator sam tworzy konstruktor, gettery, equals,
 * hashCode i toString, a pól nie da się zmienić (podobnie jak @dataclass(frozen=True) w Pythonie).
 */
public record Transaction(int day, TransactionType kind, Money amount, String description) {

    /** Sprawdza dane, zanim zostaną zapisane w polach (jak __post_init__ w Pythonie). */
    public Transaction {
        if (day < 1) {
            throw new BankException("Dzień musi być liczbą od 1.");
        }
        if (amount.isZero()) {
            throw new BankException("Transakcja musi mieć kwotę większą od zera.");
        }
    }

    public boolean isIncome() {
        return kind == TransactionType.DEPOSIT;
    }

    @Override
    public String toString() {
        String sign = isIncome() ? "+" : "-";
        return "Dzień " + day + " | " + kind.getLabel() + " | " + sign + amount + " | " + description;
    }
}
