# 3. Wersja w Pythonie

Kod: folder [`python`](../python). Wystarczy Python 3.9 lub nowszy, bez dodatkowych bibliotek.

## 3.1. Wymagania zadania i miejsca w kodzie

| Wymaganie | Gdzie w kodzie |
|---|---|
| Klasy abstrakcyjne `ABC` i `@abstractmethod` | `BankAccount`, `FeePolicy`, `Transfer` |
| Hermetyzacja, `@property` | prywatne saldo `__balance`, które można tylko odczytać; cena instrumentu z setterem, który ją sprawdza; listy zwracane jako kopie |
| Dziedziczenie i `super()` | 4 rodzaje rachunków, 3 rodzaje opłat, 3 rodzaje przelewów |
| Metody specjalne `__init__`, `__str__`, `__eq__`, `__add__` | `Money` (także `__sub__`, `__mul__`, `__floordiv__`, `__lt__`, `__le__`); `__str__` w prawie każdej klasie |
| `dataclass` | `Transaction` i `PendingDelivery` |
| `Generic` i `TypeVar` | `Repository[T]`; metoda `ConsoleApp._choose` |
| Wyrażenia lambda | filtry i sortowanie historii, wyszukiwanie w repozytoriach, opisy pozycji w menu |
| Obsługa wyjątków | `BankError` i `InsufficientFundsError`; `try/except` w menu i przy przelewach cyklicznych |
| Cykl życia obiektów | `__init__`; `with BankSystem() as system:` (`__enter__`, `__exit__`, `close()`); `__del__` jako zabezpieczenie |
| Przeciążanie metod (tabela ogólna zadania) | `get_customer` i `get_accounts` sprawdzają typ argumentu; argumenty domyślne |

## 3.2. Klasy abstrakcyjne

```python
class BankAccount(ABC):
    @property
    @abstractmethod
    def type_name(self) -> str:
        """Nazwa rodzaju rachunku. Każda podklasa musi ją podać."""
```

Klasa dziedziczy po `ABC`, a metoda z `@abstractmethod` nie ma treści. Każda podklasa musi ją napisać. Próba utworzenia obiektu `BankAccount` kończy się błędem `TypeError`. Python sprawdza to dopiero przy uruchomieniu programu, a nie wcześniej.

Nie każda metoda klasy bazowej jest abstrakcyjna. `end_of_month` ma w `BankAccount` pustą wersję, bo coś robi tylko rachunek oszczędnościowy.

## 3.3. Hermetyzacja i `@property`

```python
self.__balance = Money(0)

@property
def balance(self) -> Money:
    return self.__balance
```

- Python nie ma słowa `private`. Jedno podkreślenie (`_number`) to tylko umowa: „nie ruszaj z zewnątrz”.
- Przy dwóch podkreśleniach (`__balance`) Python zmienia nazwę pola, więc trudniej dostać się do niego przez przypadek. Saldo jest ukryte nawet przed podklasami, dlatego `SavingsAccount` dopisuje odsetki zwykłą wpłatą (`deposit`).
- `@property` pozwala odczytać saldo jak zwykłe pole: `account.balance`. Nie ma settera, więc `account.balance = ...` kończy się błędem.
- `Instrument.price` ma setter, który odrzuca cenę zero. Konstruktor też ustawia cenę przez setter, więc ta zasada jest zapisana tylko raz.
- Listy rachunków i historia są zwracane jako kopie, więc nikt z zewnątrz ich nie zmieni.

## 3.4. Dziedziczenie i `super()`

```python
class InternalTransfer(Transfer):
    def __init__(self, source, target, amount):
        super().__init__(source, target, amount)            # wspólne sprawdzenia z klasy Transfer
        if source.owner.bank is not target.owner.bank:      # dodatkowy warunek tej klasy
            raise BankError("Przelew wewnętrzny działa tylko w jednym banku.")
```

`super().__init__(...)` wywołuje konstruktor klasy bazowej. W Pythonie przesłonięcie metody nie wymaga żadnego słowa kluczowego. Wystarczy w podklasie napisać metodę o tej samej nazwie.

## 3.5. Kompozycja i polimorfizm

```python
class BankAccount(ABC):
    def calculate_fee(self, amount: Money) -> Money:
        return self._fee_policy.calculate_fee(amount)

class PercentFee(FeePolicy):
    def calculate_fee(self, amount: Money) -> Money:
        return amount * self._percent // 100
```

Rachunek ma w sobie obiekt opłaty (kompozycja) i to jego pyta o opłatę. Każda klasa opłaty (`NoFee`, `FixedFee`, `PercentFee`) liczy ją inaczej. Rachunek firmowy dostaje opłatę przy otwieraniu, np. `customer.open_business_account(FixedFee(Money(200)))`.

Tak samo działa wysyłanie przelewu w menu. Metoda `_send(transfer)` przyjmuje dowolny przelew i nie sprawdza, jaki to rodzaj. O opłatę i termin dostarczenia pyta sam obiekt.

## 3.6. Metody specjalne i przeciążanie operatorów (`Money`)

```python
class Money:
    def __init__(self, grosze: int) -> None:
        if not isinstance(grosze, int):
            raise TypeError("Kwota musi być liczbą całkowitą groszy.")
        if grosze < 0:
            raise BankError("Kwota nie może być ujemna.")
        self._grosze = grosze

    def __add__(self, other: Money) -> Money:
        return Money(self._grosze + other._grosze)

    def __eq__(self, other: object) -> bool:
        if not isinstance(other, Money):
            return False
        return self._grosze == other._grosze

    def __lt__(self, other: Money) -> bool:
        return self._grosze < other._grosze
```

