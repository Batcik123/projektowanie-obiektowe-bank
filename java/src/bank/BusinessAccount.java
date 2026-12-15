package bank;

/** Opłata (feePolicy) jest wybierana przy otwieraniu rachunku. */
public class BusinessAccount extends BankAccount {
    public BusinessAccount(String number, Customer owner, FeePolicy feePolicy) {
        super(number, owner, feePolicy);
    }

    @Override
    public String getTypeName() {
        return "Rachunek firmowy";
    }

    @Override
    public String toString() {
        return super.toString() + " | opłata: " + getFeePolicy();
    }
}
