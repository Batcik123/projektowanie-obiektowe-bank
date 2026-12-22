# 6. Porównanie języków

Najważniejszą częścią zadania jest porównanie, jak każdy z trzech języków zapisuje te same mechanizmy obiektowe. Wiersze tabeli 6.1 idą w tej samej kolejności co tabela mechanizmów w treści zadania.

## 6.1. Mechanizmy obiektowe w trzech językach

| Mechanizm | Python | Java | C++ |
|---|---|---|---|
| Hermetyzacja | podkreślenie (`_balance`) to tylko umowa; `@property` do odczytu | `private` i metody `get...`; pilnuje kompilator | `private` i metody `get...`; pilnuje kompilator; `friend` dla wybranej funkcji lub klasy |
| Abstrakcja | `ABC` i `@abstractmethod`; błąd dopiero przy tworzeniu obiektu | `abstract class` i `interface`; błąd kompilacji | metoda z `= 0`; błąd kompilacji |
| Dziedziczenie | `class SavingsAccount(BankAccount)`, `super().__init__(...)` | `extends`, `super(...)` | `: public BankAccount`, konstruktor klasy bazowej w liście inicjalizacyjnej |
| Polimorfizm | podklasa może zmienić każdą metodę | podklasa może zmienić każdą metodę bez `final` | podklasa może zmienić tylko metodę `virtual` |
| Kompozycja | pole `self._fee_policy` | pole `private final FeePolicy feePolicy` | pole `std::unique_ptr<FeePolicy>`: rachunek jest właścicielem obiektu opłaty |
| Przesłanianie metod | ta sama nazwa, bez oznaczenia | `@Override` | `override` |
| Przeciążanie metod | brak; jedna metoda sprawdza typ argumentu (`isinstance`); argumenty domyślne | kilka metod o tej samej nazwie | kilka metod o tej samej nazwie; argumenty domyślne |
| Przeciążanie operatorów | `__add__`, `__eq__`, `__lt__` | brak; metody `plus`, `equals`, `isLessThan` | `operator+`, `operator==`, `operator<`, `operator<<` |
| Generyki i szablony | `Generic[T]` i `TypeVar`: tylko podpowiedź | `Repository<T>`: typ sprawdza kompilator | `template <typename T>`: kompilator robi osobną klasę dla każdego typu |
| Wyrażenia lambda | `lambda t: t.is_income` (jedno wyrażenie) | `t -> t.isIncome()` | `[](const Transaction& t) { return t.isIncome(); }`; w `[]` lista używanych zmiennych |
| Wyjątki | `class BankError(Exception)`; `try/except` | `class BankException extends RuntimeException`; `try/catch` | `class BankError : public std::runtime_error`; `try/catch` |
| Wskaźniki i referencje | każda zmienna to odwołanie do obiektu; wskaźników nie ma | jak w Pythonie | referencje `&`, wskaźniki `*`, `std::unique_ptr`, `std::shared_ptr` |
| Konstruktory i destruktory | `__init__`; `__del__` działa, ale nie wiadomo kiedy | konstruktory; destruktorów nie ma | konstruktory (także kopiujący i przenoszący); destruktor działa w znanym momencie |
| Zarządzanie pamięcią | pamięć zwalnia się sama | pamięć zwalnia się sama | programista decyduje, kto usuwa obiekt |

## 6.2. Ten sam fragment w trzech językach

### Kwoty: dodawanie, porównywanie, sortowanie

| Python | Java | C++ |
|---|---|---|
| `balance + amount` | `balance.plus(amount)` | `balance + amount` |
| `balance < total` | `balance.isLessThan(total)` | `balance < total` |
| `Money(100) == Money(100)` daje `True` | `new Money(100).equals(new Money(100))` daje `true` (a `==` sprawdza, czy to ten sam obiekt) | `Money(100) == Money(100)` daje `true` |
| `sorted(history, key=lambda t: t.amount, reverse=True)` | `sorted.sort(fromLargest)`, gdzie `fromLargest = (a, b) -> b.amount().compareTo(a.amount())` | `std::sort(sorted.begin(), sorted.end(), [](...) { return a.getAmount() > b.getAmount(); })` |

