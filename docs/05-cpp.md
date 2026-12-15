# 5. Implementacja w C++

Kod: folder [`cpp`](../cpp). Standard C++17, kompilator MSVC (Visual Studio 2022 Build Tools), bez narzędzi budowania: `run.bat` kompiluje i uruchamia program, a `test.bat` kompiluje i uruchamia testy Catch2 (jeden plik nagłówkowy `catch.hpp`, pobierany automatycznie). Kompilacja z `/W4 /permissive-` przechodzi bez ostrzeżeń.

Klasy mają te same nazwy co w Pythonie i Javie. Każdy moduł Pythona to para plików: nagłówek `.h` (deklaracje) i plik `.cpp` (definicje), np. `accounts.py` → `Accounts.h` + `Accounts.cpp`. Szablon `Repository<T>` jest w całości w nagłówku, bo kompilator musi widzieć kod szablonu w miejscu użycia.

## 5.1. Wymagane mechanizmy i miejsca ich użycia

| Wymaganie | Gdzie w kodzie |
|---|---|
| Klasy abstrakcyjne | `BankAccount` (`getTypeName() = 0`), `Transfer` (`getName() = 0`), `FeePolicy` (`calculateFee() = 0`, `describe() = 0`) |
| Konstruktory i destruktory | lista inicjalizacyjna w każdym konstruktorze; walidacja w konstruktorach `Money`, `Transaction`, `Transfer`, `Instrument`, `CyclicTransfer`; `~BankSystem()` wywołuje `close()`; `~CustomerSession()` wylogowuje klienta; wirtualne destruktory klas bazowych |
| Konstruktory kopiujące i przenoszące | `Transaction` (napisane jawnie + przypisania `= default`, reguła pięciu); `Repository<T>` (kopiowanie `= delete`, przenoszenie `= default`); `BankAccount`, `Customer`, `BankSystem` (kopiowanie `= delete`) |
| `public`, `private`, `protected` | pola zawsze `private`; konstruktory `BankAccount` i `Transfer` oraz `getFeePolicy()` są `protected` |
| `this` | `*this` przekazywane z `Customer` do konstruktora rachunku; `CustomerSession session(*this, ...)`; lambdy `[this]` w menu; `other < *this` w operatorach `Money` |
| `virtual`, `override` | `getTypeName`, `endOfMonth`, `toString` (rachunki); `getName`, `extraFee`, `deliveryDelay` (przelewy); `calculateFee`, `describe` (opłaty); `final` przy klasach liści |
| Dziedziczenie i polimorfizm | 4 rachunki → `BankAccount`; 3 przelewy → `Transfer`; 3 opłaty → `FeePolicy`; `InsufficientFundsError` → `BankError` → `std::runtime_error`; wywołania przez `BankAccount*`, `Transfer&`, `unique_ptr<FeePolicy>` |
| Przeciążanie metod | `getCustomer(int)` / `(const std::string&)` / `(const char*)` / `(bool) = delete`; `getAccounts(const Bank&)` / `(const Customer&)`; `choose(items)` / `choose(items, describe)`; `toText(const T&)` / `toText(T*)`; argumenty domyślne `deposit` i `withdraw` |
| Przeciążanie operatorów | `Money`: `+`, `-`, `*`, `/`, `==`, `!=`, `<`, `>`, `<=`, `>=`, `<<`; `operator<<` dla `Transaction`, `BankAccount`, `Customer`, `Instrument`, `Transfer`, `CyclicTransfer` |
| `friend` | funkcje: `operator<<` w `Money`, `Transaction`, `BankAccount`, `Customer`, `Instrument`, `Transfer`, `CyclicTransfer`; klasa: `friend class BankSystem` w `CyclicTransfer` |
| Szablony funkcji i klas | klasa `Repository<T>`; szablony metod `find`, `findFirst`, `findTransactions`; szablon zmiennoargumentowy `openAccount<AccountType>(Args&&...)`; funkcje `createTransfer<T>`, `getByNumber<T>`, `printList<T>`, `toText<T>` |
| `typename`, `typedef`, `using` | `typedef long long Grosze` (`Money`); `typename std::vector<Pointer>::iterator` (`Repository`); `using Pointer = std::unique_ptr<T>`, `using AccountList = ...`, `using TransferFactory = ...`; `using std::runtime_error::runtime_error` (dziedziczenie konstruktorów) |
| Wskaźniki i referencje | `std::unique_ptr` (własność wyłączna), `std::shared_ptr` (przelew wspólny dla kolejki i przelewu cyklicznego), surowe wskaźniki bez własności (`Customer*` w `Bank`, `const Instrument*` w portfelu, `nullptr` = brak zalogowanego klienta), referencje (`Customer& owner`, `BankAccount& source`) |
| Kontenery STL `vector`, `map`, `set` | `vector` wszędzie; `std::map<std::string, Holding>` (portfel); `std::set<std::string>` (unikalne symbole instrumentów) |
| Algorytmy STL `sort`, `find_if` | `std::sort` w `getHistoryByAmount()`; `std::find_if` w `Repository::remove` i `findFirst`; dodatkowo `std::remove_if` (listy odbiorców) |
| Wyrażenia lambda | filtry historii i repozytoriów, komparator `std::sort`, akcje menu (`std::function<void()>`), fabryki opłat; przechwytywanie `[this]`, `[&source]`, `[id]`, `[&]` |

