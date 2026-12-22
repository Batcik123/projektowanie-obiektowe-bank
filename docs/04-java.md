# 4. Wersja w Javie

Kod: folder [`java`](../java). Potrzebne jest JDK 17 lub nowsze. Program kompiluje i uruchamia skrypt `run.bat`, a testy skrypt `test.bat` (JUnit 5, pobierany przy pierwszym uruchomieniu).

Wszystkie klasy są w pakiecie `bank`, każda w osobnym pliku. Klasy nazywają się tak samo jak w Pythonie. Metody są nazwane według zwyczaju Javy: `getBalance()` zamiast `balance`, `openSavingsAccount()` zamiast `open_savings_account()`.

## 4.1. Wymagania zadania i miejsca w kodzie

| Wymaganie | Gdzie w kodzie |
|---|---|
| Klasy abstrakcyjne i interfejsy | klasy abstrakcyjne `BankAccount`, `Transfer`; interfejsy `FeePolicy`, `Comparable<Money>`, `AutoCloseable`, `Iterable<T>` |
| `public`, `private`, `protected` | pola zawsze `private`; konstruktory `BankAccount` i `Transfer` oraz `getFeePolicy()` są `protected` |
| Konstruktory i przeciążanie metod | dwie wersje `deposit`, trzy wersje `withdraw`; `getCustomer(int)` i `getCustomer(String)`; `getAccounts(Bank)` i `getAccounts(Customer)` |
| `this` i `super` | `this.pole = pole` w konstruktorach; `super(number, owner, new NoFee())` w podklasach rachunków; `super.toString()` |
| `@Override` | każda metoda przesłonięta w podklasie i każda metoda z interfejsu |
| Generyki | `Repository<T>`; metoda `<T> T choose(...)` w menu |
| Kolekcje `List`, `Map`, `Set` | `List` prawie wszędzie; `Map<Instrument, Integer>` (portfel); `Set<String>` (symbole instrumentów) |
| `Comparable` i `Comparator` | `Money implements Comparable<Money>`; `Comparator` do sortowania historii od największej kwoty |
| Wyrażenia lambda | filtry historii, wyszukiwanie w repozytoriach, akcje w menu |
| Obsługa wyjątków | `BankException` i `InsufficientFundsException`; `try/catch`; `try-with-resources` |
| `equals()` i `hashCode()` | `Money`; w rekordach `Transaction` i `PendingDelivery` Java pisze je sama |

## 4.2. Klasy abstrakcyjne i interfejsy

```java
public abstract class BankAccount {
    protected BankAccount(String number, Customer owner, FeePolicy feePolicy) { ... }
    public abstract String getTypeName();
    public void endOfMonth(int day) { }      // pusta wersja: coś robi tylko SavingsAccount
}

public interface FeePolicy {
    Money calculateFee(Money amount);
}
```

- **Klasa abstrakcyjna** ma wspólne pola i wspólny kod. `BankAccount` ma saldo, historię i `withdraw`. `Transfer` ma nadawcę, odbiorcę i przebieg przelewu.
- **Interfejs** to sama lista metod, które klasa musi mieć. `FeePolicy` ma tylko `calculateFee`. W Pythonie obie role pełni `ABC`, a Java je rozdziela. Klasa może dziedziczyć tylko po jednej klasie, ale może mieć wiele interfejsów.
- Próbę utworzenia obiektu klasy abstrakcyjnej (`new BankAccount(...)`) wykrywa kompilator. Program z takim błędem się nie skompiluje. W Pythonie błąd wychodzi dopiero po uruchomieniu.
- Metody `chargeSender` i `deliver` w `Transfer` są `final`, więc podklasy nie mogą ich zmienić. Przebieg przelewu jest zawsze ten sam, a podklasy zmieniają tylko nazwę, opłatę i termin. W Pythonie nie ma takiej blokady.

## 4.3. Modyfikatory dostępu