### Wyszukanie klienta (przeciążanie metod)

| Python | Java | C++ |
|---|---|---|
| jedna metoda `get_customer(key)`; gdy `key` jest tekstem (`isinstance(key, str)`), zamienia go na liczbę | dwie metody: `getCustomer(int)` i `getCustomer(String)`; wersję wybiera kompilator | dwie metody: `getCustomer(int)` i `getCustomer(const std::string&)`; wersję wybiera kompilator |

### Przelew: stały przebieg, różne szczegóły

| Python | Java | C++ |
|---|---|---|
| `charge_sender` da się zmienić w podklasie, nic tego nie blokuje | `chargeSender` i `deliver` są `final` | `chargeSender` i `deliver` nie mają `virtual` |
| `extra_fee()` zmienione w `InstantTransfer` | `@Override public Money extraFee()` | `Money extraFee() const override` |
| `schedule_next()` może wywołać każdy | `scheduleNext()` może wywołać każdy | `scheduleNext()` jest prywatne; może je wywołać tylko `BankSystem` (`friend class BankSystem`) |

### Repozytorium

| Python | Java | C++ |
|---|---|---|
| `class Repository(Generic[T])` | `class Repository<T> implements Iterable<T>` | `template <typename T> class Repository` |
| `find(lambda c: ...)` | `find(Predicate<T>)` | `find(Condition)`, gdzie `Condition` to dowolna lambda |
| obiekt usunięty z repozytorium istnieje dalej, jeśli ktoś go jeszcze używa | jak w Pythonie | `remove` usuwa obiekt z pamięci; dalsze korzystanie z niego to błąd |

### Zamykanie systemu

| Python | Java | C++ |
|---|---|---|
| `with BankSystem() as system:`; na końcu bloku Python woła `__exit__`, a ono `close()` | `try (BankSystem system = new BankSystem())`; na końcu bloku Java woła `close()` | `BankSystem system;` jako zmienna lokalna; na końcu bloku C++ woła destruktor `~BankSystem()`, a on `close()` |

## 6.3. Kiedy wychodzi błąd

Ta sama zasada jest w każdym języku sprawdzana w innym momencie:

| Zasada | Python | Java | C++ |
|---|---|---|---|
| nie można utworzyć obiektu klasy abstrakcyjnej | podczas działania (`TypeError`) | kompilator | kompilator |
| kwota w groszach to liczba całkowita | podczas działania (sprawdzenie w `Money.__init__`) | kompilator (`Money(2.5)` się nie skompiluje) | kompilator tylko ostrzega (`2.5` zostałoby obcięte do `2`) |
| pole prywatne | nikt nie sprawdza, to umowa | kompilator | kompilator |
| literówka w nazwie przesłanianej metody | nikt nie sprawdza, powstaje nowa metoda | kompilator (`@Override`) | kompilator (`override`) |
| rachunku nie wolno skopiować | nie dotyczy: `a = b` nie kopiuje obiektu, tylko daje mu drugą nazwę | nie dotyczy, jak w Pythonie | kompilator (`= delete`); bez tego `a = b` skopiowałoby cały rachunek |

Im więcej sprawdza kompilator, tym mniej trzeba sprawdzać samemu. W Pythonie typ kwoty sprawdza kod `Money` i osobny test, a w Javie błędny kod po prostu się nie skompiluje (rozdział 7).

## 6.4. Ilość kodu

Ten sam program (bez testów; liczone linie niepuste, razem z komentarzami):

| | Python | Java | C++ |
|---|---|---|---|
| pliki | 13 | 27 | 23 (`.h` + `.cpp`) |
| linie | 998 | 1308 | 1546 |

Java ma więcej plików, bo każda klasa publiczna musi być w osobnym pliku. Kod jest też dłuższy przez metody `get...` i kilka wersji metody zamiast argumentów domyślnych. C++ ma najwięcej linii, bo każda klasa jest opisana w pliku `.h`, a jej metody są w pliku `.cpp`. Do tego zakazy kopiowania i decyzje o tym, kto usuwa obiekt, trzeba zapisać wprost.