## 5.2. Klasy abstrakcyjne, `virtual` i `override`

```cpp
class BankAccount {
public:
    virtual ~BankAccount() = default;           // wirtualny destruktor
    virtual std::string getTypeName() const = 0;  // metoda czysto wirtualna → klasa abstrakcyjna
    virtual void endOfMonth(int day);           // wirtualna z implementacją domyślną (pustą)
protected:
    BankAccount(std::string number, Customer& owner, std::unique_ptr<FeePolicy> feePolicy);
};

class SavingsAccount final : public BankAccount {
public:
    std::string getTypeName() const override { return "Rachunek oszczędnościowy"; }
    void endOfMonth(int day) override;
};
```
- C++ nie ma słowa `abstract` ani `interface`. Klasa jest abstrakcyjna, gdy ma choć jedną metodę **czysto wirtualną** (`= 0`). `FeePolicy` bez pól pełni rolę interfejsu.
- W C++ metoda jest polimorficzna **tylko wtedy, gdy jest `virtual`**. W Pythonie i Javie każda metoda instancji jest wirtualna. Metody `chargeSender` i `deliver` w `Transfer` nie są wirtualne, więc podklasy nie zmienią przebiegu przelewu (Template Method); w Javie potrzebne było do tego `final`.
- `override` każe kompilatorowi sprawdzić, czy metoda rzeczywiście nadpisuje metodę bazową (jak `@Override`). `final` przy klasie zabrania dalszego dziedziczenia.
- **Wirtualny destruktor** jest konieczny, bo `Customer` usuwa rachunki przez `unique_ptr<BankAccount>`. Bez niego `delete` przez wskaźnik do klasy bazowej nie wywołałby destruktora podklasy (np. portfela `InvestmentAccount`). W Pythonie i Javie ten problem nie istnieje.
- `dynamic_cast<InvestmentAccount*>(account)` sprawdza rzeczywisty typ obiektu w czasie działania (odpowiednik `isinstance` / `instanceof`) i zwraca `nullptr` dla innego rachunku.

## 5.3. Konstruktory, destruktory, kopiowanie i przenoszenie

```cpp
class Transaction {
public:
    Transaction(const Transaction& other);              // kopiujący: kopiuje opis
    Transaction(Transaction&& other) noexcept;          // przenoszący: przejmuje bufor opisu
    Transaction& operator=(const Transaction&) = default;
    Transaction& operator=(Transaction&&) noexcept = default;
    ~Transaction() = default;
};

class BankAccount {
public:
    BankAccount(const BankAccount&) = delete;           // rachunek ma tożsamość: bez kopii
    BankAccount& operator=(const BankAccount&) = delete;
};
```
- Pola są ustawiane w **liście inicjalizacyjnej** (`: number(std::move(number)), owner(owner)`). Referencje i pola `const` można ustawić tylko tam.
- **Konstruktor kopiujący** tworzy niezależną kopię; **przenoszący** zabiera zasoby obiektu, który i tak zaraz zniknie (`std::move`), np. bufor tekstu opisu, zamiast kopiować znaki. Kompilator wygenerowałby oba sam („reguła zera”); w `Transaction` są napisane jawnie, żeby pokazać różnicę. Skoro piszemy jedną z pięciu funkcji specjalnych, deklarujemy wszystkie („reguła pięciu”); przypisania są potrzebne choćby `std::sort`.
- **Encje** (`BankAccount`, `Customer`, `BankSystem`) mają kopiowanie zablokowane przez `= delete`: kopia rachunku miałaby ten sam numer i osobną historię. **Wartości** (`Money`, `Transaction`) kopiuje się swobodnie. To ten sam podział co w Pythonie (tożsamość kontra `__eq__`), ale tu sprawdzany przez kompilator.
- `Repository<T>` jest jedynym właścicielem obiektów, więc nie można go skopiować (dwie kopie usunęłyby te same obiekty), ale można go przenieść: własność przechodzi dalej.
- **Destruktor** wywołuje się w znanym momencie: przy wyjściu z zakresu albo przy usunięciu właściciela. To podstawa RAII (5.9).

