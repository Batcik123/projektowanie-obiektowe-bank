package bank;

/**
 * Wspólna część wszystkich przelewów.
 *
 * Przebieg (chargeSender, potem deliver) jest wspólny; podklasy zmieniają
 * tylko nazwę, dodatkową opłatę, opóźnienie i dodatkowe warunki.
 */
public abstract class Transfer {
    private final BankAccount source;
    private final BankAccount target;
    private final Money amount;

    protected Transfer(BankAccount source, BankAccount target, Money amount) {
        if (source == target) {
            throw new BankException("Rachunki muszą być różne.");
        }
        if (amount.isZero()) {
            throw new BankException("Kwota musi być większa od zera.");
        }
        this.source = source;
        this.target = target;
        this.amount = amount;
    }

    public BankAccount getSource() {
        return source;
    }

    public BankAccount getTarget() {
        return target;
    }

    public Money getAmount() {
        return amount;
    }

    /** Nazwa rodzaju przelewu, widoczna w historii. */
    public abstract String getName();

    /** Opłata za rodzaj przelewu, doliczana do opłaty rachunku. */
    public Money extraFee() {
        return Money.ZERO;
    }

    /** Po ilu dniach odbiorca dostaje pieniądze. 0 = od razu. */
    public int deliveryDelay() {
        return 0;
    }

    /**
     * Pobiera od nadawcy kwotę i opłaty. Zwraca łączną opłatę.
     * final: podklasy nie mogą zmienić tego przebiegu, tylko jego szczegóły.
     */
    public final Money chargeSender(int day) {
        String description = getName() + " do: " + target.getNumber() + " " + target.getOwner().getFullName();
        return source.withdraw(day, amount, description, extraFee());
    }

    /** Wpłaca odbiorcy samą kwotę, bez opłat. */
    public final void deliver(int day) {
        String description = getName() + " od: " + source.getNumber() + " " + source.getOwner().getFullName();
        target.deposit(day, amount, description);
    }

    @Override
    public String toString() {
        return getName() + ": " + amount + " z " + source.getNumber()
                + " do " + target.getNumber() + " " + target.getOwner().getFullName();
    }
}
