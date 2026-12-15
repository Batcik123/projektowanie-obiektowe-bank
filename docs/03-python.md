# 3. Implementacja w Pythonie

Kod: folder [`python`](../python). Wymagany Python 3.9 lub nowszy, bez dodatkowych bibliotek.

## 3.1. Wymagane mechanizmy i miejsca ich użycia

| Wymaganie | Gdzie w kodzie |
|---|---|
| Klasy abstrakcyjne `ABC` i `@abstractmethod` | `BankAccount`, `FeePolicy`, `Transfer` |
| Hermetyzacja, `@property` | prywatne saldo `__balance` z właściwością tylko do odczytu; `Instrument.price` z setterem sprawdzającym cenę; kolekcje zwracane jako kopie |
| Dziedziczenie i `super()` | 4 rodzaje rachunków, 3 strategie opłat, 3 rodzaje przelewów |
| Metody specjalne `__init__`, `__str__`, `__eq__`, `__add__` | `Money` (oraz `__sub__`, `__mul__`, `__floordiv__`, `__lt__`, `__hash__`, `__repr__`); `__str__` w prawie każdej klasie |
| `dataclass` | `Transaction` i `PendingDelivery` (`frozen=True`), walidacja w `__post_init__` |
| `Generic` i `TypeVar` | `Repository[T]`; funkcja `ConsoleApp._choose` zwracająca element typu `T` |
| Wyrażenia lambda | filtrowanie i sortowanie historii (`sorted(..., key=lambda t: t.amount)`), wyszukiwanie w repozytoriach, opisy elementów list w menu |
| Kolekcje | `list` (repozytoria), `dict` (portfel), `set` (unikalne symbole instrumentów) |
| Obsługa wyjątków | `BankError` → `InsufficientFundsError`; `try/except`, `try/except/else`, `try/finally`, `raise ... from` |
| Zarządzanie cyklem życia obiektów | `__init__`; menedżer kontekstu `BankSystem` (`__enter__`/`__exit__`, `close()`); `__del__` jako zabezpieczenie; sesja klienta przez `@contextmanager` |
| Przeciążanie metod (tabela ogólna zadania) | `@singledispatchmethod`: `get_customer(int/str/bool)`, `get_accounts(Bank/Customer)`; argumenty domyślne |

## 3.2. Klasy abstrakcyjne

```python
class BankAccount(ABC):
    @property
    @abstractmethod
    def type_name(self) -> str:
        """Nazwa rodzaju rachunku. Każda podklasa musi ją podać."""
```
Utworzenie `BankAccount(...)` albo podklasy bez `type_name` kończy się błędem `TypeError`. Python sprawdza to przy tworzeniu obiektu, a nie przy kompilacji.

Nie każda metoda bazowa jest abstrakcyjna. `end_of_month` ma pustą implementację domyślną, bo nadpisuje ją tylko `SavingsAccount`. `extra_fee()` i `delivery_delay()` w `Transfer` mają wartości domyślne, bo zmieniają je tylko niektóre przelewy.

## 3.3. Hermetyzacja

```python
self.__balance = Money(0)          # name mangling: _BankAccount__balance

@property
def balance(self) -> Money:        # bez settera: account.balance = ... → AttributeError
    return self.__balance
```
- `_nazwa` to umowa („nie używać z zewnątrz”), `__nazwa` dodatkowo zmienia nazwę atrybutu. Saldo jest niewidoczne nawet dla podklas, więc `SavingsAccount` dopisuje odsetki przez `deposit()`, a każda zmiana salda przechodzi przez sprawdzenie kwoty i zapis w historii.
- Python nie wymusza prywatności tak jak kompilator C++ czy Javy. Zmiana nazwy chroni przed przypadkowym, a nie celowym dostępem.
- `Instrument` używa settera także w konstruktorze (`self.price = price`), więc reguła „cena większa od zera” jest zapisana w jednym miejscu.
- `Repository.get_all()`, `Customer.accounts` i `BankAccount.history` zwracają kopie list. Wpisy historii (`Transaction`) są niezmienne.

## 3.4. Dziedziczenie, `super()` i polimorfizm

