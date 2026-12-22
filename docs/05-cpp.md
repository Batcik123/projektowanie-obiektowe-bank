# 5. Wersja w C++

Kod: folder [`cpp`](../cpp). Standard C++17, kompilator MSVC z Visual Studio 2022 Build Tools. Program kompiluje i uruchamia skrypt `run.bat`, a testy skrypt `test.bat` (Catch2, jeden plik `catch.hpp`, pobierany przy pierwszym uruchomieniu). Kompilator nie zgłasza żadnych ostrzeżeń, także przy wysokim poziomie ostrzeżeń (`/W4`).

Klasy nazywają się tak samo jak w Pythonie i Javie. Każdy plik z Pythona to w C++ dwa pliki: `.h` z opisem klasy (jakie ma pola i metody) i `.cpp` z kodem metod, np. `accounts.py` → `Accounts.h` + `Accounts.cpp`. Wyjątkiem jest szablon `Repository<T>`, który jest cały w pliku `.h` (dlaczego, opisuje 5.6).

## 5.1. Wymagania zadania i miejsca w kodzie

| Wymaganie | Gdzie w kodzie |
|---|---|
| Klasy abstrakcyjne | `BankAccount` (`getTypeName() = 0`), `Transfer` (`getName() = 0`), `FeePolicy` (`calculateFee() = 0`, `describe() = 0`) |
| Konstruktory i destruktory | lista inicjalizacyjna w każdym konstruktorze; sprawdzanie danych w konstruktorach `Money`, `Transaction`, `Transfer`, `CyclicTransfer`; `~BankSystem()` woła `close()`; destruktory `virtual` w klasach bazowych |
| Konstruktory kopiujące i przenoszące | `Transaction` (oba napisane ręcznie); `BankAccount`, `Customer`, `BankSystem` mają kopiowanie zablokowane (`= delete`) |
| `public`, `private`, `protected` | pola zawsze `private`; konstruktory `BankAccount` i `Transfer` oraz `getFeePolicy()` są `protected` |
| `this` | `*this` w `Customer`: klient podaje siebie jako właściciela nowego rachunku; lambdy `[this]` w menu |
| `virtual`, `override` | `getTypeName`, `endOfMonth`, `toString` (rachunki); `getName`, `extraFee`, `deliveryDelay` (przelewy); `calculateFee`, `describe` (opłaty) |
| Dziedziczenie i polimorfizm | 4 rachunki → `BankAccount`; 3 przelewy → `Transfer`; 3 opłaty → `FeePolicy`; `InsufficientFundsError` → `BankError` → `std::runtime_error`; `executeTransfer` i `send` działają dla każdego przelewu |
| Przeciążanie metod | `getCustomer(int)` i `getCustomer(const std::string&)`; `getAccounts(const Bank&)` i `getAccounts(const Customer&)`; argumenty domyślne w `deposit` i `withdraw` |
| Przeciążanie operatorów | `Money`: `+`, `-`, `*`, `/`, `==`, `!=`, `<`, `>`, `<=`, `>=`; `<<` (wypisywanie) dla `Money`, `Transaction`, `BankAccount`, `Customer`, `Instrument`, `Transfer`, `CyclicTransfer` |
| `friend` | funkcje `operator<<` w klasach powyżej; `friend class BankSystem` w `CyclicTransfer` |
| Szablony | klasa `Repository<T>`; metody `find`, `findFirst`, `findTransactions`, `choose`; funkcje `printList`, `getByNumber`, `toText` |
| `typename`, `typedef`, `using` | `typedef long long Grosze` (`Money`); `typename std::vector<Pointer>::iterator` (`Repository`); `using Pointer`, `using AccountList` |
| Wskaźniki i referencje | `std::unique_ptr`, `std::shared_ptr`, zwykłe wskaźniki (`Customer*` w `Bank`, zalogowany klient w menu), referencje (`Customer& owner`, `BankAccount& source`) |
| Kontenery `vector`, `map`, `set` | `vector` prawie wszędzie; `std::map` (portfel); `std::set` (symbole instrumentów) |
| Algorytmy `sort`, `find_if` | `std::sort` w `getHistoryByAmount()`; `std::find_if` w `Repository::remove` i `Repository::findFirst` |
| Wyrażenia lambda | filtry historii, wyszukiwanie w repozytoriach, porównanie w `std::sort`, akcje w menu |

