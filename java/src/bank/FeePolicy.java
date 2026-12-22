package bank;

/**
 * Strategia opłat: liczy opłatę za wypłatę lub przelew.
 * Interfejs: każda klasa opłaty (NoFee, FixedFee, PercentFee) musi mieć tę metodę.
 */
public interface FeePolicy {
    Money calculateFee(Money amount);
}