```python
class InternalTransfer(Transfer):
    def __init__(self, source, target, amount):
        super().__init__(source, target, amount)      # wspólne warunki
        if source.owner.bank is not target.owner.bank:  # warunek tej klasy
            raise BankError("Przelew wewnętrzny działa tylko w jednym banku.")
```
`BankSystem.execute_transfer` i `BankSystem.next_day` wywołują metody (`charge_sender`, `delivery_delay`, `end_of_month`) bez sprawdzania typu obiektu. Każda klasa odpowiada po swojemu.

W Pythonie nadpisanie metody nie wymaga słowa kluczowego (jak `override` czy `@Override`); wystarczy ta sama nazwa.

## 3.5. Kompozycja

`BankAccount` zawiera obiekt `FeePolicy` i przekazuje mu obliczenie opłaty:
```python
def calculate_fee(self, amount: Money) -> Money:
    return self._fee_policy.calculate_fee(amount)
```
Rachunek firmowy dostaje strategię w konstruktorze, wybraną przez klienta: `customer.open_account(BusinessAccount, FixedFee(Money(200)))`. `CyclicTransfer` w ten sam sposób zawiera dowolny obiekt `Transfer`.

## 3.6. Metody specjalne i przeciążanie operatorów (`Money`)

```python
@total_ordering
class Money:
    __slots__ = ("_grosze",)

    def __add__(self, other: Money) -> Money:
        return Money(self._grosze + other._grosze)

    def __eq__(self, other: object) -> bool:
        if not isinstance(other, Money):
            return NotImplemented
        return self._grosze == other._grosze

    def __hash__(self) -> int:
        return hash(self._grosze)
```
- Dozwolone są tylko sensowne działania: `Money ± Money`, `Money * int`, `Money // int`. Nie ma `Money * Money` ani `Money / int` (ułamki grosza).
- Zdefiniowanie `__eq__` ustawia `__hash__` na `None`, dlatego `__hash__` jest napisany ręcznie. `@total_ordering` dopisuje `<=`, `>`, `>=` na podstawie `__eq__` i `__lt__`.
- `__eq__` zwraca `NotImplemented` dla obcych typów, żeby Python mógł zapytać drugi obiekt.
- Niezmienność: `__slots__` pozwala tylko na jedno pole, a `__setattr__` i `__delattr__` zgłaszają błąd. Konstruktor ustawia pole raz przez `object.__setattr__`.
- Konstruktor odrzuca typ inny niż `int` (`TypeError`, błąd programisty) i wartość ujemną (`BankError`, reguła biznesowa).

## 3.7. `dataclass` i `Enum`

```python
@dataclass(frozen=True)
class Transaction:
    day: int
    kind: TransactionType
    amount: Money
    description: str

    def __post_init__(self) -> None:
        if self.day < 1:
            raise BankError("Dzień musi być liczbą od 1.")
        if self.amount.is_zero():
            raise BankError("Transakcja musi mieć kwotę większą od zera.")
```
Dekorator generuje `__init__`, `__repr__`, `__eq__`, a przy `frozen=True` także `__hash__`. Wpisy historii są niezmienne. `CyclicTransfer` celowo nie jest dataclassą, bo ma zmieniający się harmonogram chroniony regułami.

`TransactionType(Enum)` to zamknięty zbiór rodzajów wpisów (`DEPOSIT`, `WITHDRAWAL`, `FEE`) z polskimi etykietami w `.value`.

## 3.8. `Generic` i `TypeVar`

```python
T = TypeVar("T")

class Repository(Generic[T]):
    def find(self, condition: Callable[[T], bool]) -> list[T]:
        return [item for item in self._items if condition(item)]
```
Użycia: `Repository[Bank]`, `Repository[Customer]`, `Repository[Instrument]`, `Repository[CyclicTransfer]`, `Repository[Transaction]`. Typy generyczne w Pythonie sprawdzają tylko narzędzia zewnętrzne (np. mypy). W czasie działania `Repository[Bank]()` to zwykły obiekt `Repository`.

## 3.9. Wyrażenia lambda

