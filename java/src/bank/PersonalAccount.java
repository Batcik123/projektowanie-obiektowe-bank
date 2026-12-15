package bank;

public class PersonalAccount extends BankAccount {
    public PersonalAccount(String number, Customer owner) {
        super(number, owner, new NoFee());
    }

    @Override
    public String getTypeName() {
        return "Rachunek osobisty";
    }
}
