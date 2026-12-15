package bank;

/** Rodzaj wpisu w historii. Wyliczenie w Javie może mieć pola, konstruktor i metody. */
public enum TransactionType {
    DEPOSIT("wpływ"),
    WITHDRAWAL("wydatek"),
    FEE("opłata");

    private final String label;

    TransactionType(String label) {
        this.label = label;
    }

    public String getLabel() {
        return label;
    }
}