```python
account.find_transactions(lambda t: t.is_income)                        # tylko wpływy
self._customers.find(lambda customer: customer.id == customer_id)        # domknięcie
self._choose(self._system.get_banks(), lambda bank: bank.name)           # opis elementu listy
```
Lambda korzysta ze zmiennych otaczającej metody (domknięcie). Tam, gdzie wystarcza istniejąca funkcja, przekazywana jest ona sama, np. `str`.

## 3.10. Wyjątki

```
Exception
 └── BankError                   ← naruszenie reguły biznesowej, pokazywane użytkownikowi
      └── InsufficientFundsError ← brak środków
```
- Domena tylko zgłasza wyjątki. Interfejs łapie `BankError` w jednym miejscu (pętla menu). Błędy programistyczne (`TypeError`, `AttributeError`) nie są łapane, więc są widoczne.
- `withdraw` najpierw sprawdza, potem zmienia stan, więc po wyjątku nic się nie zmienia.
- `raise BankError(...) from error` zachowuje pierwotny `ValueError` jako przyczynę (`__cause__`).
- `try/except/else` przy przelewach cyklicznych: `else` wykonuje się tylko wtedy, gdy nie było wyjątku.
- `try/finally` w sesji klienta: wylogowanie następuje zawsze.

## 3.11. Cykl życia obiektów

| Mechanizm | Zastosowanie |
|---|---|
| `__init__` | spójny stan początkowy; np. klient od razu ma rachunek osobisty |
| `__enter__` / `__exit__` | `with BankSystem() as system:` w `main.py`; `__exit__` zawsze wywołuje `close()` i zwraca `False`, czyli nie ukrywa wyjątku |
| `close()` | dostarcza przelewy w drodze; ponowne wywołanie nic nie robi; po zamknięciu operacje systemu zgłaszają `BankError` |
| `__del__` | tylko zabezpieczenie: Python nie gwarantuje, kiedy (ani czy) zostanie wywołany, np. przy cyklach referencji albo przy zamykaniu interpretera |
| `@contextmanager` | sesja klienta w `ConsoleApp._logged_in`: kod przed `yield` loguje, `finally` wylogowuje |

W Pythonie obiekty usuwa automatycznie licznik referencji i odśmiecacz cykli. Dlatego sprzątanie, które musi nastąpić w określonym momencie, jest jawne (`with`, `close()`), a nie oparte na destruktorze.

## 3.12. Przeciążanie metod

Python nie ma przeciążania: druga definicja metody o tej samej nazwie zastępuje pierwszą. Ten sam efekt uzyskano trzema sposobami:

| Sposób | Przykład |
|---|---|
| argumenty domyślne | `deposit(day, amount, description="Wpłata")`, `withdraw(..., extra_fee=Money(0))` |
| zmienna liczba argumentów | `Customer.open_account(account_class, *args)` |
| `@singledispatchmethod` | `get_customer(int)`, `get_customer(str)`, `get_customer(bool)`; `get_accounts(Bank)`, `get_accounts(Customer)` |

```python
@singledispatchmethod
def get_customer(self, key: object) -> Customer:
    raise TypeError(...)

@get_customer.register(int)
def _(self, customer_id: int) -> Customer: ...

@get_customer.register(str)
def _(self, text: str) -> Customer: ...      # zamienia tekst na liczbę i wywołuje wersję int
```
Wersja wybierana jest w czasie działania programu na podstawie typu pierwszego argumentu (po `self`). Osobna wersja dla `bool` jest potrzebna, bo `bool` jest podklasą `int`.

## 3.13. Podsumowanie cech Pythona widocznych w projekcie

- Kontrola typów i abstrakcyjności odbywa się w czasie działania programu, a podpowiedzi typów sprawdzają tylko narzędzia zewnętrzne.
- Prywatność jest umową (`_`, `__`), a nie ograniczeniem kompilatora.
- Klasy i funkcje są zwykłymi obiektami: można je przekazywać jako argumenty (`open_account(BusinessAccount, ...)`, `_make_transfer(InstantTransfer, ...)`, `_choose(items, str)`).
- Pamięcią zarządza interpreter; przewidywalne sprzątanie wymaga `with`.
