package bank;

/** Brak opłaty: zawsze 0 zł. Dzięki temu każdy rachunek ma jakąś strategię opłat. */
public class NoFee implements FeePolicy {
    @Override
    public Money calculateFee(Money amount) {
        return Money.ZERO;
    }

    @Override
    public String toString() {
        return "brak";
    }
}
