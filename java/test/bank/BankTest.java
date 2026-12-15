package bank;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.io.ByteArrayOutputStream;
import java.io.PrintStream;
import java.util.List;
import java.util.Set;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Nested;
import org.junit.jupiter.api.Test;

/**
 * Testy logiki biznesowej. Te same scenariusze co w Pythonie (python/tests/test_bank.py).
 * Uruchomienie: java\test.bat
 */
class BankTest {
    static Money zl(String amount) {
        return Money.parse(amount);
    }

    BankSystem system;
    Bank north;
    Bank south;
    Customer jan;
    Customer anna;
    Customer piotr;
    BankAccount janAcc;
    BankAccount annaAcc;
    BankAccount piotrAcc;

    @BeforeEach
    void setUp() {
        system = new BankSystem();
        north = system.addBank("Północny");
        south = system.addBank("Południowy");
        jan = system.addCustomer("Jan", "Kowalski", north);
        anna = system.addCustomer("Anna", "Nowak", north);
        piotr = system.addCustomer("Piotr", "Zieliński", south);
        janAcc = jan.getAccounts().get(0);
        annaAcc = anna.getAccounts().get(0);
        piotrAcc = piotr.getAccounts().get(0);
        janAcc.deposit(1, zl("1000"));
    }

    @AfterEach
    void tearDown() {
        system.close();
    }

    @Nested
    class MoneyTest {
        @Test
        void parse() {
            assertEquals(new Money(1250), zl("12.5"));
            assertEquals(new Money(1205), zl("12,05"));
            assertEquals(new Money(700), zl("7"));
            for (String bad : List.of("", "-1", "1.234", "abc", "1e3")) {
                assertThrows(BankException.class, () -> zl(bad), bad);
            }
        }

        @Test
        void operations() {
            assertEquals(zl("3.75"), zl("1.50").plus(zl("2.25")));
            assertEquals(zl("3"), zl("5").minus(zl("2")));
            assertEquals(zl("7.50"), zl("2.50").times(3));
            assertEquals(new Money(49), zl("0.99").divide(2));
            assertTrue(zl("1").compareTo(zl("2")) < 0 && zl("3").compareTo(zl("2")) > 0);
            assertEquals("12.05 zł", new Money(1205).toString());
        }

        @Test
        void neverNegative() {
            assertThrows(BankException.class, () -> new Money(-1));
            assertThrows(BankException.class, () -> zl("1").minus(zl("2")));
        }

        @Test
        void equalsAndHashCode() {
            assertEquals(2, Set.of(new Money(100), new Money(200)).size());
            assertEquals(new Money(100).hashCode(), new Money(100).hashCode());
        }

        @Test
        void transactionValidatedInConstructor() {
            assertThrows(BankException.class,
                    () -> new Transaction(0, TransactionType.DEPOSIT, new Money(100), "zły dzień"));
            assertThrows(BankException.class,
                    () -> new Transaction(1, TransactionType.DEPOSIT, Money.ZERO, "zero"));
        }
    }

    @Nested
    class AccountTest {
        @Test
        void newCustomerHasPersonalAccount() {
            assertEquals("Rachunek osobisty", annaAcc.getTypeName());
            assertEquals("0002-1", annaAcc.getNumber());
        }

        @Test
        void withdrawWithoutFee() {
            assertEquals(Money.ZERO, janAcc.withdraw(1, zl("100")));
            assertEquals(zl("900"), janAcc.getBalance());
        }

        @Test
        void insufficientFundsLeavesBalance() {
            assertThrows(InsufficientFundsException.class, () -> janAcc.withdraw(1, zl("1000.01")));
            assertEquals(zl("1000"), janAcc.getBalance());
            assertEquals(1, janAcc.getHistory().size());
        }

        @Test
        void zeroAmountRejected() {
            assertThrows(BankException.class, () -> janAcc.deposit(1, Money.ZERO));
        }

        @Test
        void historyIsReadOnly() {
            assertThrows(UnsupportedOperationException.class, () -> janAcc.getHistory().clear());
        }

        @Test
        void businessFixedFee() {
            BusinessAccount account = jan.openAccount((n, o) -> new BusinessAccount(n, o, new FixedFee(zl("2"))));
            account.deposit(1, zl("100"));
            assertEquals(zl("2"), account.withdraw(1, zl("10")));
            assertEquals(zl("88"), account.getBalance());
            List<TransactionType> kinds = account.getHistory().stream().map(Transaction::kind).toList();
            assertEquals(List.of(TransactionType.DEPOSIT, TransactionType.WITHDRAWAL, TransactionType.FEE), kinds);
        }

