// Testy logiki biznesowej (Catch2). Uruchomienie z folderu cpp: test.bat
// Te same scenariusze i kwoty co w testach Pythona i Javy.

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "catch.hpp"

#include "BankSystem.h"
#include "ConsoleApp.h"
#include "Errors.h"

namespace {

Money zl(const std::string& amount) {
    return Money::parse(amount);
}

// Wspólne dane startowe, jak setUp w Pythonie i @BeforeEach w Javie.
// Destruktor ~BankSystem() zamyka system po każdym teście (zamiast tearDown).
struct BaseFixture {
    BankSystem system;
    Bank& north = system.addBank("Północny");
    Bank& south = system.addBank("Południowy");
    Customer& jan = system.addCustomer("Jan", "Kowalski", north);
    Customer& anna = system.addCustomer("Anna", "Nowak", north);
    Customer& piotr = system.addCustomer("Piotr", "Zieliński", south);
    BankAccount& janAcc = *jan.getAccounts()[0];
    BankAccount& annaAcc = *anna.getAccounts()[0];
    BankAccount& piotrAcc = *piotr.getAccounts()[0];

    BaseFixture() { janAcc.deposit(1, zl("1000")); }
};

// Sprawdzenie w czasie kompilacji (SFINAE): czy getCustomer da się wywołać z argumentem typu T.
template <typename T, typename = void>
struct CanGetCustomer : std::false_type {};
template <typename T>
struct CanGetCustomer<T, std::void_t<decltype(std::declval<BankSystem&>().getCustomer(std::declval<T>()))>>
    : std::true_type {};

}  // namespace

// --- Reguły sprawdzane przez kompilator ---
// W Pythonie te same reguły sprawdzają testy w czasie działania (TypeError, AttributeError).
static_assert(!std::is_convertible_v<long long, Money>, "Money tylko jawnie (explicit)");
static_assert(!std::is_copy_constructible_v<BankAccount>, "rachunek ma tożsamość: bez kopii");
static_assert(!std::is_copy_constructible_v<Customer>, "klient: bez kopii");
static_assert(!std::is_copy_constructible_v<BankSystem>, "system: bez kopii");
static_assert(!std::is_copy_constructible_v<Repository<Customer>>, "repozytorium jest właścicielem");
static_assert(std::is_move_constructible_v<Repository<Customer>>, "własność można przenieść");
static_assert(std::is_abstract_v<BankAccount> && std::is_abstract_v<Transfer> &&
                  std::is_abstract_v<FeePolicy>, "klasy abstrakcyjne");
static_assert(CanGetCustomer<int>::value && CanGetCustomer<std::string>::value, "przeciążenia");
static_assert(!CanGetCustomer<bool>::value, "getCustomer(bool) = delete");

// --- Money ---

TEST_CASE("Money: parsowanie tekstu", "[money]") {
    REQUIRE(zl("12.5") == Money(1250));
    REQUIRE(zl("12,05") == Money(1205));
    REQUIRE(zl("7") == Money(700));
    for (const std::string bad : {"", "-1", "1.234", "abc", "1e3"}) {
        INFO("tekst: " << bad);
        REQUIRE_THROWS_AS(zl(bad), BankError);
    }
}

TEST_CASE("Money: przeciążone operatory", "[money]") {
    REQUIRE(zl("1.50") + zl("2.25") == zl("3.75"));
    REQUIRE(zl("5") - zl("2") == zl("3"));
    REQUIRE(zl("2.50") * 3 == zl("7.50"));
    REQUIRE(zl("0.99") / 2 == Money(49));
    REQUIRE((zl("1") < zl("2") && zl("2") <= zl("2") && zl("3") > zl("2")));
    REQUIRE(Money(1205).toString() == "12.05 zł");
    std::ostringstream out;
    out << Money(5);  // operator<< jako funkcja zaprzyjaźniona
    REQUIRE(out.str() == "0.05 zł");
}

TEST_CASE("Money: nigdy ujemne", "[money]") {
    REQUIRE_THROWS_AS(Money(-1), BankError);
    REQUIRE_THROWS_AS(zl("1") - zl("2"), BankError);
}

TEST_CASE("Transaction: walidacja w konstruktorze, kopiowanie i przenoszenie", "[money]") {
    REQUIRE_THROWS_AS(Transaction(0, TransactionType::Deposit, Money(100), "zły dzień"), BankError);
    REQUIRE_THROWS_AS(Transaction(1, TransactionType::Deposit, Money(0), "zero"), BankError);

    Transaction original(1, TransactionType::Deposit, Money(100), "Wpłata");
    Transaction copy(original);              // konstruktor kopiujący
    Transaction moved(std::move(copy));      // konstruktor przenoszący
    REQUIRE(original.getDescription() == "Wpłata");
    REQUIRE(moved.getDescription() == "Wpłata");
    REQUIRE(moved.getAmount() == Money(100));
}

