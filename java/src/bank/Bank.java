package bank;

import java.util.ArrayList;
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
        List<BankAccount> all = new ArrayList<>();
        for (Customer customer : customers) {
            all.addAll(customer.getAccounts());
        }
        return all;
    }
}
