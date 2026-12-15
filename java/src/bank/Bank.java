package bank;

import java.util.List;

/** Jeden bank i jego klienci. */
public class Bank {
    private final String name;
    private final Repository<Customer> customers = new Repository<>();

    public Bank(String name) {
        this.name = name;
    }

    public String getName() {
        return name;
    }

    public void addCustomer(Customer customer) {
        customers.add(customer);
    }

    /** Zwraca rachunki wszystkich klientów tego banku. */
    public List<BankAccount> getAccounts() {
        return customers.getAll().stream()
                .flatMap(customer -> customer.getAccounts().stream())
                .toList();
    }
}
