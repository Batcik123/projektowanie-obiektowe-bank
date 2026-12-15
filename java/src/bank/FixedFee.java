package bank;

/** Stała opłata, niezależna od kwoty. */
public class FixedFee implements FeePolicy {
    private final Money fee;

    public FixedFee(Money fee) {
        this.fee = fee;
    }

    @Override
    public Money calculateFee(Money amount) {
        return fee;
    }

    @Override
    public String toString() {
        return "stała " + fee;
    }
}