        @Test
        void businessPercentFee() {
            BusinessAccount account = jan.openAccount((n, o) -> new BusinessAccount(n, o, new PercentFee(1)));
            account.deposit(1, zl("1000"));
            assertEquals(zl("2.50"), account.withdraw(1, zl("250")));
        }

        @Test
        void feeMustFitInBalance() {
            BusinessAccount account = jan.openAccount((n, o) -> new BusinessAccount(n, o, new FixedFee(zl("2"))));
            account.deposit(1, zl("10"));
            assertThrows(InsufficientFundsException.class, () -> account.withdraw(1, zl("9")));
        }

        @Test
        void historyFilterWithLambda() {
            janAcc.withdraw(1, zl("10"));
            List<Money> incomes = janAcc.findTransactions(t -> t.isIncome()).stream()
                    .map(Transaction::amount).toList();
            assertEquals(List.of(zl("1000")), incomes);
        }

        @Test
        void historySortedByAmount() {
            janAcc.withdraw(1, zl("10"));
            janAcc.deposit(1, zl("250"));
            List<Money> amounts = janAcc.getHistoryByAmount().stream().map(Transaction::amount).toList();
            assertEquals(List.of(zl("1000"), zl("250"), zl("10")), amounts);
        }

        @Test
        void savingsInterestAtMonthEnd() {
            SavingsAccount savings = jan.openAccount(SavingsAccount::new);
            savings.deposit(1, zl("1200"));
            for (int i = 0; i < 28; i++) {  // dzień 2..29
                system.nextDay();
            }
            assertEquals(zl("1200"), savings.getBalance());
            system.nextDay();  // dzień 30
            assertEquals(zl("1205"), savings.getBalance());  // 1200 * 5% / 12
        }
    }

    @Nested
    class TransferTest {
        @Test
        void internalSameBankOnly() {
            assertThrows(BankException.class, () -> new InternalTransfer(janAcc, piotrAcc, zl("10")));
        }

        @Test
        void externalOtherBankOnly() {
            assertThrows(BankException.class, () -> new ExternalTransfer(janAcc, annaAcc, zl("10")));
            assertEquals(List.of(piotrAcc), system.getExternalTargets(janAcc));
        }

        @Test
        void sameAccountRejected() {
            assertThrows(BankException.class, () -> new InstantTransfer(janAcc, janAcc, zl("10")));
        }

        @Test
        void internalTransfer() {
            assertEquals(Money.ZERO, system.executeTransfer(new InternalTransfer(janAcc, annaAcc, zl("100"))));
            assertEquals(zl("900"), janAcc.getBalance());
            assertEquals(zl("100"), annaAcc.getBalance());
        }

        @Test
        void instantTransferFee() {
            assertEquals(zl("5"), system.executeTransfer(new InstantTransfer(janAcc, piotrAcc, zl("100"))));
            assertEquals(zl("895"), janAcc.getBalance());
            assertEquals(zl("100"), piotrAcc.getBalance());
        }

        @Test
        void externalTransferArrivesNextDay() {
            system.executeTransfer(new ExternalTransfer(janAcc, piotrAcc, zl("100")));
            assertEquals(zl("900"), janAcc.getBalance());
            assertEquals(Money.ZERO, piotrAcc.getBalance());
            system.nextDay();
            assertEquals(zl("100"), piotrAcc.getBalance());
        }

        @Test
        void closeDeliversMoneyInTransit() {
            system.executeTransfer(new ExternalTransfer(janAcc, piotrAcc, zl("100")));
            try (BankSystem closing = system) {
                assertSame(system, closing);  // try-with-resources wywoła close()
            }
            assertEquals(zl("100"), piotrAcc.getBalance());
        }

        @Test
        void closedSystemRejectsOperations() {
            system.close();
            assertThrows(BankException.class,
                    () -> system.executeTransfer(new InternalTransfer(janAcc, annaAcc, zl("10"))));
            assertThrows(BankException.class, () -> system.nextDay());
            assertEquals(zl("1000"), janAcc.getBalance());
        }