## 5.2. Klasy abstrakcyjne, `virtual` i `override`

```cpp
class BankAccount {
public:
    virtual ~BankAccount() = default;
    virtual std::string getTypeName() const = 0;   // "= 0": brak kodu, podklasa musi go dopisać
    virtual void endOfMonth(int day);              // ma kod (pusty), podklasa może go zmienić
protected:
    BankAccount(const std::string& number, Customer& owner, std::unique_ptr<FeePolicy> feePolicy);
};

class SavingsAccount final : public BankAccount {
public:
    std::string getTypeName() const override { return "Rachunek oszczędnościowy"; }
    void endOfMonth(int day) override;
};
```

- C++ nie ma słów `abstract` ani `interface`. Klasa jest abstrakcyjna, gdy ma choć jedną metodę z `= 0`. Obiektu takiej klasy nie da się utworzyć, a pilnuje tego kompilator. `FeePolicy` ma tylko takie metody i żadnych pól, więc pełni rolę interfejsu z Javy.
- W C++ podklasa może zmienić metodę tylko wtedy, gdy w klasie bazowej metoda ma słowo `virtual`. W Pythonie i Javie można zmienić każdą metodę. Metody `chargeSender` i `deliver` w `Transfer` nie mają `virtual`, więc przebieg przelewu jest zawsze ten sam. W Javie to samo daje słowo `final`.
- `override` prosi kompilator o sprawdzenie, czy metoda naprawdę zastępuje metodę z klasy bazowej, tak jak `@Override` w Javie. Literówka w nazwie daje błąd kompilacji, a nie nową, nieużywaną metodę.
- `final` przy klasie (`class SavingsAccount final`) znaczy, że po tej klasie nie można już dziedziczyć.
- Destruktor klasy bazowej musi mieć `virtual`. Klient usuwa rachunki przez wskaźnik do `BankAccount`. Bez `virtual` usunęłaby się tylko część wspólna, a np. portfel `InvestmentAccount` zostałby w pamięci. W Pythonie i Javie tego problemu nie ma.
- `dynamic_cast<InvestmentAccount*>(account)` sprawdza, jakim rachunkiem naprawdę jest obiekt, jak `isinstance` w Pythonie i `instanceof` w Javie. Dla innego rodzaju rachunku zwraca `nullptr`. Menu używa tego, żeby pokazać tylko rachunki inwestycyjne.

## 5.3. Konstruktory, destruktory, kopiowanie i przenoszenie

```cpp
Transaction::Transaction(int day, TransactionType kind, const Money& amount,
                         const std::string& description)
    : day(day), kind(kind), amount(amount), description(description) {
    if (day < 1) {
        throw BankError("Dzień musi być liczbą od 1.");
    }
    ...
}
```

- Pola ustawia się w **liście inicjalizacyjnej**, czyli po dwukropku, przed `{`. Referencje (np. `Customer& owner` w rachunku) można ustawić tylko tam. W środku konstruktor sprawdza dane, tak jak w Pythonie i Javie.
- **Destruktor** (`~BankSystem()`) to metoda, którą C++ woła sam, gdy obiekt znika. Więcej w 5.9.

```cpp
// Konstruktor kopiujący: nowy wpis z kopią wszystkich pól.
Transaction::Transaction(const Transaction& other)
    : day(other.day), kind(other.kind), amount(other.amount), description(other.description) {
}

// Konstruktor przenoszący: tekst opisu przechodzi do nowego obiektu, zamiast się kopiować.
Transaction::Transaction(Transaction&& other)
    : day(other.day), kind(other.kind), amount(other.amount), description(std::move(other.description)) {
}
```

- **Konstruktor kopiujący** działa np. w `getHistoryByAmount()`. Linia `std::vector<Transaction> sorted = history;` kopiuje każdy wpis, a potem sortowane są kopie. Prawdziwa historia się nie zmienia.
- **Konstruktor przenoszący** działa, gdy stary obiekt i tak zaraz zniknie. W `history.push_back(Transaction(...))` nowy wpis istnieje tylko przez chwilę, więc jego opis zostaje przeniesiony do historii, a nie skopiowany. `std::move` mówi kompilatorowi: „tego obiektu już nie potrzebuję, można zabrać jego zawartość”.
- Kompilator napisałby oba konstruktory sam. W `Transaction` są napisane ręcznie, żeby pokazać różnicę między nimi.

