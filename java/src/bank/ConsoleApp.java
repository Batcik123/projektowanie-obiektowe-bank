package bank;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Scanner;
import java.util.function.Function;

/** Menu tekstowe: ekran startowy, panel administratora i panel klienta. */
public class ConsoleApp {
    /** Pozycja menu: tekst i akcja do wykonania. Runnable to lambda bez argumentów i bez wyniku. */
    private record MenuOption(String label, Runnable action) {
    }

    private static final List<FeePolicy> BUSINESS_FEE_POLICIES =
            List.of(new FixedFee(new Money(200)), new PercentFee(1));

    private final BankSystem system;
    private final Scanner scanner = new Scanner(System.in, StandardCharsets.UTF_8);
    private Customer customer;  // zalogowany klient, null gdy nikt nie jest zalogowany

    public ConsoleApp(BankSystem system) {
        this.system = system;
    }

    /** Wyświetla menu, aż użytkownik wybierze 0. */
    private void runMenu(Runnable printHeader, List<MenuOption> options, String exitLabel) {
        String choice = "";
        while (!choice.equals("0")) {
            System.out.println();
            printHeader.run();
            for (int i = 0; i < options.size(); i++) {
                System.out.println((i + 1) + ". " + options.get(i).label());
            }
            System.out.println("0. " + exitLabel);
            choice = readText("Wybór: ");
            try {
                if (!choice.equals("0")) {
                    getByNumber(options, choice).action().run();
                }
            } catch (BankException error) {
                System.out.println("Błąd: " + error.getMessage());
            }
        }
    }

    // --- Ekran startowy ---

    public void run() {
        List<MenuOption> options = List.of(
                new MenuOption("Zaloguj się (wybierz klienta)", () -> logIn()),
                new MenuOption("Zostań nowym klientem", () -> register()),
                new MenuOption("Przesuń czas", () -> moveTime()),
                new MenuOption("Panel administratora", () -> runAdminPanel()));
        runMenu(() -> System.out.println("=== WITAMY | dzień " + system.getDay() + " ==="),
                options, "Zamknij program");
    }

    private void logIn() {
        printList(system.getCustomers());
        // getCustomer jest przeciążone: tu kompilator wybiera wersję dla String.
        Customer chosen = system.getCustomer(readText("Numer klienta (np. 0001): "));
        customer = chosen;
        runCustomerPanel();
        customer = null;
        System.out.println("Wylogowano: " + chosen.getFullName());
    }

    private void register() {
        String firstName = readText("Imię: ");
        String lastName = readText("Nazwisko: ");
        System.out.println("Wybierz bank:");
        Bank bank = choose(system.getBanks(), b -> b.getName());
        Customer created = system.addCustomer(firstName, lastName, bank);
        System.out.println("Konto klienta utworzone. Masz już rachunek osobisty.");
        customer = created;
        runCustomerPanel();
        customer = null;
        System.out.println("Wylogowano: " + created.getFullName());
    }

    private void moveTime() {
        int days = readNumber("O ile dni", 365);
        for (int i = 0; i < days; i++) {
            for (String message : system.nextDay()) {
                System.out.println(message);
            }
        }
    }

    // --- Panel administratora ---

    private void runAdminPanel() {
        List<MenuOption> options = List.of(new MenuOption("Zmień cenę instrumentu", () -> changePrice()));
        runMenu(() -> {
            System.out.println("=== ADMINISTRATOR ===");
            printList(system.getInstruments());
        }, options, "Wyloguj się");
    }

    private void changePrice() {
        System.out.println("Cenę którego instrumentu zmienić?");
        Instrument instrument = choose(system.getInstruments(), i -> i.toString());
        instrument.setPrice(Money.parse(readText("Nowa cena: ")));
        System.out.println("Zmieniono: " + instrument);
    }

    // --- Panel klienta ---

    private void runCustomerPanel() {
        List<MenuOption> options = List.of(
                new MenuOption("Otwórz kolejny rachunek", () -> openAccount()),
                new MenuOption("Wpłata", () -> deposit()),
                new MenuOption("Wypłata", () -> withdraw()),
                new MenuOption("Przelewy", () -> runTransfersMenu()),
                new MenuOption("Historia rachunku", () -> showHistory()),
                new MenuOption("Inwestycje", () -> runInvestmentsMenu()));
        runMenu(() -> printCustomerHeader(), options, "Wyloguj się");
    }

    private void printCustomerHeader() {
        System.out.println("=== " + customer + " ===");
        printList(customer.getAccounts());
        System.out.println();
    }

    private void openAccount() {
        System.out.println("1. Osobisty");
        System.out.println("2. Oszczędnościowy (5% rocznie)");
        System.out.println("3. Firmowy");
        String choice = readText("Rodzaj rachunku: ");
        BankAccount account;
        if (choice.equals("1")) {
            account = customer.openPersonalAccount();
        } else if (choice.equals("2")) {
            account = customer.openSavingsAccount();
        } else if (choice.equals("3")) {
            account = customer.openBusinessAccount(chooseFeePolicy());
        } else {
            throw new BankException("Nie ma takiego rodzaju rachunku.");
        }
        System.out.println("Otwarto: " + account);
    }