// --- Rachunki ---

TEST_CASE_METHOD(BaseFixture, "Nowy klient ma rachunek osobisty", "[account]") {
    BankAccount* first = anna.getAccounts()[0];
    REQUIRE(first->getTypeName() == "Rachunek osobisty");  // wywołanie wirtualne przez wskaźnik bazowy
    REQUIRE(first->getNumber() == "0002-1");
}

TEST_CASE_METHOD(BaseFixture, "Wypłata bez opłaty", "[account]") {
    REQUIRE(janAcc.withdraw(1, zl("100")) == Money(0));
    REQUIRE(janAcc.getBalance() == zl("900"));
}

TEST_CASE_METHOD(BaseFixture, "Brak środków nie zmienia salda", "[account]") {
    REQUIRE_THROWS_AS(janAcc.withdraw(1, zl("1000.01")), InsufficientFundsError);
    REQUIRE(janAcc.getBalance() == zl("1000"));
    REQUIRE(janAcc.getHistory().size() == 1);
}

TEST_CASE_METHOD(BaseFixture, "Kwota zero jest odrzucana", "[account]") {
    REQUIRE_THROWS_AS(janAcc.deposit(1, Money(0)), BankError);
}

TEST_CASE_METHOD(BaseFixture, "Rachunek firmowy: stała opłata", "[account]") {
    auto& account = jan.openAccount<BusinessAccount>(std::make_unique<FixedFee>(zl("2")));
    account.deposit(1, zl("100"));
    REQUIRE(account.withdraw(1, zl("10")) == zl("2"));
    REQUIRE(account.getBalance() == zl("88"));
    std::vector<TransactionType> kinds;
    for (const Transaction& t : account.getHistory()) {
        kinds.push_back(t.getKind());
    }
    REQUIRE(kinds == std::vector<TransactionType>{TransactionType::Deposit,
                                                   TransactionType::Withdrawal, TransactionType::Fee});
}

TEST_CASE_METHOD(BaseFixture, "Rachunek firmowy: opłata procentowa", "[account]") {
    auto& account = jan.openAccount<BusinessAccount>(std::make_unique<PercentFee>(1));
    account.deposit(1, zl("1000"));
    REQUIRE(account.withdraw(1, zl("250")) == zl("2.50"));
}

TEST_CASE_METHOD(BaseFixture, "Opłata musi zmieścić się w saldzie", "[account]") {
    auto& account = jan.openAccount<BusinessAccount>(std::make_unique<FixedFee>(zl("2")));
    account.deposit(1, zl("10"));
    REQUIRE_THROWS_AS(account.withdraw(1, zl("9")), InsufficientFundsError);
}

TEST_CASE_METHOD(BaseFixture, "Filtr historii przez lambdę", "[account]") {
    janAcc.withdraw(1, zl("10"));
    std::vector<Transaction> incomes =
        janAcc.findTransactions([](const Transaction& t) { return t.isIncome(); });
    REQUIRE(incomes.size() == 1);
    REQUIRE(incomes[0].getAmount() == zl("1000"));
}

TEST_CASE_METHOD(BaseFixture, "Historia od największej kwoty (std::sort)", "[account]") {
    janAcc.withdraw(1, zl("10"));
    janAcc.deposit(1, zl("250"));
    std::vector<Money> amounts;
    for (const Transaction& t : janAcc.getHistoryByAmount()) {
        amounts.push_back(t.getAmount());
    }
    REQUIRE(amounts == std::vector<Money>{zl("1000"), zl("250"), zl("10")});
}

TEST_CASE_METHOD(BaseFixture, "Odsetki na koniec miesiąca", "[account]") {
    auto& savings = jan.openAccount<SavingsAccount>();
    savings.deposit(1, zl("1200"));
    for (int i = 0; i < 28; ++i) {  // dzień 2..29
        system.nextDay();
    }
    REQUIRE(savings.getBalance() == zl("1200"));
    system.nextDay();  // dzień 30
    REQUIRE(savings.getBalance() == zl("1205"));  // 1200 * 5% / 12
}

// --- Przelewy ---

TEST_CASE_METHOD(BaseFixture, "Przelew wewnętrzny tylko w jednym banku", "[transfer]") {
    REQUIRE_THROWS_AS(InternalTransfer(janAcc, piotrAcc, zl("10")), BankError);
}

TEST_CASE_METHOD(BaseFixture, "Ten sam rachunek jest odrzucany", "[transfer]") {
    REQUIRE_THROWS_AS(InstantTransfer(janAcc, janAcc, zl("10")), BankError);
}

