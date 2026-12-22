package bank;

/**
 * Błąd biznesowy (np. zła kwota, brak klienta), którego treść pokazujemy użytkownikowi.
 * Dziedziczy po RuntimeException, więc nie trzeba pisać "throws" przy metodach.
 */
public class BankException extends RuntimeException {
    // Numer wersji klasy. Bez niego edytor (np. VS Code) pokazuje ostrzeżenie.
    private static final long serialVersionUID = 1L;

    public BankException(String message) {
        super(message);
    }
}
