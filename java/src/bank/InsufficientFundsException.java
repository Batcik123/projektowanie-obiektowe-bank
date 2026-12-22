package bank;

/** Na rachunku jest za mało środków. Dziedziczy po BankException. */
public class InsufficientFundsException extends BankException {
    // Numer wersji klasy. Bez niego edytor (np. VS Code) pokazuje ostrzeżenie.
    private static final long serialVersionUID = 1L;

    public InsufficientFundsException(String message) {
        super(message);
    }
}
