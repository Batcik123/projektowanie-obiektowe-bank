# 6. Porównanie języków

## 6.1. Mechanizmy obiektowe

| Mechanizm | Python | Java | C++ |
|---|---|---|---|
| Klasa abstrakcyjna | `ABC` + `@abstractmethod`; błąd przy tworzeniu obiektu (w czasie działania) | `abstract class`, `abstract` metoda; błąd kompilacji | metoda czysto wirtualna `= 0`; błąd kompilacji |
| Interfejs | brak osobnej konstrukcji; klasa abstrakcyjna bez stanu (`FeePolicy`) | `interface` (`FeePolicy`, funkcyjny); klasa implementuje wiele interfejsów | brak osobnej konstrukcji; klasa z samymi metodami `= 0` (`FeePolicy`); dziedziczenie wielokrotne jest możliwe |
| Hermetyzacja | umowa (`_`), zmiana nazwy (`__`); `@property` | `private` / `protected` / pakietowy / `public`, sprawdzane przez kompilator; gettery | `private` / `protected` / `public`, sprawdzane przez kompilator; `friend` dla wybranych funkcji i klas; metody `const` |
| Dziedziczenie | `class B(A)`, `super().__init__(...)` | `extends`, `super(...)` jako pierwsza instrukcja konstruktora | `class B : public A`, konstruktor bazowy w liście inicjalizacyjnej |
| Przesłanianie | ta sama nazwa, bez słowa kluczowego | `@Override` (kompilator sprawdza, czy metoda bazowa istnieje); `final` blokuje przesłanianie | `override` (kompilator sprawdza); `final` blokuje dalsze dziedziczenie |
| Polimorfizm | każda metoda działa polimorficznie (wiązanie dynamiczne zawsze) | każda metoda niestatyczna i nie-`final` jest wirtualna | tylko metody `virtual`; wywołanie przez wskaźnik lub referencję; wirtualny destruktor |
| Kompozycja | pole z obiektem, np. `self._fee_policy` | pole `private final FeePolicy feePolicy` | pole `std::unique_ptr<FeePolicy>`: rachunek jest właścicielem strategii |
| Przeciążanie metod | brak; `@singledispatchmethod` (typ jednego argumentu, w czasie działania), argumenty domyślne, `*args` | wbudowane, wszystkie parametry, wybór przy kompilacji; brak argumentów domyślnych | wbudowane, wybór przy kompilacji; argumenty domyślne; `= delete` blokuje niechcianą wersję (`bool`) |
| Przeciążanie operatorów | metody specjalne `__add__`, `__eq__`, `__lt__`, … | brak; metody `plus`, `minus`, `isLessThan` | `operator+`, `operator<`, `operator==`, `operator<<` (jako `friend`) |
| Równość i hash | `__eq__` + `__hash__` | `equals()` + `hashCode()` (w rekordach generowane) | `operator==`; encje porównywane adresem (`&a == &b`); hash niepotrzebny (`std::set`, `std::map` używają `<`) |
| Porządek | `__lt__` + `@total_ordering`; `sorted(key=...)` | `Comparable<Money>` (`compareTo`); `Comparator.comparing(...).reversed()` | `operator<`; `std::sort` z lambdą-komparatorem |
| Niezmienność | `__slots__` + blokada `__setattr__`; `frozen=True` | `final class`, pola `final`, brak setterów; `record` | pole `private`, brak setterów, metody `const`; `const Money&` |
| Generyki | `Generic[T]`, `TypeVar`; tylko podpowiedzi dla narzędzi | `<T>`, sprawdzane przy kompilacji, usuwane w czasie działania (*type erasure*); `<A extends BankAccount>`, `? super T` | szablony `template <typename T>`; osobny kod dla każdego `T`; `static_assert` + `is_base_of`; szablony zmiennoargumentowe |
| Lambdy | `lambda x: ...`, jedno wyrażenie, domknięcie bez ograniczeń | `x -> ...` implementuje interfejs funkcyjny; zmienne z otoczenia *effectively final*; referencje `Klasa::new` | `[przechwytywanie](parametry) { ... }`, jawna lista przechwytywania; `std::function` |
| Klasa jako argument | klasa jest obiektem: `open_account(SavingsAccount)` | referencja do konstruktora: `openAccount(SavingsAccount::new)` | argument szablonu: `openAccount<SavingsAccount>()`; wskaźnik do funkcji `&createTransfer<InstantTransfer>` |
| Wyjątki | `BankError(Exception)`; `try/except/else/finally`, `raise ... from` | `BankException extends RuntimeException` (niekontrolowany); `try/catch/finally`, przyczyna w konstruktorze | `BankError : std::runtime_error`; `try/catch` (bez `finally`), łapanie przez referencję; `std::throw_with_nested` |
| Rekord danych | `@dataclass(frozen=True)`, `__post_init__` | `record`, konstruktor kompaktowy | zwykła klasa z konstruktorem walidującym (`Transaction`); `struct` (`PendingDelivery`) |
| Typ wyliczeniowy | `Enum` | `enum` z polem, konstruktorem i metodą | `enum class` (bez pól i metod) + funkcja `label()` |
| Kolekcje | `list`, `dict`, `set` | `List`, `Map` (`LinkedHashMap`), `Set` (`HashSet`); kopie niemodyfikowalne | `std::vector`, `std::map`, `std::set`; zwracane kopie |
| Cykl życia | licznik referencji + odśmiecacz; `with` / `__exit__`; `__del__` bez gwarancji | odśmiecacz; `try-with-resources` + `AutoCloseable`; brak destruktorów | konstruktor i destruktor w znanym momencie; RAII (`~BankSystem`, `CustomerSession`); kopiowanie i przenoszenie |
| Zarządzanie pamięcią | automatyczne | automatyczne | ręczne decyzje o własności: `unique_ptr`, `shared_ptr`, wskaźniki bez własności |
| Kontrola typów | w czasie działania (+ mypy opcjonalnie) | przy kompilacji | przy kompilacji, także `explicit`, `= delete`, `static_assert` |

