# 2. Architektura

Architektura jest wspólna dla trzech implementacji. Nazwy klas i metod są takie same, a różnice wynikają tylko z konstrukcji danego języka.

## 2.1. Warstwy

| Warstwa | Klasy | Odpowiedzialność |
|---|---|---|
| Interfejs użytkownika | `ConsoleApp`, `main` | czytanie danych, wypisywanie wyników, tworzenie i łączenie obiektów |
| Koordynacja | `BankSystem` | jedno wejście dla interfejsu; to, co dotyczy wielu banków: numery klientów, przelewy, czas, instrumenty |
| Domena | `Bank`, `Customer`, `BankAccount` i podklasy, `FeePolicy` i podklasy, `Transfer` i podklasy, `CyclicTransfer`, `Transaction`, `Instrument` | reguły biznesowe |
| Elementy podstawowe | `Money`, `Repository<T>`, `BankError` | małe typy ogólnego przeznaczenia |

**Zasada zależności:** klasa korzysta tylko z klas swojej lub niższej warstwy. Domena nie wypisuje tekstu i nie czyta klawiatury. Nawet `BankSystem.next_day()` nie wypisuje komunikatów, tylko je zwraca, a wypisuje je `ConsoleApp`.

Dzięki temu:
- logikę można testować bez interfejsu (testy wywołują domenę bezpośrednio);
- domenę można przenieść do innego języka klasa po klasie, a zmienia się tylko obsługa wejścia i wyjścia;
- interfejs można wymienić (np. na graficzny) bez zmiany domeny.

## 2.2. Kto czym zarządza

```
BankSystem ─┬─◆ Bank ──o Customer ─◆ BankAccount ─┬─◆ FeePolicy               (strategia opłat)
            │                                     └─◆ Repository<Transaction> (historia)
            ├─◆ Instrument
            ├─◆ CyclicTransfer ─◆ Transfer
            └─◆ PendingDelivery ── Transfer
```
◆ – kompozycja (właściciel tworzy część, część nie istnieje bez niego), o – agregacja.

Obiekt tworzy ten, kto ma potrzebne dane:
- `BankSystem` tworzy klientów, bo zna liczbę klientów wszystkich banków i nadaje unikalne numery (0001, 0002, …);
- `Customer` tworzy swoje rachunki, bo zna swój numer i liczbę rachunków (numer rachunku 0001-2);
- przelewy tworzy interfejs (z wyboru użytkownika) albo `BankSystem` (przelewy cykliczne), a wykonuje je `BankSystem`.

## 2.3. Diagram klas

![Diagram klas](img/diagram_klas.png)

Plik źródłowy draw.io: [`diagramy/diagram_klas.drawio`](../diagramy/diagram_klas.drawio). Nazwy pól i metod są według wersji w Pythonie; klasy i powiązania są takie same w Javie i C++. Poniżej ta sama struktura w wersji tekstowej (Mermaid), podzielona na dwie części.

### Rachunki, opłaty i klienci

```mermaid
classDiagram
    direction TB
    class BankSystem {
        -Repository~Bank~ banks
        -Repository~Customer~ customers
        -Repository~Instrument~ instruments
        -set instrument_symbols
        -int day
        +add_customer(first, last, bank) Customer
        +get_customer(id) Customer
        +get_accounts(owner) list
        +execute_transfer(transfer) Money
        +next_day() list
        +close()
    }
    class Bank {
        -str name
        -Repository~Customer~ customers
        +get_accounts() list
    }
    class Customer {
        -int id
        -str first_name
        -str last_name
        +full_name str
        +open_account(account_class, args) BankAccount
    }
    class BankAccount {
        <<abstract>>
        -str number
        -Money balance
        -FeePolicy fee_policy
        -Repository~Transaction~ history
        +type_name()* str
        +calculate_fee(amount) Money
        +deposit(day, amount, description)
        +withdraw(day, amount, description, extra_fee) Money
        +end_of_month(day)
        +find_transactions(condition) list
        +get_history_by_amount() list
    }
    class PersonalAccount
    class SavingsAccount {
        +end_of_month(day)
    }
    class BusinessAccount
    class InvestmentAccount {
        -dict portfolio
        +buy(day, instrument, quantity)
        +sell(day, instrument, quantity)
        +get_portfolio_value() Money
    }
    class FeePolicy {
        <<abstract>>
        +calculate_fee(amount)* Money
    }
    class NoFee
    class FixedFee {
        -Money fee
    }
    class PercentFee {
        -int percent
    }
    class Instrument {
        -str symbol
        -Money price
    }
    class Transaction {
        <<dataclass>>
        +int day
        +TransactionType kind
        +Money amount
        +str description
    }
    class TransactionType {
        <<enumeration>>
        DEPOSIT
        WITHDRAWAL
        FEE
    }

    BankSystem "1" *-- "0..*" Bank
    BankSystem "1" *-- "0..*" Customer
    BankSystem "1" *-- "0..*" Instrument
    Bank "1" o-- "0..*" Customer
    Customer "1" *-- "1..*" BankAccount
    BankAccount --> Customer : owner
    BankAccount "1" *-- "1" FeePolicy
    BankAccount "1" *-- "0..*" Transaction : historia
    Transaction --> TransactionType
    BankAccount <|-- PersonalAccount
    BankAccount <|-- SavingsAccount
    BankAccount <|-- BusinessAccount
    BankAccount <|-- InvestmentAccount
    InvestmentAccount --> Instrument : portfel
    FeePolicy <|-- NoFee
    FeePolicy <|-- FixedFee
    FeePolicy <|-- PercentFee
```

### Przelewy