TEST_CASE_METHOD(BaseFixture, "Przelew wewnętrzny", "[transfer]") {
    Money fee = system.executeTransfer(std::make_shared<InternalTransfer>(janAcc, annaAcc, zl("100")));
    REQUIRE(fee == Money(0));
    REQUIRE(janAcc.getBalance() == zl("900"));
    REQUIRE(annaAcc.getBalance() == zl("100"));
}

TEST_CASE_METHOD(BaseFixture, "Przelew natychmiastowy z opłatą", "[transfer]") {
    Money fee = system.executeTransfer(std::make_shared<InstantTransfer>(janAcc, piotrAcc, zl("100")));
    REQUIRE(fee == zl("5"));
    REQUIRE(janAcc.getBalance() == zl("895"));
    REQUIRE(piotrAcc.getBalance() == zl("100"));
}

TEST_CASE_METHOD(BaseFixture, "Przelew zewnętrzny tylko do innego banku", "[transfer]") {
    REQUIRE_THROWS_AS(ExternalTransfer(janAcc, annaAcc, zl("10")), BankError);
    REQUIRE(system.getExternalTargets(janAcc) == BankSystem::AccountList{&piotrAcc});
}

TEST_CASE_METHOD(BaseFixture, "Zamknięty system odrzuca operacje", "[transfer]") {
    system.close();
    REQUIRE_THROWS_AS(
        system.executeTransfer(std::make_shared<InternalTransfer>(janAcc, annaAcc, zl("10"))),
        BankError);
    REQUIRE_THROWS_AS(system.nextDay(), BankError);
    REQUIRE(janAcc.getBalance() == zl("1000"));
}

TEST_CASE_METHOD(BaseFixture, "Przelew zewnętrzny dochodzi następnego dnia", "[transfer]") {
    system.executeTransfer(std::make_shared<ExternalTransfer>(janAcc, piotrAcc, zl("100")));
    REQUIRE(janAcc.getBalance() == zl("900"));
    REQUIRE(piotrAcc.getBalance() == Money(0));
    system.nextDay();
    REQUIRE(piotrAcc.getBalance() == zl("100"));
}

TEST_CASE_METHOD(BaseFixture, "Zamknięcie dostarcza przelewy w drodze, tylko raz", "[transfer]") {
    system.executeTransfer(std::make_shared<ExternalTransfer>(janAcc, piotrAcc, zl("100")));
    system.close();
    system.close();  // drugie wywołanie (i potem destruktor) nic nie robi
    REQUIRE(piotrAcc.getBalance() == zl("100"));
}

TEST_CASE_METHOD(BaseFixture, "Przelew cykliczny", "[transfer]") {
    CyclicTransfer& cyclic = system.addCyclicTransfer(janAcc, annaAcc, zl("100"), 2);
    // dynamic_cast sprawdza rzeczywisty typ obiektu (odpowiednik isinstance / instanceof).
    REQUIRE(dynamic_cast<const InternalTransfer*>(&cyclic.getTransfer()) != nullptr);
    system.nextDay();  // dzień 2
    REQUIRE(annaAcc.getBalance() == Money(0));
    system.nextDay();  // dzień 3
    REQUIRE(annaAcc.getBalance() == zl("100"));
    system.nextDay();
    system.nextDay();  // dzień 5
    REQUIRE(annaAcc.getBalance() == zl("200"));
}

TEST_CASE_METHOD(BaseFixture, "Przelew cykliczny do innego banku jest zewnętrzny", "[transfer]") {
    CyclicTransfer& cyclic = system.addCyclicTransfer(janAcc, piotrAcc, zl("100"), 1);
    REQUIRE(dynamic_cast<const ExternalTransfer*>(&cyclic.getTransfer()) != nullptr);
}

TEST_CASE_METHOD(BaseFixture, "Przelew cykliczny bez środków jest pomijany", "[transfer]") {
    system.addCyclicTransfer(annaAcc, janAcc, zl("100"), 1);
    std::vector<std::string> messages = system.nextDay();
    REQUIRE(messages.size() == 1);
    REQUIRE(messages[0].find("pominięto") != std::string::npos);
    REQUIRE(janAcc.getBalance() == zl("1000"));
}

TEST_CASE_METHOD(BaseFixture, "Anulowanie przelewu cyklicznego", "[transfer]") {
    CyclicTransfer& cyclic = system.addCyclicTransfer(janAcc, annaAcc, zl("100"), 1);
    system.cancelCyclicTransfer(cyclic);  // od tej chwili referencja cyclic jest nieważna
    system.nextDay();
    REQUIRE(annaAcc.getBalance() == Money(0));
    REQUIRE(system.getCyclicTransfers(jan).empty());
}

