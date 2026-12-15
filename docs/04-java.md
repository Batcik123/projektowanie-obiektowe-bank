# 4. Implementacja w Javie

Kod: folder [`java`](../java). Wymagane JDK 17 lub nowsze (sprawdzone na JDK 21), bez narzędzi budowania: kompiluje skrypt `run.bat`. Testy (`test.bat`) używają JUnit 5, pobieranego automatycznie jako jeden plik `.jar`.

Wszystkie klasy są w jednym pakiecie `bank`, jedna klasa publiczna na plik. Nazwy klas są takie same jak w Pythonie, a nazwy metod zgodne z konwencją Javy (`getBalance()` zamiast właściwości `balance`, `camelCase` zamiast `snake_case`).

## 4.1. Wymagane mechanizmy i miejsca ich użycia

| Wymaganie | Gdzie w kodzie |
|---|---|
| Klasy abstrakcyjne i interfejsy | klasy abstrakcyjne `BankAccount`, `Transfer`; interfejsy `FeePolicy` (funkcyjny), `AutoCloseable`, `Comparable<Money>`, `Iterable<T>`; prywatny interfejs `TransferFactory` w `ConsoleApp` |
| `public`, `private`, `protected` | pola zawsze `private`; konstruktory `BankAccount` i `Transfer` oraz `getFeePolicy()` są `protected`; metody sesji w `ConsoleApp` mają dostęp pakietowy (dla testów) |
| Konstruktory i przeciążanie metod | `deposit(day, amount)` / `deposit(day, amount, description)`; trzy wersje `withdraw`; `getCustomer(int)` / `getCustomer(String)`; `getAccounts(Bank)` / `getAccounts(Customer)`; dwa konstruktory `BankException` |
| `this` i `super` | `this.pole = pole` w konstruktorach; `super(number, owner, new NoFee())` w podklasach; `super.toString()` w `BusinessAccount` i `InvestmentAccount` |
| `@Override` | każda metoda nadpisana w podklasach i każda implementacja metody interfejsu |
| Generyki | `Repository<T>`; metoda generyczna z ograniczeniem `<A extends BankAccount> A openAccount(...)`; `<T> T choose(...)`; `Predicate<? super T>` |
| Kolekcje `List`, `Map`, `Set` | `List` wszędzie; `Map<Instrument, Integer>` (portfel, `LinkedHashMap`); `Set<String>` (unikalne symbole instrumentów, `HashSet`) |
| `Comparable` i `Comparator` | `Money implements Comparable<Money>`; `Comparator.comparing(Transaction::amount).reversed()` w `getHistoryByAmount()` |
| Wyrażenia lambda | filtry historii, wyszukiwanie w repozytoriach, akcje menu, fabryki rachunków `(n, o) -> new BusinessAccount(n, o, fee)`; referencje do metod i konstruktorów (`PersonalAccount::new`, `system::getInternalTargets`) |
| Obsługa wyjątków | `BankException extends RuntimeException` → `InsufficientFundsException`; `try/catch`, `try/finally`, `try-with-resources`, przyczyna wyjątku (`new BankException(msg, cause)`) |
| `equals()` i `hashCode()` | `Money`; rekordy `Transaction` i `PendingDelivery` (generowane automatycznie) |

## 4.2. Klasy abstrakcyjne i interfejsy

```java
public abstract class BankAccount {
    protected BankAccount(String number, Customer owner, FeePolicy feePolicy) { ... }
    public abstract String getTypeName();
    public void endOfMonth(int day) { }          // metoda z pustą implementacją domyślną
}

@FunctionalInterface
public interface FeePolicy {
    Money calculateFee(Money amount);
}
```
- **Klasa abstrakcyjna**, gdy jest wspólny stan i wspólny kod: `BankAccount` (saldo, historia, `withdraw`) i `Transfer` (nadawca, odbiorca, `chargeSender`, `deliver`).
- **Interfejs**, gdy jest tylko zachowanie: `FeePolicy`. W Pythonie obie role pełni klasa `ABC`. Java je rozdziela, a klasa może implementować wiele interfejsów, ale dziedziczyć tylko po jednej klasie.
- `FeePolicy` ma jedną metodę abstrakcyjną, więc jest interfejsem funkcyjnym: strategię można podać także jako lambdę, np. `amount -> new Money(100)`.
- Próbę utworzenia obiektu klasy abstrakcyjnej (`new BankAccount(...)`) wykrywa **kompilator**, a nie (jak w Pythonie) program w czasie działania.
- `chargeSender` i `deliver` w `Transfer` są `final`: podklasy nie mogą zmienić stałego przebiegu przelewu (wzorzec Template Method). W Pythonie nie ma takiej blokady.

## 4.3. Modyfikatory dostępu

