package bank;

/**
 * Naruszenie reguły biznesowej, pokazywane użytkownikowi.
 * Wyjątek niekontrolowany (RuntimeException): nie trzeba go deklarować w "throws".
 */
public class BankException extends RuntimeException {
    private static final long serialVersionUID = 1L;

    public BankException(String message) {
        super(message);
    }

    /** Wersja z przyczyną: zachowuje pierwotny wyjątek (odpowiednik "raise ... from" w Pythonie). */
    public BankException(String message, Throwable cause) {
        super(message, cause);
    }
}