```cpp
BankAccount(const BankAccount&) = delete;             // rachunku nie wolno skopiować
BankAccount& operator=(const BankAccount&) = delete;
```

- Rachunek, klient i system mają kopiowanie zablokowane: kopia rachunku miałaby ten sam numer, ale osobne saldo. `= delete` usuwa konstruktor kopiujący, więc próba kopiowania jest błędem kompilacji. `Money` i `Transaction` to zwykłe wartości, więc można je kopiować bez ograniczeń.

## 5.4. Modyfikatory dostępu, `const` i `friend`

| Słowo | Przykład | Znaczenie |
|---|---|---|
| `private` | `Money balance` w `BankAccount` | widać tylko w tej klasie, nawet podklasy nie widzą; `SavingsAccount` dopisuje odsetki przez `deposit()` |
| `protected` | konstruktor `BankAccount`, `getFeePolicy()` | widać w podklasach |
| `public` | metody używane przez inne klasy | widać wszędzie |
| `friend` | `operator<<` w `Money`; `friend class BankSystem` w `CyclicTransfer` | wybrana funkcja albo klasa może korzystać z części prywatnej |

```cpp
class CyclicTransfer {
private:
    friend class BankSystem;      // tylko BankSystem może przesunąć termin i wykonać przelew
    void scheduleNext() { nextDay += intervalDays; }
};

// w klasie Money:
friend std::ostream& operator<<(std::ostream& out, const Money& money);
```

- C++ nie ma dostępu „w obrębie pakietu” jak Java. Zamiast tego `friend` wskazuje jedną funkcję albo klasę, która może więcej. W Pythonie `schedule_next` może wywołać każdy, a w C++ tylko `BankSystem`.
- `operator<<` (wypisywanie, np. `std::cout << money`) nie może być metodą `Money`, bo po lewej stronie `<<` stoi strumień, a nie kwota. Dlatego jest osobną funkcją, a `friend` pozwala jej czytać prywatne pole `grosze`.
- `const` na końcu metody (np. `Money getBalance() const`) znaczy, że metoda nie zmienia obiektu. Sprawdza to kompilator.

## 5.5. Przeciążanie metod i operatorów

```cpp
Customer& getCustomer(int id) const;
Customer& getCustomer(const std::string& text) const;   // numer wpisany przez użytkownika, np. "0001"

void deposit(int day, const Money& amount, const std::string& description = "Wpłata");

Money operator+(const Money& other) const;
bool operator<(const Money& other) const { return grosze < other.grosze; }
```

- Jak w Javie, wersję metody wybiera kompilator po typie argumentu. `getCustomer(1)` trafia do wersji `int`, a tekst wpisany w menu do wersji `std::string`. Wersja tekstowa zamienia tekst na liczbę i woła wersję `int`.
- C++ ma też **argumenty domyślne**, jak Python. Dlatego `deposit` i `withdraw` to po jednej metodzie, a w Javie potrzeba było kilku wersji.
- Dzięki przeciążaniu operatorów na kwotach liczy się jak na liczbach: `balance + amount`, `balance < total`. W Pythonie robią to `__add__` i `__lt__`, a w Javie trzeba pisać `plus` i `isLessThan`. Gdy wynik odejmowania byłby poniżej zera, `Money` zgłasza `BankError`, bo konstruktor nie przyjmuje ujemnej kwoty.

## 5.6. Szablony, `typename`, `typedef`, `using`

```cpp
template <typename T>
class Repository {
public:
    using Pointer = std::unique_ptr<T>;        // using: krótsza nazwa typu

    T& add(Pointer item);
    void remove(const T& item) {
        typename std::vector<Pointer>::iterator found = std::find_if(...);
        ...
    }
    template <typename Condition>
    std::vector<T*> find(Condition condition) const;   // condition to dowolna lambda

private:
    std::vector<Pointer> items;
};

Repository<Customer> customers;      // pola w BankSystem
Repository<Instrument> instruments;
```

