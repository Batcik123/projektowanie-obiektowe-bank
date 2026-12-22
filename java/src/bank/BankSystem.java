package bank;

import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/**
 * Łączy wszystkie banki: nadaje numery klientów, wykonuje przelewy i liczy czas.
 *
 * AutoCloseable: obiekt można użyć w try-with-resources, które na końcu samo wywoła close()
 * (jak "with" w Pythonie). Java nie ma destruktorów jak C++, więc sprzątanie robimy w close().
 */
public class BankSystem implements AutoCloseable {
    private static final int MAX_CUSTOMERS = 9999;
    private static final int DAYS_IN_MONTH = 30;

    private final Repository<Bank> banks = new Repository<>();
    private final Repository<Customer> customers = new Repository<>();
    private final Repository<Instrument> instruments = new Repository<>();
    private final Set<String> instrumentSymbols = new HashSet<>();  // symbol może wystąpić tylko raz
    private final Repository<CyclicTransfer> cyclicTransfers = new Repository<>();
    private List<PendingDelivery> pending = new ArrayList<>();
    private int day = 1;
    private boolean closed = false;

    // --- Zamykanie systemu ---

    /** Dostarcza przelewy, które są jeszcze w drodze. Drugie wywołanie nic nie robi. */
    @Override
    public void close() {
        if (closed) {
            return;
        }
        for (PendingDelivery delivery : pending) {
            delivery.transfer().deliver(day);
        }
        pending = new ArrayList<>();
        closed = true;
    }

    private void ensureOpen() {
        if (closed) {
            throw new BankException("System bankowy jest zamknięty.");
        }
    }

    public int getDay() {
        return day;
    }

    // --- Banki i klienci ---

    public Bank addBank(String name) {
        ensureOpen();
        Bank bank = new Bank(name);
        banks.add(bank);
        return bank;
    }

    public List<Bank> getBanks() {
        return banks.getAll();
    }

    public Customer addCustomer(String firstName, String lastName, Bank bank) {
        ensureOpen();
        if (firstName.isEmpty() || lastName.isEmpty()) {
            throw new BankException("Imię i nazwisko nie mogą być puste.");
        }
        if (customers.size() == MAX_CUSTOMERS) {
            throw new BankException("Nie można dodać więcej klientów.");
        }
        Customer customer = new Customer(customers.size() + 1, firstName, lastName, bank);
        customers.add(customer);
        bank.addCustomer(customer);
        return customer;
    }

    public List<Customer> getCustomers() {
        return customers.getAll();
    }

    // --- Przeciążanie metod: ta sama nazwa, różne typy parametrów. Wersję wybiera kompilator. ---

    public Customer getCustomer(int customerId) {
        List<Customer> found = customers.find(customer -> customer.getId() == customerId);
        if (found.isEmpty()) {
            throw new BankException("Nie ma takiego klienta.");
        }
        return found.get(0);
    }

    /** Numer wpisany przez użytkownika, np. "0001". */
    public Customer getCustomer(String text) {
        int customerId;
        try {
            customerId = Integer.parseInt(text.strip());
        } catch (NumberFormatException error) {
            // Zamieniamy błąd Javy na nasz wyjątek z czytelnym komunikatem.
            throw new BankException("Numer klienta musi być liczbą.");
        }
        return getCustomer(customerId);
    }

    public List<BankAccount> getAccounts(Bank bank) {
        return bank.getAccounts();
    }

    public List<BankAccount> getAccounts(Customer customer) {
        return customer.getAccounts();
    }

    public List<BankAccount> getAllAccounts() {
        List<BankAccount> all = new ArrayList<>();
        for (Bank bank : banks) {
            all.addAll(getAccounts(bank));
        }
        return all;
    }

    // --- Instrumenty finansowe ---

    public void addInstrument(Instrument instrument) {
        ensureOpen();
        // Set.add zwraca false, gdy element już był w zbiorze.
        if (!instrumentSymbols.add(instrument.getSymbol())) {
            throw new BankException("Instrument " + instrument.getSymbol() + " już istnieje.");
        }
        instruments.add(instrument);
    }

    public List<Instrument> getInstruments() {
        return instruments.getAll();
    }

    // --- Listy odbiorców ---