    private FeePolicy chooseFeePolicy() {
        System.out.println("Opłata za każdą wypłatę i przelew:");
        return choose(BUSINESS_FEE_POLICIES, fee -> fee.toString());
    }

    private void deposit() {
        BankAccount account = chooseMyAccount("Na który rachunek?");
        Money amount = readMoney();
        account.deposit(system.getDay(), amount);
        System.out.println("Wpłacono " + amount + ".");
    }

    private void withdraw() {
        BankAccount account = chooseMyAccount("Z którego rachunku?");
        Money amount = readMoney();
        Money fee = account.withdraw(system.getDay(), amount);
        System.out.println("Wypłacono " + amount + ".");
        printFee(fee);
    }

    private void showHistory() {
        BankAccount account = chooseMyAccount("Historia którego rachunku?");
        System.out.println("1. Wszystko");
        System.out.println("2. Tylko wpływy");
        System.out.println("3. Tylko wydatki");
        System.out.println("4. Od największej kwoty");
        String view = readText("Widok: ");
        List<Transaction> transactions;
        if (view.equals("1")) {
            transactions = account.getHistory();
        } else if (view.equals("2")) {
            transactions = account.findTransactions(t -> t.isIncome());
        } else if (view.equals("3")) {
            transactions = account.findTransactions(t -> !t.isIncome());
        } else if (view.equals("4")) {
            transactions = account.getHistoryByAmount();
        } else {
            throw new BankException("Nie ma takiego widoku.");
        }
        printList(transactions);
    }

    // --- Przelewy ---

    private void runTransfersMenu() {
        List<MenuOption> options = List.of(
                new MenuOption("Wewnętrzny (w moim banku, od razu)", () -> internalTransfer()),
                new MenuOption("Zewnętrzny (inne banki, następnego dnia)", () -> externalTransfer()),
                new MenuOption("Natychmiastowy (wszystkie banki, od razu, opłata " + InstantTransfer.FEE + ")",
                        () -> instantTransfer()),
                new MenuOption("Ustaw przelew cykliczny", () -> addCyclicTransfer()),
                new MenuOption("Moje przelewy cykliczne", () -> showCyclicTransfers()),
                new MenuOption("Anuluj przelew cykliczny", () -> cancelCyclicTransfer()));
        runMenu(() -> System.out.println("=== PRZELEWY ==="), options, "Wróć");
    }

    private void internalTransfer() {
        BankAccount source = chooseMyAccount("Z którego rachunku?");
        BankAccount target = chooseTarget(system.getInternalTargets(source));
        Money amount = readMoney();
        send(new InternalTransfer(source, target, amount));
    }

    private void externalTransfer() {
        BankAccount source = chooseMyAccount("Z którego rachunku?");
        BankAccount target = chooseTarget(system.getExternalTargets(source));
        Money amount = readMoney();
        send(new ExternalTransfer(source, target, amount));
    }

    private void instantTransfer() {
        BankAccount source = chooseMyAccount("Z którego rachunku?");
        BankAccount target = chooseTarget(system.getAllTargets(source));
        Money amount = readMoney();
        send(new InstantTransfer(source, target, amount));
    }

    /** Wysyła przelew dowolnego rodzaju i wypisuje wynik. Działa dla każdej podklasy Transfer (polimorfizm). */
    private void send(Transfer transfer) {
        Money fee = system.executeTransfer(transfer);
        System.out.println("Wysłano " + transfer.getAmount() + " do: " + transfer.getTarget().getContactInfo());
        System.out.println("Twój rachunek: " + transfer.getSource());
        printFee(fee);
        if (transfer.deliveryDelay() > 0) {
            System.out.println("Odbiorca dostanie pieniądze za " + transfer.deliveryDelay() + " dni.");
        }
    }

    private void addCyclicTransfer() {
        BankAccount source = chooseMyAccount("Z którego rachunku?");
        BankAccount target = chooseTarget(system.getAllTargets(source));
        Money amount = readMoney();
        int intervalDays = readNumber("Co ile dni", 365);
        CyclicTransfer cyclic = system.addCyclicTransfer(source, target, amount, intervalDays);
        System.out.println("Ustawiono: " + cyclic);
    }

    private void showCyclicTransfers() {
        printList(system.getCyclicTransfers(customer));
    }

    private void cancelCyclicTransfer() {
        System.out.println("Który przelew anulować?");
        CyclicTransfer cyclic = choose(system.getCyclicTransfers(customer), c -> c.toString());
        system.cancelCyclicTransfer(cyclic);
        System.out.println("Anulowano: " + cyclic);
    }

    // --- Inwestycje ---

    private void runInvestmentsMenu() {
        List<MenuOption> options = List.of(
                new MenuOption("Kup instrument", () -> buyInstrument()),
                new MenuOption("Sprzedaj instrument", () -> sellInstrument()),
                new MenuOption("Otwórz rachunek inwestycyjny", () -> openInvestmentAccount()));
        runMenu(() -> printInvestmentsHeader(), options, "Wróć");
    }

