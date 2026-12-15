package bank;

/** Brak opłaty (wzorzec Null Object: zamiast null). */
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