| Modyfikator | Przykład | Znaczenie |
|---|---|---|
| `private` | `private Money balance` w `BankAccount` | niewidoczne nawet dla podklas: `SavingsAccount` dopisuje odsetki przez `deposit()` |
| `protected` | konstruktor `BankAccount`, `getFeePolicy()` | dostępne w podklasach (i w tym samym pakiecie) |
| brak (pakietowy) | `ConsoleApp.withSession`, `getLoggedInCustomer` | dostępne w pakiecie `bank`, więc także w testach |
| `public` | metody używane przez inne klasy | – |

W przeciwieństwie do Pythona prywatność jest **sprawdzana przez kompilator**: odwołanie `account.balance` z innej klasy nie skompiluje się.

## 4.4. Przeciążanie metod

```java
public void deposit(int day, Money amount) {
    deposit(day, amount, "Wpłata");
}
public void deposit(int day, Money amount, String description) { ... }

public Customer getCustomer(int customerId) { ... }
public Customer getCustomer(String text) { ... }   // zamienia tekst na liczbę i wywołuje wersję int
```
- Java ma przeciążanie wbudowane: **kompilator** wybiera wersję na podstawie typów **wszystkich** argumentów.
- Java nie ma argumentów domyślnych, więc `deposit` i `withdraw` w Pythonie (jedna metoda z wartościami domyślnymi) to w Javie kilka przeciążonych wersji, z których krótsze wywołują najdłuższą.
- Problem `get_customer(True)` z Pythona nie istnieje: `boolean` nie jest liczbą, więc `getCustomer(true)` się nie skompiluje.

## 4.5. Generyki

```java
public class Repository<T> implements Iterable<T> {
    public List<T> find(Predicate<? super T> condition) { ... }
}

public <A extends BankAccount> A openAccount(BiFunction<String, Customer, A> factory) { ... }
```
- `Repository<T>` jest sprawdzane przez kompilator: `Repository<Bank>.add("tekst")` się nie skompiluje. W czasie działania informacja o `T` jest usuwana (*type erasure*).
- `<A extends BankAccount>` to **typ ograniczony**: metoda przyjmuje fabrykę dowolnego rodzaju rachunku i zwraca dokładnie ten rodzaj. `jan.openAccount(SavingsAccount::new)` zwraca `SavingsAccount`, bez rzutowania.
- `Predicate<? super T>` (*wildcard*) pozwala podać warunek dla typu ogólniejszego niż `T`.

## 4.6. Kolekcje

| Kolekcja | Gdzie | Dlaczego ta |
|---|---|---|
| `List` (`ArrayList`, `List.copyOf`, `stream().toList()`) | repozytoria, listy rachunków, historia | kolejność ma znaczenie; zwracane kopie są **niemodyfikowalne** (`clear()` zgłasza `UnsupportedOperationException`) |
| `Map<Instrument, Integer>` (`LinkedHashMap`) | portfel rachunku inwestycyjnego | instrument → liczba sztuk; zachowuje kolejność dodawania; `merge(..., Integer::sum)` dodaje sztuki |
| `Set<String>` (`HashSet`) | symbole instrumentów w `BankSystem` | symbol może wystąpić tylko raz; `add` zwraca `false` dla duplikatu |

## 4.7. `Comparable`, `Comparator`, `equals()` i `hashCode()`

```java
public final class Money implements Comparable<Money> {
    private final long grosze;

    @Override
    public int compareTo(Money other) { return Long.compare(grosze, other.grosze); }

    @Override
    public boolean equals(Object other) {
        if (this == other) return true;
        if (!(other instanceof Money money)) return false;
        return grosze == money.grosze;
    }

    @Override
    public int hashCode() { return Long.hashCode(grosze); }
}
```
- `Comparable` określa **naturalny porządek** kwot. `Comparator` to porządek podany z zewnątrz: `Comparator.comparing(Transaction::amount).reversed()` sortuje historię od największej kwoty, korzystając z `compareTo` klasy `Money`.
- Kontrakt `equals`/`hashCode`: równe obiekty muszą mieć równy `hashCode`, inaczej `HashSet` i `HashMap` działają błędnie. To ta sama zasada co `__eq__`/`__hash__` w Pythonie.
- Java **nie ma przeciążania operatorów**, więc `Money` ma metody `plus`, `minus`, `times`, `divide`, `isLessThan` zamiast `+`, `-`, `*`, `//`, `<`.
- Niezmienność zapewniają `final class` (brak podklas), pole `private final` i brak setterów. W Pythonie potrzebne były `__slots__` i `__setattr__`.
- `plus` i `times` używają `Math.addExact` / `Math.multiplyExact`, które zgłaszają wyjątek przy przepełnieniu `long` zamiast cicho przekręcić licznik. W Pythonie liczby całkowite nie mają limitu.
- Typ `long` wyklucza ułamki już na etapie kompilacji, więc kontrola typu z konstruktora `Money` w Pythonie (`TypeError` dla `float`) jest w Javie niepotrzebna.

