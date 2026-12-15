package bank;

/** Do dowolnego banku, od razu, za dodatkową opłatą. */
public class InstantTransfer extends Transfer {
    public static final Money FEE = new Money(500);  // 5.00 zł

    public InstantTransfer(BankAccount source, BankAccount target, Money amount) {
        super(source, target, amount);
    }

    @Override
    public String getName() {
        return "Przelew natychmiastowy";
    }

    @Override
    public Money extraFee() {
        return FEE;
    }
}