## 5.4. Modyfikatory dostępu i `friend`

| Modyfikator | Przykład | Znaczenie |
|---|---|---|
| `private` | `Money balance` w `BankAccount` | niewidoczne nawet dla podklas: `SavingsAccount` dopisuje odsetki przez `deposit()` |
| `protected` | konstruktor `BankAccount`, `getFeePolicy()` | dostępne tylko w podklasach |
| `public` | metody używane przez inne klasy | – |
| `friend` | `operator<<` w `Money`; `friend class BankSystem` w `CyclicTransfer` | wybrana funkcja lub klasa ma dostęp do części prywatnej |

```cpp
class CyclicTransfer {
    friend class BankSystem;                    // tylko system przesuwa termin i wykonuje przelew
    void scheduleNext() { nextDay += intervalDays; }
    std::shared_ptr<Transfer> transfer;
};

friend std::ostream& operator<<(std::ostream& out, const Money& money);  // w klasie Money
```
- C++ nie ma dostępu pakietowego jak Java. `friend` pozwala precyzyjnie wskazać, kto może więcej: w Pythonie `schedule_next` jest publiczne, w C++ może go wywołać tylko `BankSystem`.
- `operator<<` musi być funkcją zewnętrzną, bo po lewej stronie `<<` stoi strumień, a nie `Money`. Deklaracja `friend` daje jej dostęp do prywatnego pola `grosze`.
- Klasa zagnieżdżona `ConsoleApp::CustomerSession` ma dostęp do pól prywatnych klasy zewnętrznej bez `friend`.

## 5.5. Przeciążanie metod i operatorów

```cpp
Customer& getCustomer(int id) const;
Customer& getCustomer(const std::string& text) const;
Customer& getCustomer(const char* text) const { return getCustomer(std::string(text)); }
Customer& getCustomer(bool) const = delete;

Money operator+(const Money& other) const;
bool operator<(const Money& other) const { return grosze < other.grosze; }

void deposit(int day, const Money& amount, const std::string& description = "Wpłata");
```
- Jak w Javie, wersję wybiera **kompilator** na podstawie typów wszystkich argumentów. C++ ma też **argumenty domyślne** (jak Python), więc `deposit` i `withdraw` to po jednej metodzie, a nie kilka wersji.
- Problem z Pythona wraca w innej postaci: `bool` i `int` niejawnie zamieniają się w siebie, więc `getCustomer(true)` wywołałoby wersję `int` i zwróciło klienta nr 1. **`= delete`** zamienia takie wywołanie w błąd kompilacji.
- Wersja `const char*` jest potrzebna, bo literał `"0002"` to wskaźnik, a zamiana wskaźnika na `bool` jest „lepsza” dla kompilatora niż utworzenie `std::string`. Bez niej `getCustomer("0002")` trafiłoby w usuniętą wersję `bool`.
- Przeciążanie operatorów pozwala pisać `balance + amount` i `balance < total`, tak jak w Pythonie (`__add__`, `__lt__`), a nie `plus` / `isLessThan` jak w Javie. Konstruktor `Money` jest `explicit`, więc `money == 5` się nie skompiluje: liczba nie zamieni się niejawnie w kwotę.

## 5.6. Szablony, `typename`, `typedef`, `using`

