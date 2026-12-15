package bank;

public class SavingsAccount extends BankAccount {
    private static final int YEARLY_INTEREST_PERCENT = 5;
    private static final int MONTHS_IN_YEAR = 12;

    public SavingsAccount(String number, Customer owner) {
        super(number, owner, new NoFee());
    }

    @Override
    public String getTypeName() {
        return "Rachunek oszczędnościowy";
    }

    /** Kapitalizacja: dopisuje odsetki za miesiąc, czyli 1/12 z 5% salda. */
    @Override
    public void endOfMonth(int day) {
        Money interest = getBalance().times(YEARLY_INTEREST_PERCENT).divide(100 * MONTHS_IN_YEAR);
        if (!interest.isZero()) {
            deposit(day, interest, "Odsetki");
        }
    }
}