## 6.2. Ten sam fragment w trzech językach

### `Money`: dodawanie i porównywanie

| Python | Java | C++ |
|---|---|---|
| `balance + amount` | `balance.plus(amount)` | `balance + amount` |
| `balance < total` | `balance.isLessThan(total)` albo `balance.compareTo(total) < 0` | `balance < total` |
| `Money(100) == Money(100)` → `True` | `new Money(100).equals(new Money(100))` → `true`; `==` porównuje referencje | `Money(100) == Money(100)` → `true`; adresy porównuje się jawnie: `&a == &b` |
| `sorted(history, key=lambda t: t.amount, reverse=True)` | `history.stream().sorted(Comparator.comparing(Transaction::amount).reversed())` | `std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.getAmount() > b.getAmount(); })` |

### Przeciążanie: wyszukanie klienta

| Python | Java | C++ |
|---|---|---|
| jedna nazwa `get_customer`, wersje zarejestrowane przez `@get_customer.register(int)` i `(str)`; wybór w czasie działania; osobna wersja dla `bool` | dwie metody `getCustomer(int)` i `getCustomer(String)`; wybór przy kompilacji; `boolean` się nie skompiluje | metody dla `int`, `std::string` i `const char*`; wybór przy kompilacji; `bool` zamienia się niejawnie w `int`, więc wersja `getCustomer(bool) = delete` zamienia takie wywołanie w błąd kompilacji |

### Zamykanie systemu

| Python | Java | C++ |
|---|---|---|
| `with BankSystem() as system:` → `__exit__` → `close()` | `try (BankSystem system = new BankSystem())` → `close()` | `BankSystem system;` na stosie → przy wyjściu z zakresu `~BankSystem()` → `close()` |

### Przelew: wspólny przebieg i metody nadpisywane

| Python | Java | C++ |
|---|---|---|
| `class Transfer(ABC)`, `@property @abstractmethod name`; `charge_sender` może zostać nadpisane (brak blokady) | `abstract class Transfer`, `abstract String getName()`; `final` przy `chargeSender` i `deliver` | `virtual std::string getName() const = 0`; `chargeSender` i `deliver` bez `virtual`, więc nie działają polimorficznie |
| `extra_fee()` nadpisane w `InstantTransfer` | `@Override public Money extraFee()` | `Money extraFee() const override` |
| `CyclicTransfer` trzyma `Transfer` (zwykła referencja Pythona) | pole `private final Transfer transfer` | `std::shared_ptr<Transfer>`: przelew współdzielony z kolejką dostaw |
| `schedule_next()` publiczne | `scheduleNext()` publiczne | `scheduleNext()` prywatne, `friend class BankSystem` |

### Repozytorium generyczne

| Python | Java | C++ |
|---|---|---|
| `class Repository(Generic[T])`; `T` tylko dla narzędzi (mypy) | `class Repository<T> implements Iterable<T>`; `T` sprawdzane przy kompilacji, potem usuwane | `template <typename T> class Repository`; osobna klasa dla każdego `T`, cały kod w nagłówku |
| `get_all()` zwraca kopię listy | `List.copyOf(items)` (niemodyfikowalna) | `std::vector<T*>`: wskaźniki bez własności |
| `find(lambda c: ...)` | `find(Predicate<? super T>)` | `template <typename Condition> find(Condition)` |
| obiekty żyją, dopóki ktoś ma do nich referencję | jak w Pythonie (odśmiecacz) | repozytorium jest **właścicielem** (`unique_ptr`): `remove` usuwa obiekt z pamięci, kopiowanie repozytorium zablokowane |