```cpp
template <typename T>
class Repository {
public:
    using Pointer = std::unique_ptr<T>;
    T& add(Pointer item);
    void remove(const T& item) {
        typename std::vector<Pointer>::iterator found = std::find_if(...);
    }
    template <typename Condition>
    std::vector<T*> find(Condition condition) const;
};

template <typename AccountType, typename... Args>
AccountType& openAccount(Args&&... args) {
    static_assert(std::is_base_of_v<BankAccount, AccountType>, "...");
    auto account = std::make_unique<AccountType>(createAccountNumber(), *this, std::forward<Args>(args)...);
    ...
}
```
- Szablon to przepis, z którego kompilator tworzy osobną klasę lub funkcję dla każdego typu (`Repository<Bank>`, `Repository<Customer>`). Inaczej niż w Javie (*type erasure*) typ `T` istnieje w gotowym programie, a inaczej niż w Pythonie (`Generic[T]` to tylko podpowiedź) błędne użycie wykrywa kompilator.
- `typename` przed `std::vector<Pointer>::iterator` mówi kompilatorowi, że ta nazwa zależna od `T` jest typem.
- `typedef long long Grosze` i `using Pointer = ...` tworzą aliasy typów; `using` jest nowszą, czytelniejszą formą i działa też dla szablonów. `using std::runtime_error::runtime_error` w `BankError` dziedziczy konstruktory.
- `openAccount` jest **szablonem zmiennoargumentowym**: `openAccount<SavingsAccount>()` i `openAccount<BusinessAccount>(std::make_unique<FixedFee>(...))` przekazują różną liczbę argumentów do konstruktora. `static_assert` z `is_base_of` odpowiada ograniczeniu `<A extends BankAccount>` z Javy.
- `Condition` w `find` przyjmuje dowolną lambdę, a kompilator może ją wstawić bezpośrednio w kod (bez kosztu wywołania przez wskaźnik).

## 5.7. Wskaźniki, referencje i własność obiektów

W Pythonie i Javie obiekty żyją, dopóki ktoś ma do nich referencję. W C++ trzeba zdecydować, **kto jest właścicielem** każdego obiektu i kiedy go usuwa:

| Relacja | Typ w kodzie | Znaczenie |
|---|---|---|
| `BankSystem` → banki, klienci, instrumenty, przelewy cykliczne | `Repository<T>` z `std::unique_ptr<T>` | jedyny właściciel; usuwa obiekty w swoim destruktorze |
| `Customer` → rachunki | `std::vector<std::unique_ptr<BankAccount>>` | kompozycja: rachunki giną razem z klientem |
| `BankAccount` → strategia opłat | `std::unique_ptr<FeePolicy>` | każdy rachunek ma własny obiekt opłaty |
| `Bank` → klienci | `std::vector<Customer*>` | agregacja: wskaźniki bez własności |
| rachunek → właściciel, przelew → rachunki | `Customer&`, `BankAccount&` | referencja: zawsze istnieje, nie zmienia się |
| portfel → instrument | `const Instrument*` | wskaźnik bez własności, tylko do odczytu |
| kolejka i przelew cykliczny → przelew | `std::shared_ptr<Transfer>` | własność wspólna: przelew żyje, dopóki ktoś go potrzebuje |
| `ConsoleApp` → zalogowany klient | `Customer*` | `nullptr` = nikt nie jest zalogowany |

- **Referencja** (`&`) to inna nazwa istniejącego obiektu: nie może być pusta i nie można jej przestawić na inny obiekt. **Wskaźnik** (`*`) przechowuje adres, może być `nullptr` i trzeba go wyłuskać (`*ptr`, `ptr->`).
- **`shared_ptr`** jest użyty tylko tam, gdzie własność jest naprawdę wspólna: przelew zewnętrzny z przelewu cyklicznego trafia do kolejki. Gdy klient anuluje przelew cykliczny, pieniądze w drodze i tak muszą dojść, więc kolejka trzyma własną kopię wskaźnika (test „Anulowany przelew cykliczny w drodze i tak dochodzi”).
- Gettery zwracają kopie (`getBalance()`, `getHistory()`) albo referencje `const`, więc nikt z zewnątrz nie zmieni salda ani historii.
- Kolejność pól w `BankSystem` ma znaczenie: pola są niszczone od ostatniego, więc przelewy znikają przed rachunkami, do których mają referencje.
- `Customer` nie może być kopiowany ani przenoszony, bo rachunki trzymają referencję do niego: zmiana adresu klienta zostawiłaby je z nieważną referencją.

## 5.8. Kontenery i algorytmy STL, lambdy

```cpp
std::sort(sorted.begin(), sorted.end(), [](const Transaction& a, const Transaction& b) {
    return a.getAmount() > b.getAmount();               // od największej kwoty
});

if (!instrumentSymbols.insert(symbol).second) {         // std::set: false, gdy symbol już jest
    throw BankError("Instrument " + symbol + " już istnieje.");
}

result.erase(std::remove_if(result.begin(), result.end(),
                            [&source](const BankAccount* a) { return a == &source; }),
             result.end());                             // idiom erase-remove
```