        @Test
        void cyclicTransfer() {
            CyclicTransfer cyclic = system.addCyclicTransfer(janAcc, annaAcc, zl("100"), 2);
            assertInstanceOf(InternalTransfer.class, cyclic.getTransfer());
            system.nextDay();  // dzień 2
            assertEquals(Money.ZERO, annaAcc.getBalance());
            system.nextDay();  // dzień 3
            assertEquals(zl("100"), annaAcc.getBalance());
            system.nextDay();
            system.nextDay();  // dzień 5
            assertEquals(zl("200"), annaAcc.getBalance());
        }

        @Test
        void cyclicToOtherBankIsExternal() {
            CyclicTransfer cyclic = system.addCyclicTransfer(janAcc, piotrAcc, zl("100"), 1);
            assertInstanceOf(ExternalTransfer.class, cyclic.getTransfer());
        }

        @Test
        void cyclicSkippedWithoutFunds() {
            system.addCyclicTransfer(annaAcc, janAcc, zl("100"), 1);
            List<String> messages = system.nextDay();
            assertTrue(messages.get(0).contains("pominięto"));
            assertEquals(zl("1000"), janAcc.getBalance());
        }

        @Test
        void cancelCyclic() {
            CyclicTransfer cyclic = system.addCyclicTransfer(janAcc, annaAcc, zl("100"), 1);
            system.cancelCyclicTransfer(cyclic);
            system.nextDay();
            assertEquals(Money.ZERO, annaAcc.getBalance());
            assertTrue(system.getCyclicTransfers(jan).isEmpty());
        }
    }

    @Nested
    class OverloadTest {
        @Test
        void getCustomerByIntAndString() {
            assertSame(anna, system.getCustomer(2));
            assertSame(anna, system.getCustomer("0002"));
            BankException error = assertThrows(BankException.class, () -> system.getCustomer("abc"));
            // Przyczyna jest zachowana (odpowiednik "raise ... from").
            assertInstanceOf(NumberFormatException.class, error.getCause());
            assertThrows(BankException.class, () -> system.getCustomer(99));
        }

        @Test
        void getAccountsByBankAndCustomer() {
            assertEquals(List.of(janAcc, annaAcc), system.getAccounts(north));
            assertEquals(List.of(piotrAcc), system.getAccounts(piotr));
        }
    }

    @Nested
    class SessionTest {
        @Test
        void logoutEvenAfterError() {
            ConsoleApp app = new ConsoleApp(system);
            PrintStream original = System.out;
            System.setOut(new PrintStream(new ByteArrayOutputStream()));  // bez komunikatu "Wylogowano"
            try {
                assertThrows(BankException.class, () -> app.withSession(jan, () -> {
                    assertSame(jan, app.getLoggedInCustomer());
                    throw new BankException("błąd w panelu");
                }));
            } finally {
                System.setOut(original);
            }
            assertNull(app.getLoggedInCustomer());
        }
    }

    @Nested
    class InvestmentTest {
        InvestmentAccount account;
        Instrument abc;

        @BeforeEach
        void setUpInvestment() {
            account = jan.openAccount(InvestmentAccount::new);
            account.deposit(1, zl("1000"));
            abc = new Instrument("ABC", "Akcje ABC", zl("50"));
        }

        @Test
        void buyAndSell() {
            account.buy(1, abc, 4);
            assertEquals(zl("800"), account.getBalance());
            assertEquals(4, account.getQuantity(abc));
            abc.setPrice(zl("60"));
            assertEquals(zl("240"), account.getPortfolioValue());
            account.sell(1, abc, 4);
            assertEquals(zl("1040"), account.getBalance());
            assertEquals(0, account.getQuantity(abc));
        }

        @Test
        void buyWithoutFundsKeepsPortfolio() {
            assertThrows(InsufficientFundsException.class, () -> account.buy(1, abc, 21));
            assertEquals(0, account.getQuantity(abc));
        }

        @Test
        void sellMoreThanOwned() {
            assertThrows(BankException.class, () -> account.sell(1, abc, 1));
        }

        @Test
        void instrumentSymbolUnique() {
            system.addInstrument(abc);
            assertThrows(BankException.class, () -> system.addInstrument(new Instrument("ABC", "Inne ABC", zl("1"))));
            assertEquals(1, system.getInstruments().size());
        }

        @Test
        void priceMustBePositive() {
            assertThrows(BankException.class, () -> abc.setPrice(Money.ZERO));
        }
    }
}