### Własność obiektów

| Python | Java | C++ |
|---|---|---|
| nie trzeba o niej myśleć: licznik referencji i odśmiecacz | nie trzeba o niej myśleć: odśmiecacz | trzeba ją zaprojektować: `unique_ptr` (kompozycja), wskaźnik lub referencja bez własności (agregacja, asocjacja), `shared_ptr` (własność wspólna) |
| obiekt usunięty z listy dalej istnieje, jeśli ktoś go trzyma | jak w Pythonie | obiekt usunięty z repozytorium przestaje istnieć; dalsze użycie wskaźnika to błąd |

## 6.3. Wnioski z porównania

Porównanie tych samych klas w trzech językach pokazuje kilka powtarzających się wzorców.

**1. Kiedy wykrywany jest błąd.** Ta sama reguła jest w każdym języku sprawdzana w innym momencie:

| Reguła | Python | Java | C++ |
|---|---|---|---|
| nie można utworzyć obiektu klasy abstrakcyjnej | w czasie działania (`TypeError`) | kompilator | kompilator |
| kwota to całkowita liczba groszy | w czasie działania (kontrola typu w `Money.__init__`) | kompilator (`long`) | kompilator (`long long`, `explicit`) |
| pole prywatne | umowa (`_`, `__`) | kompilator | kompilator |
| `get_customer(True)` | w czasie działania (osobna wersja dla `bool`) | kompilator (brak konwersji) | kompilator (`= delete`) |
| encji nie można przypadkiem skopiować | nie dotyczy: przypisanie kopiuje referencję, nie obiekt | nie dotyczy: jak w Pythonie | kompilator (`= delete`); przypisanie domyślnie kopiuje cały obiekt |

Im więcej sprawdza kompilator, tym mniej kodu obronnego i testów potrzeba: w Pythonie kontrola typów jest w kodzie `Money` i w testach, w Javie i C++ błędny kod po prostu się nie kompiluje.

**2. Te same pojęcia, różne środki.** Każdy wymagany mechanizm dało się zrealizować w każdym języku, ale innymi środkami:
- przeciążanie metod: wbudowane w Javie i C++, w Pythonie zastąpione przez `@singledispatchmethod` i argumenty domyślne;
- przeciążanie operatorów: w Pythonie i C++ (`+`, `<`), w Javie zastąpione metodami (`plus`, `isLessThan`);
- interfejs: osobna konstrukcja tylko w Javie; w Pythonie i C++ to klasa abstrakcyjna bez stanu;
- klasa jako argument: w Pythonie klasa jest obiektem, w Javie przekazuje się referencję do konstruktora (`SavingsAccount::new`), w C++ typ jest argumentem szablonu (`openAccount<SavingsAccount>()`);
- generyczność: w Pythonie tylko podpowiedź dla narzędzi, w Javie sprawdzana przy kompilacji i usuwana (*type erasure*), w C++ osobny kod dla każdego typu.

**3. Cykl życia obiektu.** To największa różnica między językami. W Pythonie i Javie pamięcią zarządza środowisko, a moment usunięcia obiektu nie jest znany, więc zamknięcie systemu wymaga jawnej konstrukcji (`with`, `try-with-resources`). W C++ moment zniszczenia obiektu jest znany, więc to samo robi destruktor (RAII), a `finally` nie jest potrzebne. W zamian C++ wymaga zaprojektowania własności każdego obiektu (`unique_ptr`, `shared_ptr`, wskaźniki bez własności), czego dwa pozostałe języki nie wymagają wcale.

**4. Polimorfizm domyślny i jawny.** W Pythonie i Javie każda metoda instancji jest wirtualna, a ograniczenie trzeba dodać (`final` w Javie, w Pythonie nie da się). W C++ jest odwrotnie: metoda jest polimorficzna tylko z `virtual`. Ten sam projekt (stały przebieg przelewu, zmienne szczegóły) wymaga więc `final` w Javie i po prostu braku `virtual` w C++.

**5. Ilość kodu.** Ten sam program (bez testów, linie niepuste razem z komentarzami) to:

| | Python | Java | C++ |
|---|---|---|---|
| pliki | 13 | 27 | 23 (`.h` + `.cpp`) |
| linie | 1016 | 1264 | 1546 |

Java ma więcej plików (jedna klasa publiczna na plik) i dłuższe zapisy (gettery, przeciążenia zamiast argumentów domyślnych). C++ ma najwięcej linii, bo każda klasa ma deklarację w nagłówku i definicje w pliku `.cpp`, a decyzje o kopiowaniu i własności są zapisane jawnie.
