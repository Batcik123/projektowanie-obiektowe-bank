package bank;

public class Main {
    static void addSampleData(BankSystem system) {
        Bank north = system.addBank("Bank Północny");
        Bank south = system.addBank("Bank Południowy");

        Customer jan = system.addCustomer("Jan", "Kowalski", north);
        Customer anna = system.addCustomer("Anna", "Nowak", north);
        Customer piotr = system.addCustomer("Piotr", "Zieliński", south);

        // Pierwszy rachunek (osobisty) ma indeks 0. Kwoty w groszach: 100000 = 1000.00 zł
        int day = system.getDay();
        jan.getAccounts().get(0).deposit(day, new Money(100000));
        jan.openAccount(SavingsAccount::new).deposit(day, new Money(500000));
        anna.getAccounts().get(0).deposit(day, new Money(200000));
        anna.openAccount(InvestmentAccount::new).deposit(day, new Money(300000));
        piotr.getAccounts().get(0).deposit(day, new Money(300000));
        FeePolicy fee = new FixedFee(new Money(200));
        piotr.openAccount((number, owner) -> new BusinessAccount(number, owner, fee))
                .deposit(day, new Money(1000000));

        system.addInstrument(new Instrument("ABC", "Akcje ABC", new Money(5000)));
        system.addInstrument(new Instrument("XYZ", "Fundusz XYZ", new Money(12000)));
    }

    public static void main(String[] args) {
        // try-with-resources gwarantuje wywołanie system.close() przy wyjściu, także po błędzie.
        try (BankSystem system = new BankSystem()) {
            addSampleData(system);
            new ConsoleApp(system).run();
        }
        System.out.println("System bankowy został zamknięty.");
    }
}
