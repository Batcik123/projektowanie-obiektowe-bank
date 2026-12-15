package bank;

import java.util.ArrayList;
import java.util.List;
import java.util.function.BiFunction;

/**
 * Klient: numer, dane, bank i lista rachunków. Encja: porównywana tożsamością.
 * final: konstruktor przekazuje "this" do openAccount, więc podklasa mogłaby dostać
 * niedokończony obiekt; bez podklas ten problem nie istnieje.
 */
public final class Customer {
    private final int id;
    private final String firstName;
    private final String lastName;
    private final Bank bank;
    private final List<BankAccount> accounts = new ArrayList<>();

    public Customer(int id, String firstName, String lastName, Bank bank) {
        this.id = id;
        this.firstName = firstName;
        this.lastName = lastName;
        this.bank = bank;
        // Każdy nowy klient od razu dostaje rachunek osobisty.
        openAccount(PersonalAccount::new);
    }

    public int getId() {
        return id;
    }

    public String getFullName() {
        return firstName + " " + lastName;
    }

    public Bank getBank() {
        return bank;
    }

    /** Kopia tylko do odczytu, żeby nikt z zewnątrz nie zmienił listy rachunków. */
    public List<BankAccount> getAccounts() {
        return List.copyOf(accounts);
    }

    /**
     * Tworzy rachunek przez podaną "fabrykę": funkcję (numer, właściciel) -> rachunek.
     * Metoda generyczna: zwraca dokładnie ten typ, który tworzy fabryka, np.
     * openAccount(SavingsAccount::new) zwraca SavingsAccount, a
     * openAccount((n, o) -> new BusinessAccount(n, o, fee)) zwraca BusinessAccount.
     */
    public <A extends BankAccount> A openAccount(BiFunction<String, Customer, A> factory) {
        A account = factory.apply(createAccountNumber(), this);
        accounts.add(account);
        return account;
    }

    private String createAccountNumber() {
        // Numer klienta i kolejny numer rachunku, np. 0001-2.
        return String.format("%04d-%d", id, accounts.size() + 1);
    }

    @Override
    public String toString() {
        return String.format("%04d | %s | %s", id, getFullName(), bank.getName());
    }
}
