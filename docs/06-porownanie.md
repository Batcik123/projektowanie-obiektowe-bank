# 6. Porównanie języków

> **Częściowo do uzupełnienia.** Kolumny Pythona i Javy opisują gotowy kod. Kolumna C++ zostanie uzupełniona na podstawie gotowej implementacji, żeby opisywała faktyczny kod, a nie plan.

## 6.1. Mechanizmy obiektowe

| Mechanizm | Python | Java | C++ |
|---|---|---|---|
| Klasa abstrakcyjna | `ABC` + `@abstractmethod`; błąd przy tworzeniu obiektu (w czasie działania) | `abstract class`, `abstract` metoda; błąd kompilacji | |
| Interfejs | brak osobnej konstrukcji; klasa abstrakcyjna bez stanu (`FeePolicy`) | `interface` (`FeePolicy`, funkcyjny); klasa implementuje wiele interfejsów | |
| Hermetyzacja | umowa (`_`), zmiana nazwy (`__`); `@property` | `private` / `protected` / pakietowy / `public`, sprawdzane przez kompilator; gettery | |
| Dziedziczenie | `class B(A)`, `super().__init__(...)` | `extends`, `super(...)` jako pierwsza instrukcja konstruktora | |
| Przesłanianie | ta sama nazwa, bez słowa kluczowego | `@Override` (kompilator sprawdza, czy metoda bazowa istnieje); `final` blokuje przesłanianie | |
| Polimorfizm | każda metoda działa polimorficznie (wiązanie dynamiczne zawsze) | każda metoda niestatyczna i nie-`final` jest wirtualna | |
| Kompozycja | pole z obiektem, np. `self._fee_policy` | pole `private final FeePolicy feePolicy` | |
| Przeciążanie metod | brak; `@singledispatchmethod` (typ jednego argumentu, w czasie działania), argumenty domyślne, `*args` | wbudowane, wszystkie parametry, wybór przy kompilacji; brak argumentów domyślnych | |
| Przeciążanie operatorów | metody specjalne `__add__`, `__eq__`, `__lt__`, … | brak; metody `plus`, `minus`, `isLessThan` | |
| Równość i hash | `__eq__` + `__hash__` | `equals()` + `hashCode()` (w rekordach generowane) | |
| Porządek | `__lt__` + `@total_ordering`; `sorted(key=...)` | `Comparable<Money>` (`compareTo`); `Comparator.comparing(...).reversed()` | |
| Niezmienność | `__slots__` + blokada `__setattr__`; `frozen=True` | `final class`, pola `final`, brak setterów; `record` | |
| Generyki | `Generic[T]`, `TypeVar`; tylko podpowiedzi dla narzędzi | `<T>`, sprawdzane przy kompilacji, usuwane w czasie działania (*type erasure*); `<A extends BankAccount>`, `? super T` | |
| Lambdy | `lambda x: ...`, jedno wyrażenie, domknięcie bez ograniczeń | `x -> ...` implementuje interfejs funkcyjny; zmienne z otoczenia *effectively final*; referencje `Klasa::new` | |
| Klasa jako argument | klasa jest obiektem: `open_account(SavingsAccount)` | referencja do konstruktora: `openAccount(SavingsAccount::new)` | |
| Wyjątki | `BankError(Exception)`; `try/except/else/finally`, `raise ... from` | `BankException extends RuntimeException` (niekontrolowany); `try/catch/finally`, przyczyna w konstruktorze | |
| Rekord danych | `@dataclass(frozen=True)`, `__post_init__` | `record`, konstruktor kompaktowy | |
| Typ wyliczeniowy | `Enum` | `enum` z polem, konstruktorem i metodą | |
| Kolekcje | `list`, `dict`, `set` | `List`, `Map` (`LinkedHashMap`), `Set` (`HashSet`); kopie niemodyfikowalne | |
| Cykl życia | licznik referencji + odśmiecacz; `with` / `__exit__`; `__del__` bez gwarancji | odśmiecacz; `try-with-resources` + `AutoCloseable`; brak destruktorów | |
| Zarządzanie pamięcią | automatyczne | automatyczne | |
| Kontrola typów | w czasie działania (+ mypy opcjonalnie) | przy kompilacji | |

## 6.2. Ten sam fragment w trzech językach

### `Money`: dodawanie i porównywanie

| Python | Java |
|---|---|
| `balance + amount` | `balance.plus(amount)` |
| `balance < total` | `balance.isLessThan(total)` albo `balance.compareTo(total) < 0` |
| `Money(100) == Money(100)` → `True` | `new Money(100).equals(new Money(100))` → `true`; `==` porównuje referencje |
| `sorted(history, key=lambda t: t.amount, reverse=True)` | `history.stream().sorted(Comparator.comparing(Transaction::amount).reversed())` |

### Przeciążanie: wyszukanie klienta

| Python | Java |
|---|---|
| jedna nazwa `get_customer`, wersje zarejestrowane przez `@get_customer.register(int)` i `(str)`; wybór w czasie działania; osobna wersja dla `bool` | dwie metody `getCustomer(int)` i `getCustomer(String)`; wybór przy kompilacji; `boolean` się nie skompiluje |

### Zamykanie systemu

| Python | Java |
|---|---|
| `with BankSystem() as system:` → `__exit__` → `close()` | `try (BankSystem system = new BankSystem())` → `close()` |

Pozostałe porównania (`Transfer`, `Repository<T>`, własność obiektów w C++) zostaną dodane razem z kolumną C++.

## 6.3. Wnioski z porównania

Do uzupełnienia po implementacji w C++.