```mermaid
classDiagram
    direction TB
    class BankSystem {
        -list pending
        -Repository~CyclicTransfer~ cyclic_transfers
        +execute_transfer(transfer) Money
        +add_cyclic_transfer(source, target, amount, days) CyclicTransfer
        +next_day() list
    }
    class Transfer {
        <<abstract>>
        -BankAccount source
        -BankAccount target
        -Money amount
        +name()* str
        +extra_fee() Money
        +delivery_delay() int
        +charge_sender(day) Money
        +deliver(day)
    }
    class InternalTransfer {
        ten sam bank
    }
    class ExternalTransfer {
        inny bank
        +delivery_delay() int
    }
    class InstantTransfer {
        dowolny bank
        +extra_fee() Money
    }
    class CyclicTransfer {
        -int interval_days
        -int next_day
        +is_due(day) bool
        +schedule_next()
    }
    class PendingDelivery {
        <<dataclass>>
        +Transfer transfer
        +int day
    }
    class BankAccount {
        <<abstract>>
    }

    Transfer <|-- InternalTransfer
    Transfer <|-- ExternalTransfer
    Transfer <|-- InstantTransfer
    Transfer --> BankAccount : source, target
    CyclicTransfer "1" *-- "1" Transfer
    PendingDelivery --> Transfer
    BankSystem "1" *-- "0..*" CyclicTransfer
    BankSystem "1" *-- "0..*" PendingDelivery
    BankSystem ..> Transfer : wykonuje
```

`Money`, `Repository<T>` i wyjątki są używane przez prawie wszystkie klasy, więc pominięto je w diagramach Mermaid dla czytelności. Są na pełnym diagramie draw.io.

## 2.4. Przebieg przykładowej operacji: przelew natychmiastowy

1. `ConsoleApp` tworzy obiekt `InstantTransfer(source, target, amount)`. Konstruktor sprawdza, czy rachunki są różne, a kwota większa od zera.
2. `BankSystem.execute_transfer(transfer)` sprawdza, czy system jest otwarty.
3. `transfer.charge_sender(day)` wywołuje `source.withdraw(day, amount, opis, extra_fee=5 zł)`.
4. `withdraw` pyta strategię opłat rachunku o opłatę, dodaje 5 zł i sprawdza saldo. Przy braku środków zgłasza `InsufficientFundsError` przed jakąkolwiek zmianą. W przeciwnym razie zmniejsza saldo, zapisuje historię i zwraca opłatę.
5. `delivery_delay()` zwraca 0, więc `BankSystem` od razu wywołuje `transfer.deliver(day)`, czyli `target.deposit(...)`.
6. Opłata wraca do `ConsoleApp`, który ją wypisuje.

`execute_transfer` nie sprawdza, jakiego rodzaju jest przelew. Opłatę, opóźnienie i warunki podaje sam obiekt. To główne miejsce, w którym projekt korzysta z polimorfizmu.

## 2.5. Najważniejsze decyzje projektowe

| Decyzja | Uzasadnienie | Odrzucona alternatywa |
|---|---|---|
| `Money` jako klasa, kwota w groszach (liczba całkowita) | brak błędów zaokrągleń; reguły kwot (nieujemna, niezmienna, parsowanie, format) w jednym miejscu; wymagane przeciążanie operatorów | `float` (błędy zaokrągleń); `Decimal` (brak odpowiednika w C++); goła liczba `int` (reguły rozproszone po kodzie) |
| `Money` niezmienne | właściwość `balance` zwraca obiekt, więc zmienne `Money` złamałoby hermetyzację salda; poprawny hash; bezpieczna wartość domyślna argumentu | zwracanie kopii przy każdym odczycie |
| `BankAccount` abstrakcyjny | nie istnieje „zwykły” rachunek; wspólna logika w jednym miejscu | – |
| Opłaty przez kompozycję (`FeePolicy`) | rodzaj opłaty jest niezależny od rodzaju rachunku i wybierany w trakcie działania programu | podklasy dla każdej kombinacji rachunek × opłata |
| `NoFee` zamiast braku strategii | brak sprawdzania „czy jest strategia” w `withdraw` (wzorzec Null Object) | `None` / `null` / `nullptr` |
| `end_of_month` jako pusta metoda bazowa | tylko jeden rodzaj rachunku coś w niej robi | metoda abstrakcyjna (puste implementacje w trzech klasach) |
| Przelewy jako hierarchia klas | zachowanie zależne od typu transakcji; nowy rodzaj przelewu to nowa klasa bez zmian w `BankSystem`; przelew można przechować i wykonać później (wzorzec Command) | metody `internal_transfer()`, `external_transfer()`, … w `BankSystem` |
| Stały przebieg przelewu w klasie bazowej | podklasy zmieniają tylko szczegóły: nazwę, opłatę, opóźnienie (wzorzec Template Method) | każda podklasa z własnym `execute()` |
| Sprawdzanie poprawności w konstruktorach | niepoprawny obiekt nie może powstać, więc wykonanie nie musi tego sprawdzać | sprawdzanie przy wykonaniu |
| Przelew wie „co”, `BankSystem` wie „kiedy” | przelew nie zależy od kolejki i kalendarza systemu | przelew sam dodaje się do kolejki (zależność w górę) |
| `CyclicTransfer` zawiera dowolny `Transfer` | „cykliczny” jest niezależne od rodzaju przelewu | podklasy `CyclicInternalTransfer`, … |
| Generyczne `Repository<T>` | jeden kod przechowywania dla sześciu typów; zwraca kopie | osobne listy i metody w każdej klasie |
| Symulowany czas | powtarzalne wyniki, łatwe testy i pokazy | zegar systemowy |
| Jawne zamykanie systemu (`close`) | dostarczenie przelewów w drodze w przewidywalnym momencie | poleganie na destruktorze / odśmiecaczu (w Pythonie i Javie moment nie jest gwarantowany) |
