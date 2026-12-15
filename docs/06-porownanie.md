# 6. Porównanie języków

> **Częściowo do uzupełnienia.** Kolumna Pythona opisuje gotowy kod. Kolumny Javy i C++ zostaną uzupełnione na podstawie gotowych implementacji, żeby opisywały faktyczny kod, a nie plan.

## 6.1. Mechanizmy obiektowe

| Mechanizm | Python | Java | C++ |
|---|---|---|---|
| Klasa abstrakcyjna | `ABC` + `@abstractmethod`; błąd przy tworzeniu obiektu (w czasie działania) | | |
| Interfejs | brak osobnej konstrukcji; klasa abstrakcyjna bez stanu (`FeePolicy`) | | |
| Hermetyzacja | umowa (`_`), zmiana nazwy (`__`); `@property` | | |
| Dziedziczenie | `class B(A)`, `super().__init__(...)` | | |
| Przesłanianie | ta sama nazwa, bez słowa kluczowego | | |
| Polimorfizm | każda metoda działa polimorficznie (wiązanie dynamiczne zawsze) | | |
| Kompozycja | pole z obiektem, np. `self._fee_policy` | | |
| Przeciążanie metod | brak; `@singledispatchmethod` (typ jednego argumentu, w czasie działania), argumenty domyślne, `*args` | | |
| Przeciążanie operatorów | metody specjalne `__add__`, `__eq__`, `__lt__`, … | | |
| Równość i hash | `__eq__` + `__hash__` | | |
| Porządek | `__lt__` + `@total_ordering` | | |
| Generyki | `Generic[T]`, `TypeVar`; tylko podpowiedzi dla narzędzi | | |
| Lambdy | `lambda x: ...`, jedno wyrażenie, domknięcie automatyczne | | |
| Wyjątki | `BankError(Exception)`; `try/except/else/finally`, `raise ... from` | | |
| Rekord danych | `@dataclass(frozen=True)`, `__post_init__` | | |
| Typ wyliczeniowy | `Enum` | | |
| Cykl życia | licznik referencji + odśmiecacz; `with` / `__exit__`; `__del__` bez gwarancji | | |
| Zarządzanie pamięcią | automatyczne | | |
| Kontrola typów | w czasie działania (+ mypy opcjonalnie) | | |

## 6.2. Ten sam fragment w trzech językach

Planowane porównania fragmentów kodu:
1. `Money`: przeciążanie operatorów, równość, porządek, niezmienność.
2. `BankAccount.withdraw`: hermetyzacja salda, wyjątki.
3. `Transfer` i podklasy: klasa abstrakcyjna, przesłanianie, polimorfizm.
4. `Repository<T>`: generyki a szablony.
5. `BankSystem`: przeciążanie metod i zamykanie systemu (`with` / try-with-resources / destruktor).
6. Własność obiektów `Transfer` współdzielonych przez `CyclicTransfer` i `PendingDelivery` (odśmiecacz a `std::shared_ptr`).

## 6.3. Wnioski z porównania

Do uzupełnienia po implementacji w Javie i C++.