- Szablon to przepis na klasę. Z jednego `Repository<T>` kompilator tworzy osobne klasy: `Repository<Bank>`, `Repository<Customer>` itd. Dlatego cały kod szablonu jest w pliku `.h`: kompilator musi go widzieć wszędzie, gdzie szablon jest używany.
- Jak w Javie, użycie złego typu wykrywa kompilator. W Pythonie `Generic[T]` jest tylko podpowiedzią.
- Szablony funkcji działają tak samo. `printList` wypisuje listę dowolnych obiektów, a `choose` wypisuje ponumerowaną listę i zwraca wybrany element.
- `typename` przed `std::vector<Pointer>::iterator` mówi kompilatorowi, że ta nazwa jest typem. W środku szablonu kompilator sam tego nie wie, bo zależy to od `T`.
- `typedef long long Grosze` (w `Money`) i `using Pointer = std::unique_ptr<T>` robią to samo: dają typowi drugą, krótszą nazwę. `typedef` to starszy zapis, a `using` nowszy.

## 5.7. Wskaźniki, referencje i kto usuwa obiekty

W Pythonie i Javie obiekt istnieje, dopóki ktoś go używa, a potem pamięć zwalnia się sama. W C++ trzeba ustalić, kto jest **właścicielem** obiektu, czyli kto go usunie.

| Kto → co | Typ w kodzie | Znaczenie |
|---|---|---|
| `BankSystem` → banki, klienci, instrumenty, przelewy cykliczne | `Repository<T>`, w środku `std::unique_ptr<T>` | jedyny właściciel; usuwa obiekty, gdy sam znika |
| `Customer` → rachunki | `std::vector<std::unique_ptr<BankAccount>>` | kompozycja: rachunki znikają razem z klientem |
| rachunek → opłata | `std::unique_ptr<FeePolicy>` | każdy rachunek ma własny obiekt opłaty |
| `Bank` → klienci | `std::vector<Customer*>` | agregacja: bank zna klientów, ale ich nie usuwa |
| rachunek → właściciel, przelew → rachunki | `Customer&`, `BankAccount&` | referencja: zawsze ten sam, istniejący obiekt |
| portfel → instrument | `const Instrument*` | zwykły wskaźnik, tylko do odczytu |
| kolejka przelewów i przelew cykliczny → przelew | `std::shared_ptr<Transfer>` | wspólna własność: przelew znika, gdy nikt go już nie używa |
| menu → zalogowany klient | `Customer*` | `nullptr`, gdy nikt nie jest zalogowany |

- **Referencja** (`&`) to druga nazwa istniejącego obiektu. Nie może być pusta i zawsze wskazuje ten sam obiekt. **Wskaźnik** (`*`) przechowuje adres obiektu, może być pusty (`nullptr`) i można go przestawić na inny obiekt.
- `std::unique_ptr` to wskaźnik, który sam usuwa obiekt, gdy znika. Nie da się go skopiować, bo właściciel może być tylko jeden. Własność przekazuje się przez `std::move`, np. `accounts.push_back(std::move(account))` w `Customer`.
- `std::shared_ptr` może mieć wielu właścicieli, a obiekt znika razem z ostatnim z nich. W projekcie jest użyty tylko w jednym miejscu. Przelew zewnętrzny z przelewu cyklicznego czeka w kolejce na dostarczenie. Gdy klient w tym czasie anuluje przelew cykliczny, pieniądze i tak muszą dojść, więc kolejka ma własny `shared_ptr` do przelewu.
- Inne klasy dostają zwykłe wskaźniki albo referencje, które niczego nie usuwają, np. `getAll()` w `Repository` zwraca `std::vector<T*>`.
- Pułapka, której nie ma w Pythonie i Javie: z usuniętego obiektu nie wolno już korzystać. Dlatego przy anulowaniu przelewu cyklicznego menu najpierw zapamiętuje jego opis, a dopiero potem go usuwa:

```cpp
std::string description = toText(*cyclic);  // po usunięciu obiektu nie wolno go już czytać
system.cancelCyclicTransfer(*cyclic);
std::cout << "Anulowano: " << description << '\n';
```

- Kolejność pól w `BankSystem` ma znaczenie. Przy usuwaniu systemu pola znikają od ostatniego, więc przelewy cykliczne znikają przed rachunkami, na które wskazują.

