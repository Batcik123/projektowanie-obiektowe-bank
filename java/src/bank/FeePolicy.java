package bank;

/**
 * Strategia naliczania opłaty za wypłatę lub przelew z rachunku.
 * Interfejs z jedną metodą abstrakcyjną: można go też zaimplementować lambdą.
 */
@FunctionalInterface
public interface FeePolicy {
    Money calculateFee(Money amount);
}