    /** Rachunki z tego samego banku, bez rachunku nadawcy. */
    public List<BankAccount> getInternalTargets(BankAccount source) {
        List<BankAccount> targets = new ArrayList<>();
        for (BankAccount account : getAccounts(source.getOwner().getBank())) {
            if (account != source) {
                targets.add(account);
            }
        }
        return targets;
    }

    /** Rachunki z innych banków niż bank nadawcy. */
    public List<BankAccount> getExternalTargets(BankAccount source) {
        List<BankAccount> targets = new ArrayList<>();
        for (BankAccount account : getAllAccounts()) {
            if (account.getOwner().getBank() != source.getOwner().getBank()) {
                targets.add(account);
            }
        }
        return targets;
    }

    /** Rachunki ze wszystkich banków, bez rachunku nadawcy. */
    public List<BankAccount> getAllTargets(BankAccount source) {
        List<BankAccount> targets = new ArrayList<>();
        for (BankAccount account : getAllAccounts()) {
            if (account != source) {
                targets.add(account);
            }
        }
        return targets;
    }

    // --- Przelewy ---

    /**
     * Wykonuje dowolny przelew i zwraca pobraną opłatę.
     * Nie sprawdza rodzaju przelewu: opłatę i opóźnienie podaje sam obiekt (polimorfizm).
     */
    public Money executeTransfer(Transfer transfer) {
        ensureOpen();
        Money fee = transfer.chargeSender(day);
        int delay = transfer.deliveryDelay();
        if (delay == 0) {
            transfer.deliver(day);
        } else {
            pending.add(new PendingDelivery(transfer, day + delay));
        }
        return fee;
    }

    // --- Przelewy cykliczne ---

    /**
     * Zwykły przelew powtarzany co intervalDays dni, pierwszy raz za intervalDays dni.
     * W tym samym banku jest to przelew wewnętrzny, do innego banku zewnętrzny.
     */
    public CyclicTransfer addCyclicTransfer(BankAccount source, BankAccount target, Money amount,
                                            int intervalDays) {
        ensureOpen();
        Transfer transfer;
        if (source.getOwner().getBank() == target.getOwner().getBank()) {
            transfer = new InternalTransfer(source, target, amount);
        } else {
            transfer = new ExternalTransfer(source, target, amount);
        }
        CyclicTransfer cyclic = new CyclicTransfer(transfer, intervalDays, day);
        cyclicTransfers.add(cyclic);
        return cyclic;
    }

    /** Zwraca przelewy cykliczne wysyłane z rachunków tego klienta. */
    public List<CyclicTransfer> getCyclicTransfers(Customer customer) {
        return cyclicTransfers.find(cyclic -> cyclic.getTransfer().getSource().getOwner() == customer);
    }

    public void cancelCyclicTransfer(CyclicTransfer cyclic) {
        cyclicTransfers.remove(cyclic);
    }

    /** Wykonuje jeden przelew cykliczny i zwraca komunikat o wyniku. */
    private String runCyclicTransfer(CyclicTransfer cyclic) {
        // Najpierw nowy termin, żeby po nieudanym przelewie czekać do następnego.
        cyclic.scheduleNext();
        String prefix = "Dzień " + day + ": przelew cykliczny " + cyclic.getTransfer();
        try {
            executeTransfer(cyclic.getTransfer());
        } catch (BankException error) {
            return prefix + " - pominięto: " + error.getMessage();
        }
        return prefix + " - wykonano.";
    }

    // --- Czas ---

    /** Zaczyna nowy dzień i zwraca komunikaty o przelewach cyklicznych. */
    public List<String> nextDay() {
        ensureOpen();
        day++;
        deliverPending();
        List<String> messages = new ArrayList<>();
        for (CyclicTransfer cyclic : cyclicTransfers) {
            if (cyclic.isDue(day)) {
                messages.add(runCyclicTransfer(cyclic));
            }
        }
        if (day % DAYS_IN_MONTH == 0) {
            for (BankAccount account : getAllAccounts()) {
                account.endOfMonth(day);
            }
        }
        return messages;
    }

    /** Dostarcza przelewy, których termin właśnie nadszedł. */
    private void deliverPending() {
        List<PendingDelivery> waiting = new ArrayList<>();
        for (PendingDelivery delivery : pending) {
            if (delivery.day() <= day) {
                delivery.transfer().deliver(day);
            } else {
                waiting.add(delivery);
            }
        }
        pending = waiting;
    }
}