## 5.8. Kontenery, `sort`, `find_if` i lambdy

```cpp
std::vector<Transaction> sorted = history;
std::sort(sorted.begin(), sorted.end(), [](const Transaction& a, const Transaction& b) {
    return a.getAmount() > b.getAmount();  // od największej kwoty
});
```

| Kontener | Gdzie | Dlaczego ten |
|---|---|---|
| `std::vector` | repozytoria, historia rachunku, listy rachunków, kolejka przelewów | lista w ustalonej kolejności |
| `std::map<std::string, Holding>` | portfel `InvestmentAccount` | symbol → instrument i liczba sztuk; symbole są posortowane alfabetycznie |
| `std::set<std::string>` | symbole instrumentów w `BankSystem` | każdy symbol może wystąpić tylko raz |

- `std::sort` i `std::find_if` dostają początek i koniec kontenera (`begin()`, `end()`). `find_if` zwraca miejsce znalezionego elementu albo `end()`, gdy nic nie znalazł (zob. `Repository::findFirst`).
- Lambda zaczyna się od nawiasów kwadratowych. Wpisuje się w nich zmienne spoza lambdy, z których lambda korzysta: `[]` żadne, `[id]` kopia `id`, `[&customer]` sam obiekt `customer` (bez kopiowania), `[this]` obiekt, w którym lambda powstała. W Pythonie i Javie tego się nie pisze.
- Lambdy w projekcie: filtry historii (`findTransactions`), warunki wyszukiwania w repozytoriach (`find`, `findFirst`), porównanie w `std::sort`, opisy pozycji w `choose` i akcje w menu. Akcje menu są zapisane w polach typu `std::function<void()>`, który może przechować dowolną lambdę.

## 5.9. Wyjątki i cykl życia obiektów

```
std::runtime_error
 └── BankError
      └── InsufficientFundsError
```

- `BankError` dziedziczy po `std::runtime_error` z biblioteki standardowej. Pętla menu łapie wszystkie błędy biznesowe w jednym miejscu: `catch (const BankError& error)`. Błąd jest łapany przez referencję (`&`), więc nie jest kopiowany.
- `getCustomer(const std::string&)` łapie błąd `std::stoi` (tekst nie jest liczbą) i zgłasza zamiast niego `BankError` z czytelnym komunikatem, tak jak Python i Java.

```cpp
BankSystem::~BankSystem() {
    close();                     // dostarcza przelewy, które są jeszcze w drodze
}

int main() {
    try {
        BankSystem system;       // zmienna lokalna
        addSampleData(system);
        ConsoleApp app(system);
        app.run();
    } catch (const std::exception& error) {   // np. koniec danych wejściowych
        ...
    }
}
```

- Zmienna lokalna znika przy wyjściu z bloku `{ }`, także wtedy, gdy blok przerwie wyjątek. Wtedy C++ sam woła destruktor. Dlatego `~BankSystem()` zawsze dostarczy przelewy w drodze, a C++ nie potrzebuje `with` (Python) ani `try-with-resources` (Java).
- W Pythonie `__del__` też jest wołane przy usuwaniu obiektu, ale nie wiadomo dokładnie kiedy. W C++ ten moment jest znany.
- Obiekty w `std::unique_ptr` znikają razem ze swoim właścicielem: usunięcie `BankSystem` usuwa klientów, a usunięcie klienta usuwa jego rachunki.
- Koniec danych wejściowych zgłasza `std::runtime_error`, którego menu nie łapie. Łapie go dopiero `main`, a system jest wtedy już zamknięty przez destruktor.

## 5.10. Podsumowanie

- W C++ najwięcej decyzji podejmuje programista: kto usuwa obiekt, czy obiekt można kopiować, które metody podklasa może zmienić (`virtual`). W zamian wiadomo dokładnie, kiedy obiekt znika.
- Kompilator sprawdza jeszcze więcej niż w Javie, np. zakaz kopiowania (`= delete`) i metody, które nie mogą zmieniać obiektu (`const`).
- Przeciążanie operatorów i argumenty domyślne dają kod tak krótki jak w Pythonie (`balance + amount`).
- Kosztem jest więcej plików (`.h` i `.cpp`) i błędy, których nie ma w Pythonie i Javie, np. korzystanie z obiektu po jego usunięciu.