| Modyfikator | Przykład | Znaczenie |
|---|---|---|
| `private` | `private Money balance` w `BankAccount` | widać tylko w tej klasie, nawet podklasy nie widzą; `SavingsAccount` dopisuje odsetki przez `deposit()` |
| `protected` | konstruktor `BankAccount`, `getFeePolicy()` | widać w podklasach |
| `public` | metody używane przez inne klasy | widać wszędzie |

Inaczej niż w Pythonie prywatność sprawdza kompilator. Kod, który z innej klasy próbuje użyć `account.balance`, się nie skompiluje.

## 4.4. Przeciążanie metod

```java
public void deposit(int day, Money amount) {
    deposit(day, amount, "Wpłata");
}
public void deposit(int day, Money amount, String description) { ... }

public Customer getCustomer(int customerId) { ... }
public Customer getCustomer(String text) { ... }   // zamienia tekst na liczbę i woła wersję z int
```

- W Javie można napisać kilka metod o tej samej nazwie, jeśli różnią się argumentami. Kompilator sam wybiera właściwą wersję.
- Java nie ma argumentów domyślnych. Dlatego zamiast jednej metody `deposit` z opisem domyślnym (jak w Pythonie) są dwie wersje, a krótsza woła dłuższą.

## 4.5. Generyki

```java
public class Repository<T> implements Iterable<T> {
    public List<T> find(Predicate<T> condition) {
        List<T> found = new ArrayList<>();
        for (T item : items) {
            if (condition.test(item)) {
                found.add(item);
            }
        }
        return found;
    }
}
```

`T` oznacza „dowolny typ”, tak jak w Pythonie. Różnica: w Javie typ sprawdza kompilator. Do `Repository<Bank>` nie da się dodać tekstu, bo taki kod się nie skompiluje. `Iterable<T>` pozwala pisać pętlę `for (Bank bank : banks)` bezpośrednio po repozytorium.

## 4.6. Kolekcje

| Kolekcja | Gdzie | Dlaczego ta |
|---|---|---|
| `List` (`ArrayList`) | repozytoria, listy rachunków, historia | elementy mają kolejność; listy oddawane na zewnątrz są kopiami, których nie da się zmienić (`List.copyOf`) |
| `Map<Instrument, Integer>` (`LinkedHashMap`) | portfel rachunku inwestycyjnego | instrument → liczba sztuk; kolejność jak w kolejności kupowania |
| `Set<String>` (`HashSet`) | symbole instrumentów w `BankSystem` | zbiór: ten sam symbol nie może wystąpić dwa razy |

## 4.7. `Comparable`, `Comparator`, `equals()` i `hashCode()`

```java
public final class Money implements Comparable<Money> {
    private final long grosze;

    @Override
    public int compareTo(Money other) {
        return Long.compare(grosze, other.grosze);
    }

    @Override
    public boolean equals(Object other) {
        if (!(other instanceof Money)) {
            return false;
        }
        Money money = (Money) other;
        return grosze == money.grosze;
    }

    @Override
    public int hashCode() {
        return Long.hashCode(grosze);
    }
}
```

```java
Comparator<Transaction> fromLargest = (a, b) -> b.amount().compareTo(a.amount());
sorted.sort(fromLargest);
```

- `Comparable` mówi, jak porównać dwie kwoty: `compareTo` zwraca liczbę ujemną, zero albo dodatnią.
- `Comparator` to osobny przepis na kolejność, podany z zewnątrz. Tu jest lambdą, która sortuje historię od największej kwoty. Korzysta przy tym z `compareTo` klasy `Money`.
- `equals` mówi, kiedy dwa obiekty są równe. Bez niego `==` porównuje tylko, czy to ten sam obiekt w pamięci. `hashCode` musi być taki sam dla równych obiektów, inaczej `HashSet` i `HashMap` działają źle. To odpowiednik `__eq__` w Pythonie.
- Java nie ma przeciążania operatorów. Dlatego `Money` ma metody `plus`, `minus`, `times`, `divide`, `isLessThan` zamiast `+`, `-`, `*`, `//`, `<`.
- Kwoty się nie zmieniają: klasa jest `final` (nie ma podklas), pole jest `final`, a każde działanie tworzy nowy obiekt.
- Pole jest typu `long`, więc kwota z ułamkiem się nie skompiluje. W Pythonie trzeba było to sprawdzać w konstruktorze.