## 4.8. Rekordy i wyliczenia

```java
public record Transaction(int day, TransactionType kind, Money amount, String description) {
    public Transaction {                                 // konstruktor kompaktowy
        if (day < 1) throw new BankException("Dzień musi być liczbą od 1.");
        if (amount.isZero()) throw new BankException("Transakcja musi mieć kwotę większą od zera.");
    }
}
```
- `record` (Java 16+) to odpowiednik `@dataclass(frozen=True)`: pola `final`, konstruktor, gettery (`amount()`), `equals`, `hashCode` i `toString` generuje kompilator. Konstruktor kompaktowy odpowiada `__post_init__`.
- `enum TransactionType` ma pole `label`, konstruktor i getter. Wyliczenie w Javie to pełnoprawna klasa.

## 4.9. Wyrażenia lambda i referencje do metod

```java
account.findTransactions(t -> t.isIncome());                                  // filtr historii
customers.find(customer -> customer.getId() == customerId);                    // domknięcie
new MenuOption("Wewnętrzny ...", () -> makeTransfer(InternalTransfer::new, system::getInternalTargets));
customer.openAccount((number, owner) -> new BusinessAccount(number, owner, fee));
```
- Lambda w Javie zawsze implementuje **interfejs funkcyjny**: `Predicate<T>`, `Function<T, R>`, `BiFunction`, `Runnable` albo własny (`FeePolicy`, `TransferFactory`).
- Zmienne z otoczenia użyte w lambdzie muszą być *effectively final* (np. `fee`, `customerId`). W Pythonie nie ma takiego ograniczenia.
- **Referencje do konstruktorów** (`InternalTransfer::new`) pełnią rolę przekazywania klasy jako argumentu, co w Pythonie robi się bezpośrednio (`_make_transfer(InternalTransfer, ...)`).

## 4.10. Wyjątki

```
RuntimeException
 └── BankException
      └── InsufficientFundsException
```
- **Wyjątki niekontrolowane** (`RuntimeException`): metody nie muszą deklarować `throws`. Błąd biznesowy przechodzi przez wiele warstw (domena → `BankSystem` → menu), a łapany jest w jednym miejscu, więc wyjątki kontrolowane wymusiłyby `throws` w każdej metodzie po drodze.
- `new BankException("Numer klienta musi być liczbą.", error)` zachowuje `NumberFormatException` jako przyczynę (`getCause()`), co odpowiada `raise ... from` w Pythonie.
- `try/finally` w `ConsoleApp.withSession` gwarantuje wylogowanie.
- Java nie ma `try/except/else`; kod „po udanym `try`” stoi po prostu za blokiem `try/catch`, bo `catch` kończy się `return`.

## 4.11. Cykl życia obiektów

```java
public class BankSystem implements AutoCloseable {
    @Override
    public void close() { ... }        // dostarcza przelewy w drodze, ponowne wywołanie nic nie robi
}

try (BankSystem system = new BankSystem()) {      // Main.main
    addSampleData(system);
    new ConsoleApp(system).run();
}                                                 // tu zawsze wywoływane jest system.close()
```
- Pamięcią zarządza **odśmiecacz (garbage collector)**; Java nie ma destruktorów, a `finalize()` jest przestarzałe. Odpowiednikiem `with` z Pythona jest **try-with-resources** z interfejsem `AutoCloseable`. Python ma jeszcze zawodne `__del__`; Java nie ma żadnego odpowiednika, na którym warto by polegać.
- Kompilator ostrzega przed przekazaniem `this` z konstruktora (`Customer` wywołuje `openAccount` w konstruktorze). Klasa `Customer` jest `final`, więc żadna podklasa nie zobaczy niedokończonego obiektu.

## 4.12. Podsumowanie cech Javy widocznych w projekcie

- Typy, abstrakcyjność, prywatność i wybór przeciążonej metody sprawdza **kompilator**, więc część testów z Pythona (np. typ argumentu `Money`, `get_customer(True)`, niezmienność `Money`) jest w Javie zbędna: błędny kod się nie skompiluje.
- Brak przeciążania operatorów i argumentów domyślnych wydłuża kod (`plus` zamiast `+`, kilka wersji `deposit`).
- Lambdy są oparte na interfejsach funkcyjnych; klasę jako wartość zastępują referencje do konstruktorów.
- Pamięcią zarządza odśmiecacz; przewidywalne sprzątanie wymaga `try-with-resources`.