    private void printInvestmentsHeader() {
        System.out.println("=== INWESTYCJE ===");
        System.out.println("Moje rachunki inwestycyjne:");
        printList(getInvestmentAccounts());
        System.out.println("Aktualne ceny:");
        printList(system.getInstruments());
        System.out.println();
    }

    private void openInvestmentAccount() {
        System.out.println("Otwarto: " + customer.openInvestmentAccount());
    }

    private void buyInstrument() {
        InvestmentAccount account = chooseInvestmentAccount();
        System.out.println("Co kupić?");
        Instrument instrument = choose(system.getInstruments(), i -> i.toString());
        int quantity = readNumber("Liczba sztuk", 10000);
        account.buy(system.getDay(), instrument, quantity);
        System.out.println("Kupiono " + instrument.getSymbol() + " x " + quantity + ".");
    }

    private void sellInstrument() {
        InvestmentAccount account = chooseInvestmentAccount();
        List<Instrument> owned = new ArrayList<>();
        for (Instrument instrument : system.getInstruments()) {
            if (account.getQuantity(instrument) > 0) {
                owned.add(instrument);
            }
        }
        if (owned.isEmpty()) {
            throw new BankException("Portfel jest pusty.");
        }
        System.out.println("Co sprzedać?");
        Instrument instrument = choose(owned, i -> i + " | posiadane: " + account.getQuantity(i));
        int quantity = readNumber("Liczba sztuk", 10000);
        account.sell(system.getDay(), instrument, quantity);
        System.out.println("Sprzedano " + instrument.getSymbol() + " x " + quantity + ".");
    }

    private List<InvestmentAccount> getInvestmentAccounts() {
        List<InvestmentAccount> result = new ArrayList<>();
        for (BankAccount account : customer.getAccounts()) {
            // instanceof sprawdza, czy to rachunek inwestycyjny; potem rzutujemy go na ten typ.
            if (account instanceof InvestmentAccount) {
                result.add((InvestmentAccount) account);
            }
        }
        return result;
    }

    private InvestmentAccount chooseInvestmentAccount() {
        List<InvestmentAccount> accounts = getInvestmentAccounts();
        if (accounts.isEmpty()) {
            throw new BankException("Najpierw otwórz rachunek inwestycyjny.");
        }
        System.out.println("Który rachunek inwestycyjny?");
        return choose(accounts, a -> a.toString());
    }

    // --- Pobieranie danych ---

    private String readText(String prompt) {
        System.out.print(prompt);
        return scanner.nextLine().strip();
    }

    private Money readMoney() {
        return Money.parse(readText("Kwota: "));
    }

    /** Pobiera liczbę całkowitą od 1 do maximum. */
    private int readNumber(String prompt, int maximum) {
        String text = readText(prompt + " (1-" + maximum + "): ");
        int number;
        try {
            number = Integer.parseInt(text);
        } catch (NumberFormatException error) {
            throw new BankException("Podaj liczbę od 1 do " + maximum + ".");
        }
        if (number < 1 || number > maximum) {
            throw new BankException("Podaj liczbę od 1 do " + maximum + ".");
        }
        return number;
    }

    /** Zwraca element listy o podanym numerze. Numery zaczynają się od 1. Metoda generyczna. */
    private <T> T getByNumber(List<T> items, String text) {
        try {
            int number = Integer.parseInt(text);
            if (number >= 1 && number <= items.size()) {
                return items.get(number - 1);
            }
        } catch (NumberFormatException error) {
            // tekst, który nie jest liczbą, traktujemy tak samo jak numer spoza listy
        }
        throw new BankException("Nie ma takiego numeru na liście.");
    }

    /** Wypisuje ponumerowaną listę i zwraca wybrany element. Metoda generyczna: działa dla listy dowolnego typu. */
    private <T> T choose(List<T> items, Function<T, String> describe) {
        if (items.isEmpty()) {
            throw new BankException("Lista jest pusta.");
        }
        for (int i = 0; i < items.size(); i++) {
            System.out.println("  " + (i + 1) + ". " + describe.apply(items.get(i)));
        }
        return getByNumber(items, readText("Numer z listy: "));
    }

    private BankAccount chooseMyAccount(String question) {
        System.out.println(question);
        return choose(customer.getAccounts(), a -> a.toString());
    }

    private BankAccount chooseTarget(List<BankAccount> targets) {
        System.out.println("Do kogo?");
        return choose(targets, a -> a.getContactInfo());
    }

    // --- Wypisywanie ---

    private <T> void printList(List<T> items) {
        if (items.isEmpty()) {
            System.out.println("Brak.");
        }
        for (T item : items) {
            System.out.println(item);
        }
    }

    private void printFee(Money fee) {
        if (!fee.isZero()) {
            System.out.println("Pobrano opłatę: " + fee);
        }
    }
}
