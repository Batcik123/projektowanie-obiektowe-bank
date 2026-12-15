package bank;

import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.Scanner;
import java.util.function.Function;

/** Menu tekstowe: ekran startowy, panel administratora i panel klienta. */
public class ConsoleApp {
    /** Pozycja menu: tekst i akcja. Runnable to funkcja bez argumentów i wyniku. */
    private record MenuOption(String label, Runnable action) {
    }

    /** Konstruktor przelewu jako wartość: pozwala przekazać np. InstantTransfer::new. */
    @FunctionalInterface
    private interface TransferFactory {
        Transfer create(BankAccount source, BankAccount target, Money amount);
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
                new MenuOption("Zaloguj się (wybierz klienta)", this::logIn),
                new MenuOption("Zostań nowym klientem", this::register),
                new MenuOption("Przesuń czas", this::moveTime),
                new MenuOption("Panel administratora", this::runAdminPanel));
        runMenu(() -> System.out.println("=== WITAMY | dzień " + system.getDay() + " ==="),
                options, "Zamknij program");
    }

    private void logIn() {
        printList(system.getCustomers());
        // getCustomer jest przeciążone: tu kompilator wybiera wersję dla String.
        Customer chosen = system.getCustomer(readText("Numer klienta (np. 0001): "));
        withSession(chosen, this::runCustomerPanel);
    }

    private void register() {
        String firstName = readText("Imię: ");
        String lastName = readText("Nazwisko: ");
        System.out.println("Wybierz bank:");
        Bank bank = choose(system.getBanks(), Bank::getName);
        Customer created = system.addCustomer(firstName, lastName, bank);
        System.out.println("Konto klienta utworzone. Masz już rachunek osobisty.");
        withSession(created, this::runCustomerPanel);
    }

    /**
     * Sesja klienta: logowanie, panel, wylogowanie.
     * finally gwarantuje wylogowanie także wtedy, gdy panel przerwie wyjątek.
     */
    void withSession(Customer loggedIn, Runnable panel) {
        customer = loggedIn;
        try {
            panel.run();
        } finally {
            customer = null;
            System.out.println("Wylogowano: " + loggedIn.getFullName());
        }
    }

    Customer getLoggedInCustomer() {
        return customer;
    }

    private void moveTime() {
        int days = readNumber("O ile dni", 365);
        for (int i = 0; i < days; i++) {
            system.nextDay().forEach(System.out::println);
        }
    }

    // --- Panel administratora ---

    private void runAdminPanel() {
        List<MenuOption> options = List.of(new MenuOption("Zmień cenę instrumentu", this::changePrice));
        runMenu(() -> {
            System.out.println("=== ADMINISTRATOR ===");
            printList(system.getInstruments());
        }, options, "Wyloguj się");
    }

    private void changePrice() {
        System.out.println("Cenę którego instrumentu zmienić?");
        Instrument instrument = choose(system.getInstruments(), Instrument::toString);
        instrument.setPrice(Money.parse(readText("Nowa cena: ")));
        System.out.println("Zmieniono: " + instrument);
    }

    // --- Panel klienta ---

    private void runCustomerPanel() {
        List<MenuOption> options = List.of(
                new MenuOption("Otwórz kolejny rachunek", this::openAccount),
                new MenuOption("Wpłata", this::deposit),
                new MenuOption("Wypłata", this::withdraw),
                new MenuOption("Przelewy", this::runTransfersMenu),
                new MenuOption("Historia rachunku", this::showHistory),
                new MenuOption("Inwestycje", this::runInvestmentsMenu));
        runMenu(this::printCustomerHeader, options, "Wyloguj się");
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
        BankAccount account = switch (readText("Rodzaj rachunku: ")) {
            case "1" -> customer.openAccount(PersonalAccount::new);
            case "2" -> customer.openAccount(SavingsAccount::new);
            case "3" -> {
                FeePolicy fee = chooseFeePolicy();
                yield customer.openAccount((number, owner) -> new BusinessAccount(number, owner, fee));
            }
            default -> throw new BankException("Nie ma takiego rodzaju rachunku.");
        };
        System.out.println("Otwarto: " + account);
    }

    private FeePolicy chooseFeePolicy() {
        System.out.println("Opłata za każdą wypłatę i przelew:");
        return choose(BUSINESS_FEE_POLICIES, FeePolicy::toString);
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
        List<Transaction> transactions = switch (readText("Widok: ")) {
            case "1" -> account.getHistory();
            case "2" -> account.findTransactions(t -> t.isIncome());
            case "3" -> account.findTransactions(t -> !t.isIncome());
            case "4" -> account.getHistoryByAmount();
            default -> throw new BankException("Nie ma takiego widoku.");
        };
        printList(transactions);
    }

    // --- Przelewy ---

    private void runTransfersMenu() {
        List<MenuOption> options = List.of(
                new MenuOption("Wewnętrzny (w moim banku, od razu)",
                        () -> makeTransfer(InternalTransfer::new, system::getInternalTargets)),
                new MenuOption("Zewnętrzny (inne banki, następnego dnia)",
                        () -> makeTransfer(ExternalTransfer::new, system::getExternalTargets)),
                new MenuOption("Natychmiastowy (wszystkie banki, od razu, opłata " + InstantTransfer.FEE + ")",
                        () -> makeTransfer(InstantTransfer::new, system::getAllTargets)),
                new MenuOption("Ustaw przelew cykliczny", this::addCyclicTransfer),
                new MenuOption("Moje przelewy cykliczne", this::showCyclicTransfers),
                new MenuOption("Anuluj przelew cykliczny", this::cancelCyclicTransfer));
        runMenu(() -> System.out.println("=== PRZELEWY ==="), options, "Wróć");
    }

    /** Wspólny przebieg każdego przelewu. Konstruktor przelewu jest przekazany jako argument. */
    private void makeTransfer(TransferFactory factory, Function<BankAccount, List<BankAccount>> getTargets) {
        BankAccount source = chooseMyAccount("Z którego rachunku?");
        BankAccount target = chooseTarget(getTargets.apply(source));
        Money amount = readMoney();
        Transfer transfer = factory.create(source, target, amount);
        Money fee = system.executeTransfer(transfer);
        System.out.println("Wysłano " + amount + " do: " + target.getContactInfo());
        System.out.println("Twój rachunek: " + source);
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
        CyclicTransfer cyclic = choose(system.getCyclicTransfers(customer), CyclicTransfer::toString);
        system.cancelCyclicTransfer(cyclic);
        System.out.println("Anulowano: " + cyclic);
    }

    // --- Inwestycje ---

    private void runInvestmentsMenu() {
        List<MenuOption> options = List.of(
                new MenuOption("Kup instrument", this::buyInstrument),
                new MenuOption("Sprzedaj instrument", this::sellInstrument),
                new MenuOption("Otwórz rachunek inwestycyjny", this::openInvestmentAccount));
        runMenu(this::printInvestmentsHeader, options, "Wróć");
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
        System.out.println("Otwarto: " + customer.openAccount(InvestmentAccount::new));
    }

    private void buyInstrument() {
        InvestmentAccount account = chooseInvestmentAccount();
        System.out.println("Co kupić?");
        Instrument instrument = choose(system.getInstruments(), Instrument::toString);
        int quantity = readNumber("Liczba sztuk", 10000);
        account.buy(system.getDay(), instrument, quantity);
        System.out.println("Kupiono " + instrument.getSymbol() + " x " + quantity + ".");
    }

    private void sellInstrument() {
        InvestmentAccount account = chooseInvestmentAccount();
        List<Instrument> owned = system.getInstruments().stream()
                .filter(i -> account.getQuantity(i) > 0)
                .toList();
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
        // Wzorzec "instanceof z typem": sprawdza i od razu rzutuje.
        return customer.getAccounts().stream()
                .filter(a -> a instanceof InvestmentAccount)
                .map(a -> (InvestmentAccount) a)
                .toList();
    }

    private InvestmentAccount chooseInvestmentAccount() {
        List<InvestmentAccount> accounts = getInvestmentAccounts();
        if (accounts.isEmpty()) {
            throw new BankException("Najpierw otwórz rachunek inwestycyjny.");
        }
        System.out.println("Który rachunek inwestycyjny?");
        return choose(accounts, InvestmentAccount::toString);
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
            throw new BankException("Podaj liczbę od 1 do " + maximum + ".", error);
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
            // niepoprawny numer obsługujemy tak samo jak numer spoza listy
        }
        throw new BankException("Nie ma takiego numeru na liście.");
    }

    /** Wypisuje ponumerowaną listę i zwraca wybrany element. */
    private <T> T choose(List<T> items, Function<? super T, String> describe) {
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
        return choose(customer.getAccounts(), BankAccount::toString);
    }

    private BankAccount chooseTarget(List<BankAccount> targets) {
        System.out.println("Do kogo?");
        return choose(targets, BankAccount::getContactInfo);
    }

    // --- Wypisywanie ---

    private void printList(List<?> items) {
        if (items.isEmpty()) {
            System.out.println("Brak.");
        }
        items.forEach(System.out::println);
    }

    private void printFee(Money fee) {
        if (!fee.isZero()) {
            System.out.println("Pobrano opłatę: " + fee);
        }
    }
}
