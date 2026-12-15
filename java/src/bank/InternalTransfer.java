package bank;

/** Między rachunkami tego samego banku, od razu i bez dodatkowej opłaty. */
public class InternalTransfer extends Transfer {
    public InternalTransfer(BankAccount source, BankAccount target, Money amount) {
        super(source, target, amount);
        if (source.getOwner().getBank() != target.getOwner().getBank()) {
            throw new BankException("Przelew wewnętrzny działa tylko w jednym banku.");
        }
    }

    @Override
    public String getName() {
        return "Przelew wewnętrzny";
    }
}
