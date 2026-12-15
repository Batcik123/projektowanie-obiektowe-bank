package bank;

/**
 * Jeden wpis w historii. Rekord: pola są final, a konstruktor, gettery, equals,
 * hashCode i toString generuje kompilator (odpowiednik @dataclass(frozen=True)).
 */
public record Transaction(int day, TransactionType kind, Money amount, String description) {

    /** Konstruktor kompaktowy: sprawdza dane przed przypisaniem pól (odpowiednik __post_init__). */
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
