package bank;

/** Prowizja: procent od kwoty, ułamki grosza są odrzucane. */
public class PercentFee implements FeePolicy {
    private final int percent;

    public PercentFee(int percent) {
        this.percent = percent;
    }

    @Override
    public Money calculateFee(Money amount) {
        return amount.times(percent).divide(100);
    }

    @Override
    public String toString() {
        return percent + "% kwoty";
    }
}