- Metody z dwoma podkreśleniami po obu stronach Python wywołuje sam: `a + b` to `a.__add__(b)`, `a == b` to `a.__eq__(b)`, `a < b` to `a.__lt__(b)`, a `print(a)` używa `__str__`.
- Są tylko działania, które mają sens dla pieniędzy: kwota + kwota, kwota − kwota, kwota × liczba, kwota // liczba. Nie ma mnożenia kwoty przez kwotę.
- Python nie sprawdza typów sam, dlatego konstruktor sprawdza, czy kwota jest liczbą całkowitą (`TypeError`), i czy nie jest ujemna (`BankError`).
- Każde działanie tworzy nowy obiekt `Money`, więc istniejąca kwota nigdy się nie zmienia.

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

`@dataclass` sam pisze konstruktor `__init__` i porównywanie `__eq__` na podstawie listy pól. `frozen=True` sprawia, że wpisu w historii nie da się zmienić. `__post_init__` wywołuje się zaraz po konstruktorze i sprawdza dane.

`TransactionType(Enum)` to stała lista rodzajów wpisów: `DEPOSIT` (wpływ), `WITHDRAWAL` (wydatek), `FEE` (opłata).

## 3.8. `Generic` i `TypeVar`

```python
T = TypeVar("T")

class Repository(Generic[T]):
    def find(self, condition: Callable[[T], bool]) -> list[T]:
        return [item for item in self._items if condition(item)]
```

`T` oznacza „dowolny typ”. `Repository[Customer]` przechowuje klientów, a `Repository[Bank]` banki. Python nie sprawdza tych typów podczas działania programu. To podpowiedź dla programisty i edytora kodu.

## 3.9. Wyrażenia lambda

```python
account.find_transactions(lambda t: t.is_income)                       # tylko wpływy
sorted(self._history, key=lambda t: t.amount, reverse=True)            # od największej kwoty
self._customers.find(lambda customer: customer.id == key)              # klient o podanym numerze
```

Lambda to krótka funkcja bez nazwy, podawana jako argument. Może korzystać ze zmiennych metody, w której powstała, np. `key` w ostatnim przykładzie. Sortowanie po kwocie działa, bo `Money` ma `__lt__`.

## 3.10. Wyjątki

```
Exception
 └── BankError                   ← naruszenie zasady banku, komunikat dla użytkownika
      └── InsufficientFundsError ← brak środków
```

- Klasy banku tylko zgłaszają wyjątki (`raise`). Menu łapie `BankError` w jednym miejscu, w pętli menu, i wypisuje komunikat. Program działa dalej.
- `withdraw` najpierw wszystko sprawdza, a dopiero potem zmienia saldo. Po wyjątku saldo i historia są takie same jak przed operacją.
- Przelew cykliczny, któremu zabrakło pieniędzy, jest pomijany: `try/except` zamienia błąd na komunikat „pominięto”.
- Gdy użytkownik wpisze tekst zamiast liczby, `int()` zgłasza błąd Pythona `ValueError`. `try/except` zamienia go na `BankError` z czytelnym komunikatem (np. w `get_customer`).
- Błędy programisty, np. `TypeError`, nie są łapane, żeby było je widać.

## 3.11. Cykl życia obiektów

```python
with BankSystem() as system:
    add_sample_data(system)
    ConsoleApp(system).run()
```

| Mechanizm | Do czego służy |
|---|---|
| `__init__` | przygotowuje nowy obiekt; np. nowy klient od razu dostaje rachunek osobisty |
| `__enter__` / `__exit__` | pozwalają użyć systemu w bloku `with`; na końcu bloku `__exit__` zawsze woła `close()`, także po błędzie |
| `close()` | dostarcza przelewy, które są jeszcze w drodze; po zamknięciu system nie przyjmuje operacji |
| `__del__` | tylko zabezpieczenie: Python nie obiecuje, kiedy ta metoda się wykona |

Python sam usuwa z pamięci obiekty, których nikt już nie używa, ale nie wiadomo dokładnie kiedy. Dlatego zamknięcie systemu jest jawne: `with` i `close()`.

## 3.12. Przeciążanie metod

Python nie ma przeciążania metod. Druga metoda o tej samej nazwie zastępuje pierwszą. Ten sam efekt daje jedna metoda, która sprawdza typ argumentu:

```python
def get_customer(self, key: int | str) -> Customer:
    if isinstance(key, str):
        try:
            key = int(key)
        except ValueError:
            raise BankError("Numer klienta musi być liczbą.")
    ...
```

Tak samo `get_accounts(owner)` działa dla banku i dla klienta, a dla innego typu zgłasza `TypeError`. Zamiast kilku wersji `deposit` Python ma argument domyślny: `deposit(day, amount, description="Wpłata")`.

## 3.13. Podsumowanie

- Python sprawdza typy i klasy abstrakcyjne dopiero podczas działania programu, więc część zasad trzeba zaprogramować samemu (np. sprawdzenie typu w `Money`) i sprawdzić testami.
- Prywatność pól to umowa (`_` i `__`), a nie zakaz.
- Kod jest najkrótszy z trzech wersji.
- Pamięcią zarządza Python. Gdy coś musi się stać w znanym momencie, używa się `with`.
