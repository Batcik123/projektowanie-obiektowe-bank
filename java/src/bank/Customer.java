package bank;

import java.util.ArrayList;
import java.util.List;

/** Klient: numer, imię i nazwisko, bank i lista rachunków. final: po tej klasie nie można dziedziczyć. */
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
        openPersonalAccount();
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

    // --- Otwieranie rachunków. "this" to ten klient: rachunek zapamiętuje swojego właściciela. ---

    public PersonalAccount openPersonalAccount() {
        PersonalAccount account = new PersonalAccount(createAccountNumber(), this);
        accounts.add(account);
        return account;
    }

    public SavingsAccount openSavingsAccount() {
        SavingsAccount account = new SavingsAccount(createAccountNumber(), this);
        accounts.add(account);
        return account;
    }

    public BusinessAccount openBusinessAccount(FeePolicy feePolicy) {
        BusinessAccount account = new BusinessAccount(createAccountNumber(), this, feePolicy);
        accounts.add(account);
        return account;
    }

    public InvestmentAccount openInvestmentAccount() {
        InvestmentAccount account = new InvestmentAccount(createAccountNumber(), this);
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