| Kontener | Gdzie | Dlaczego ten |
|---|---|---|
| `std::vector` | repozytoria, historia, listy rachunków, kolejka przelewów | kolejność ma znaczenie, szybki dostęp po indeksie |
| `std::map<std::string, Holding>` | portfel `InvestmentAccount` | symbol → instrument i liczba sztuk; klucze posortowane alfabetycznie |
| `std::set<std::string>` | symbole instrumentów w `BankSystem` | symbol może wystąpić tylko raz |

- Algorytmy STL działają na parach iteratorów (`begin()`, `end()`), a nie na samym kontenerze. `std::find_if` zwraca iterator, który trzeba porównać z `end()`.
- Lambda ma jawną listę przechwytywania: `[this]` (pola obiektu), `[&source]` (referencja), `[id]` (kopia), `[&]` (wszystko przez referencję). W Pythonie i Javie lambdy przechwytują otoczenie automatycznie.
- Lambdy przechowuje się w `std::function<...>` (pozycje menu) albo przekazuje jako parametr szablonu (`find(Condition)`).
- `&createTransfer<InstantTransfer>` to **wskaźnik do funkcji** utworzonej z szablonu; pełni rolę przekazania klasy jako argumentu (`InstantTransfer` w Pythonie, `InstantTransfer::new` w Javie).

## 5.9. Wyjątki i RAII

```cpp
BankSystem::~BankSystem() { close(); }      // dostarcza przelewy w drodze

int main() {
    try {
        BankSystem system;                  // obiekt na stosie
        addSampleData(system);
        ConsoleApp(system).run();
    } catch (const std::exception& error) { ... }   // destruktor system już się wykonał
}

void ConsoleApp::withSession(Customer& loggedIn, const std::function<void()>& panel) {
    CustomerSession session(*this, loggedIn);       // konstruktor loguje
    panel();
}                                                   // destruktor wylogowuje, także po wyjątku
```
- **RAII** (*Resource Acquisition Is Initialization*): zasób jest związany z czasem życia obiektu, a destruktor zwalnia go automatycznie przy wyjściu z zakresu, także przez wyjątek. C++ nie ma `finally` ani `with`, bo destruktor robi to samo. `CustomerSession` zastępuje `try/finally` z Javy i `@contextmanager` z Pythona.
- W przeciwieństwie do `__del__` w Pythonie destruktor ma **gwarantowany moment wywołania**, więc `~BankSystem()` może bezpiecznie dostarczyć przelewy w drodze.
- `BankError` dziedziczy po `std::runtime_error`. Menu łapie `const BankError&` (przez referencję, żeby nie stracić typu podklasy).
- `std::throw_with_nested(BankError(...))` zachowuje błąd `std::stoi` jako przyczynę, jak `raise ... from` w Pythonie i `new BankException(msg, cause)` w Javie. Przyczynę odczytuje `std::rethrow_if_nested`.
- Koniec danych wejściowych (`std::getline` zwraca błąd) zgłasza `std::runtime_error`, którego menu nie łapie. `main` łapie go, wypisuje komunikat i kończy program; dzięki RAII system jest wtedy już zamknięty.

## 5.10. Podsumowanie cech C++ widocznych w projekcie

- Najwięcej decyzji spada na programistę: kto jest właścicielem obiektu, czy obiekt można kopiować, czy metoda jest wirtualna. W zamian dostajemy przewidywalne sprzątanie (RAII) i brak odśmiecacza.
- Kompilator sprawdza jeszcze więcej niż w Javie: `= delete`, `explicit`, `static_assert`, `const` przy metodach. Testy sprawdzają te reguły w czasie kompilacji (`static_assert` w `test_bank.cpp`).
- Przeciążanie operatorów i argumenty domyślne dają kod tak zwięzły jak w Pythonie (`balance + amount`).
- Kosztem jest więcej kodu (nagłówki i pliki `.cpp`) i nowe rodzaje błędów: nieważna referencja po usunięciu obiektu (np. po anulowaniu przelewu cyklicznego trzeba najpierw zapamiętać jego opis), niejawne konwersje (`bool` → `int`), brak kontroli przepełnienia liczb (zakres `long long` jest tu jednak daleko poza kwotami możliwymi do wpisania).