## 4.8. Rekordy i typ wyliczeniowy

```java
public record Transaction(int day, TransactionType kind, Money amount, String description) {
    public Transaction {
        if (day < 1) {
            throw new BankException("Dzień musi być liczbą od 1.");
        }
        if (amount.isZero()) {
            throw new BankException("Transakcja musi mieć kwotę większą od zera.");
        }
    }
}
```

- `record` to odpowiednik `@dataclass(frozen=True)`. Java sama pisze konstruktor, metody do odczytu pól (`amount()`), `equals`, `hashCode` i `toString`. Pól nie da się zmienić.
- Blok `public Transaction { ... }` sprawdza dane przed zapisaniem ich w polach, jak `__post_init__` w Pythonie.
- `enum TransactionType` ma pole z polską nazwą (`label`), konstruktor i metodę. W Javie typ wyliczeniowy jest pełną klasą.

## 4.9. Wyrażenia lambda

```java
account.findTransactions(t -> t.isIncome());                                // tylko wpływy
customers.find(customer -> customer.getId() == customerId);                 // klient o numerze
new MenuOption("Wewnętrzny (w moim banku, od razu)", () -> internalTransfer());  // akcja w menu
```

- Lambda w Javie wygląda tak: `argumenty -> wynik`. Zawsze zastępuje interfejs z jedną metodą, np. `Predicate<T>` (warunek), `Function<T, R>` (zamiana) albo `Runnable` (akcja bez argumentów).
- Lambda może korzystać ze zmiennych metody (np. `customerId`), ale tych zmiennych nie wolno potem zmieniać. W Pythonie nie ma takiego ograniczenia.

## 4.10. Wyjątki

```
RuntimeException
 └── BankException
      └── InsufficientFundsException
```

- `BankException` dziedziczy po `RuntimeException`, więc metody nie muszą zapowiadać go słowem `throws`. Błąd przechodzi przez kilka klas (rachunek → `BankSystem` → menu) i jest łapany w jednym miejscu, w pętli menu.
- `getCustomer(String)` łapie błąd Javy `NumberFormatException` (tekst nie jest liczbą) i zgłasza zamiast niego `BankException` z czytelnym komunikatem.

## 4.11. Cykl życia obiektów

```java
public class BankSystem implements AutoCloseable {
    @Override
    public void close() { ... }       // dostarcza przelewy w drodze; drugie wywołanie nic nie robi
}

try (BankSystem system = new BankSystem()) {      // Main.main
    addSampleData(system);
    new ConsoleApp(system).run();
}                                                 // tu Java zawsze woła system.close()
```

Pamięć w Javie zwalnia się sama (garbage collector). Java nie ma destruktorów, więc nie wiadomo, kiedy obiekt zniknie. Odpowiednikiem `with` z Pythona jest `try-with-resources`: obiekt w nawiasie musi mieć interfejs `AutoCloseable`, a na końcu bloku Java zawsze woła jego `close()`, także po błędzie.

## 4.12. Podsumowanie

- Typy, klasy abstrakcyjne, prywatność i wybór przeciążonej metody sprawdza kompilator. Część testów potrzebnych w Pythonie (np. złego typu kwoty) jest w Javie zbędna, bo błędny kod się nie skompiluje.
- Brak przeciążania operatorów i argumentów domyślnych wydłuża kod: `plus` zamiast `+`, kilka wersji `deposit`.
- Pamięć zwalnia się sama. Gdy coś musi się stać w znanym momencie, używa się `try-with-resources`.
