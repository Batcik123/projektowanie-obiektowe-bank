package bank;

/** Do innego banku; odbiorca dostaje pieniądze następnego dnia. */
public class ExternalTransfer extends Transfer {
    public ExternalTransfer(BankAccount source, BankAccount target, Money amount) {
        super(source, target, amount);
        if (source.getOwner().getBank() == target.getOwner().getBank()) {
            throw new BankException("Przelew zewnętrzny działa tylko do innego banku.");
        }
    }

    @Override
    public String getName() {
        return "Przelew zewnętrzny";
    }

    @Override
    public int deliveryDelay() {
        return 1;
    }
}
