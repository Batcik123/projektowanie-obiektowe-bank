package bank;

import java.util.ArrayList;
import java.util.Comparator;
import java.util.List;
import java.util.function.Predicate;

/** Wspólna część wszystkich rachunków. Klasa abstrakcyjna: nie można utworzyć jej obiektu. */
public abstract class BankAccount {
    private final String number;
    private final Customer owner;
    private final FeePolicy feePolicy;  // kompozycja: rachunek "ma" strategię opłat
    private final Repository<Transaction> history = new Repository<>();
    // private: saldo zmieniają tylko metody deposit i withdraw, także w podklasach.
    private Money balance = Money.ZERO;

    /** protected: konstruktor wywołują tylko podklasy (przez super(...)). */
    protected BankAccount(String number, Customer owner, FeePolicy feePolicy) {
        this.number = number;
        this.owner = owner;
        this.feePolicy = feePolicy;
    }

    public String getNumber() {
        return number;
    }

    public Customer getOwner() {
        return owner;
    }

    public Money getBalance() {
        return balance;
    }

    public List<Transaction> getHistory() {
        return history.getAll();
    }

    /** protected: widoczne dla podklas (np. BusinessAccount wypisuje swoją opłatę). */
    protected FeePolicy getFeePolicy() {
        return feePolicy;
    }

    /** Nazwa rodzaju rachunku. Każda podklasa musi ją podać. */
    public abstract String getTypeName();

    /** Opłata rachunku za wypłatę lub przelew. Liczy ją strategia opłat. */
    public Money calculateFee(Money amount) {
        return feePolicy.calculateFee(amount);
    }

    // --- Przeciążanie metod: kilka wersji deposit i withdraw z różną liczbą parametrów ---

    public void deposit(int day, Money amount) {
        deposit(day, amount, "Wpłata");
    }

    public void deposit(int day, Money amount, String description) {
        if (amount.isZero()) {
            throw new BankException("Kwota musi być większa od zera.");
        }
        balance = balance.plus(amount);
        history.add(new Transaction(day, TransactionType.DEPOSIT, amount, description));
    }

    public Money withdraw(int day, Money amount) {
        return withdraw(day, amount, "Wypłata", Money.ZERO);
    }

    public Money withdraw(int day, Money amount, String description) {
        return withdraw(day, amount, description, Money.ZERO);
    }

    /**
     * Pobiera kwotę, opłatę rachunku i dodatkową opłatę. Zwraca łączną opłatę.
     * Najpierw sprawdzamy, czy starczy pieniędzy, dopiero potem zmieniamy saldo.
     */
    public Money withdraw(int day, Money amount, String description, Money extraFee) {
        if (amount.isZero()) {
            throw new BankException("Kwota musi być większa od zera.");
        }
        Money fee = calculateFee(amount).plus(extraFee);
        Money total = amount.plus(fee);
        if (balance.isLessThan(total)) {
            throw new InsufficientFundsException(
                    "Brak środków. Potrzeba " + total + ", dostępne " + balance + ".");
        }
        balance = balance.minus(total);
        history.add(new Transaction(day, TransactionType.WITHDRAWAL, amount, description));
        if (!fee.isZero()) {
            history.add(new Transaction(day, TransactionType.FEE, fee, "Opłata"));
        }
        return fee;
    }

    /** Operacje na koniec miesiąca. Domyślnie nic; podklasy mogą to zmienić. */
    public void endOfMonth(int day) {
    }

    /** Zwraca wpisy z historii, które spełniają warunek (lambdę). */
    public List<Transaction> findTransactions(Predicate<Transaction> condition) {
        return history.find(condition);
    }

    /** Historia od największej kwoty. Comparator zapisany jako lambda porównuje kwoty metodą compareTo z Money. */
    public List<Transaction> getHistoryByAmount() {
        List<Transaction> sorted = new ArrayList<>(history.getAll());
        Comparator<Transaction> fromLargest = (a, b) -> b.amount().compareTo(a.amount());
        sorted.sort(fromLargest);
        return sorted;
    }

    /** Dane dla osoby, która robi przelew. Bez salda, bo to cudzy rachunek. */
    public String getContactInfo() {
        return number + " | " + owner.getFullName() + " | " + owner.getBank().getName()
                + " | " + getTypeName();
    }

    @Override
    public String toString() {
        return number + " | " + getTypeName() + " | saldo: " + balance;
    }
}