TEST_CASE_METHOD(BaseFixture, "Anulowany przelew cykliczny w drodze i tak dochodzi (shared_ptr)",
                 "[transfer]") {
    CyclicTransfer& cyclic = system.addCyclicTransfer(janAcc, piotrAcc, zl("100"), 1);
    system.nextDay();  // dzień 2: pobrano od nadawcy, przelew czeka w kolejce
    system.cancelCyclicTransfer(cyclic);
    system.nextDay();  // dzień 3: kolejka nadal ma swój wskaźnik do przelewu
    REQUIRE(piotrAcc.getBalance() == zl("100"));
}

// --- Przeciążanie ---

TEST_CASE_METHOD(BaseFixture, "getCustomer: przeciążenia dla int i tekstu", "[overload]") {
    REQUIRE(&system.getCustomer(2) == &anna);
    REQUIRE(&system.getCustomer(std::string("0002")) == &anna);
    REQUIRE(&system.getCustomer("0002") == &anna);  // const char*, nie bool
    REQUIRE_THROWS_AS(system.getCustomer(99), BankError);

    // Wyjątek zagnieżdżony: pierwotny błąd z std::stoi jest zachowany jako przyczyna.
    bool causeKept = false;
    try {
        system.getCustomer("abc");
    } catch (const BankError& error) {
        try {
            std::rethrow_if_nested(error);
        } catch (const std::invalid_argument&) {
            causeKept = true;
        }
    }
    REQUIRE(causeKept);
}

TEST_CASE_METHOD(BaseFixture, "getAccounts: przeciążenia dla banku i klienta", "[overload]") {
    REQUIRE(system.getAccounts(north) == BankSystem::AccountList{&janAcc, &annaAcc});
    REQUIRE(system.getAccounts(piotr) == BankSystem::AccountList{&piotrAcc});
}

// --- Sesja ---

TEST_CASE_METHOD(BaseFixture, "Wylogowanie także po błędzie (RAII)", "[session]") {
    ConsoleApp app(system);
    std::ostringstream captured;
    std::streambuf* original = std::cout.rdbuf(captured.rdbuf());  // komunikat "Wylogowano" nie trafia na ekran
    REQUIRE_THROWS_AS(app.withSession(jan,
                                      [&] {
                                          REQUIRE(app.getLoggedInCustomer() == &jan);
                                          throw BankError("błąd w panelu");
                                      }),
                      BankError);
    std::cout.rdbuf(original);
    REQUIRE(app.getLoggedInCustomer() == nullptr);
    REQUIRE(captured.str().find("Wylogowano: Jan Kowalski") != std::string::npos);
}

// --- Inwestycje ---

namespace {
struct InvestmentFixture : BaseFixture {
    InvestmentAccount& account = jan.openAccount<InvestmentAccount>();
    Instrument abc{"ABC", "Akcje ABC", zl("50")};

    InvestmentFixture() { account.deposit(1, zl("1000")); }
};
}  // namespace

TEST_CASE_METHOD(InvestmentFixture, "Kupno i sprzedaż", "[investment]") {
    account.buy(1, abc, 4);
    REQUIRE(account.getBalance() == zl("800"));
    REQUIRE(account.getQuantity(abc) == 4);
    abc.setPrice(zl("60"));
    REQUIRE(account.getPortfolioValue() == zl("240"));
    account.sell(1, abc, 4);
    REQUIRE(account.getBalance() == zl("1040"));
    REQUIRE(account.getQuantity(abc) == 0);
}

TEST_CASE_METHOD(InvestmentFixture, "Kupno bez środków nie zmienia portfela", "[investment]") {
    REQUIRE_THROWS_AS(account.buy(1, abc, 21), InsufficientFundsError);
    REQUIRE(account.getQuantity(abc) == 0);
}

TEST_CASE_METHOD(InvestmentFixture, "Sprzedaż większej liczby niż posiadana", "[investment]") {
    REQUIRE_THROWS_AS(account.sell(1, abc, 1), BankError);
}

TEST_CASE_METHOD(InvestmentFixture, "Symbol instrumentu jest unikalny (std::set)", "[investment]") {
    system.addInstrument("ABC", "Akcje ABC", zl("50"));
    REQUIRE_THROWS_AS(system.addInstrument("ABC", "Inne ABC", zl("1")), BankError);
    REQUIRE(system.getInstruments().size() == 1);
    // Nieudane dodanie (zła cena) nie zajmuje symbolu.
    REQUIRE_THROWS_AS(system.addInstrument("XYZ", "Fundusz XYZ", Money(0)), BankError);
    system.addInstrument("XYZ", "Fundusz XYZ", zl("120"));
    REQUIRE(system.getInstruments().size() == 2);
}

TEST_CASE_METHOD(InvestmentFixture, "Cena musi być dodatnia", "[investment]") {
    REQUIRE_THROWS_AS(abc.setPrice(Money(0)), BankError);
}
