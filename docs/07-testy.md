# 7. Testy

Testy sprawdzają logikę biznesową bez interfejsu użytkownika. Te same scenariusze z tymi samymi oczekiwanymi kwotami sprawdzają wersje w Javie i C++. Dzięki temu wiadomo, że trzy implementacje zachowują się tak samo.

## 7.1. Uruchomienie

| Wersja | Polecenie | Wynik |
|---|---|---|
| Python | `python -m unittest discover -s tests -v` (z folderu `python`) | 38 testów, wszystkie zaliczone |
| Java | `java\test.bat` (JUnit 5, przy pierwszym uruchomieniu pobiera `junit.jar`) | 36 testów, wszystkie zaliczone |
| C++ | `cpp\test.bat` (Catch2, przy pierwszym uruchomieniu pobiera `catch.hpp`) | 35 przypadków testowych (92 asercje) i 9 sprawdzeń `static_assert`, wszystkie zaliczone |

## 7.2. Scenariusze

Każdy test zaczyna od tego samego stanu: dwa banki (Północny, Południowy), klienci Jan Kowalski i Anna Nowak w pierwszym banku, Piotr Zieliński w drugim, 1000 zł na rachunku Jana.

| Grupa | Scenariusze |
|---|---|
| `Money` | parsowanie („12.5”, „12,05”, „7”; odrzucenie „”, „-1”, „1.234”, „abc”, „1e3”); działania i porównania; brak wartości ujemnych; tylko całkowita liczba groszy; niezmienność; hash; walidacja `Transaction` |
| Rachunki | nowy klient ma rachunek osobisty 0002-1; wypłata bez opłaty; brak środków nie zmienia salda ani historii; zerowa kwota odrzucona; saldo (Python) / historia (Java) tylko do odczytu; opłata stała 2 zł i wpisy w historii; opłata 1%; opłata musi zmieścić się w saldzie; filtr historii lambdą; historia od największej kwoty; odsetki 5 zł od 1200 zł w dniu 30 |
| Przelewy | wewnętrzny tylko w jednym banku; zewnętrzny tylko do innego banku; ten sam rachunek odrzucony; wewnętrzny bez opłaty; natychmiastowy z opłatą 5 zł; zewnętrzny dociera następnego dnia; zamknięcie systemu dostarcza przelew w drodze; zamknięty system odrzuca operacje; cykliczny co 2 dni; rodzaj przelewu cyklicznego zależny od banków; pominięcie przy braku środków; anulowanie |
| Przeciążanie | `get_customer` dla `int`, `str`, `bool`; zachowanie przyczyny wyjątku (`raise ... from`); `get_accounts` dla banku i klienta; nieznany typ → `TypeError` |
| Sesja | wylogowanie także po wyjątku |
| Inwestycje | kupno i sprzedaż, wycena po zmianie ceny; brak środków nie zmienia portfela; sprzedaż ponad stan; unikalny symbol instrumentu; cena większa od zera |

## 7.3. Czego testy nie obejmują

- Ekranów konsoli: sprawdzane ręcznie (także przez podanie przygotowanych danych na standardowe wejście).
- `__del__`: z natury nie ma gwarantowanego momentu wywołania.

## 7.4. Różnice między zestawami testów

Scenariusze biznesowe są takie same, a różnice wynikają z języka:

| Test w Pythonie | W Javie | Dlaczego |
|---|---|---|
| `Money(0.5)`, `Money("100")`, `Money(True)` → `TypeError` | brak | typ `long` wyklucza je przy kompilacji |
| zmiana pola `Money` → `AttributeError` | brak | pole `final`, brak setterów: kod zmieniający się nie skompiluje |
| `get_customer(True)` → `TypeError` | brak | `getCustomer(boolean)` się nie skompiluje |
| `get_accounts(3.14)` → `TypeError` | brak | wywołanie z niepasującym typem się nie skompiluje |
| `account.balance = ...` → `AttributeError` | historia zwraca listę niemodyfikowalną (`UnsupportedOperationException`) | w Javie brak settera wykrywa kompilator, więc sprawdzana jest niemodyfikowalność listy |

Wniosek: im więcej sprawdza kompilator, tym mniej testów potrzeba na „niepoprawne użycie” klas.

## 7.5. C++

Testy są w [`cpp/test/test_bank.cpp`](../cpp/test/test_bank.cpp) i używają biblioteki **Catch2** (wersja 2, jeden plik nagłówkowy). Wspólny stan startowy daje struktura `BaseFixture` użyta w `TEST_CASE_METHOD`: konstruktor przygotowuje dane jak `setUp`, a destruktor `~BankSystem()` zamyka system jak `tearDown`.

| Test w Pythonie | W C++ | Dlaczego |
|---|---|---|
| `Money(0.5)`, `Money("100")` → `TypeError` | brak | konstruktor przyjmuje `long long`; tekst się nie skompiluje |
| `Money(True)` → `TypeError` | `static_assert(!std::is_convertible_v<long long, Money>)` | konstruktor `explicit`: liczba nie zamieni się niejawnie w kwotę |
| zmiana pola `Money`, `account.balance = ...` → `AttributeError` | brak | pola `private`, brak setterów: taki kod się nie skompiluje |
| `get_customer(True)` → `TypeError` | `static_assert(!CanGetCustomer<bool>::value)` | wersja `bool` jest usunięta (`= delete`); sprawdzenie przez SFINAE w czasie kompilacji |
| `get_accounts(3.14)` → `TypeError` | brak | wywołanie z niepasującym typem się nie skompiluje |
| hash `Money` | brak | `Money` nie jest kluczem w kontenerze haszującym |
| `with system:` zamyka system | `close()` wywołane dwa razy dostarcza przelew tylko raz | blok `with` odpowiada zakresowi obiektu; po zniszczeniu systemu nie da się już sprawdzić salda |
| – | `static_assert`: brak kopiowania `BankAccount`, `Customer`, `BankSystem`, `Repository`; `Repository` można przenieść; klasy abstrakcyjne | reguły własności i abstrakcyjności sprawdza kompilator |
| – | kopiowanie i przenoszenie `Transaction` | wymaganie zadania (konstruktory kopiujący i przenoszący) |
| – | anulowany przelew cykliczny w drodze i tak dochodzi | sprawdza, że `shared_ptr` utrzymuje przelew w kolejce |
| – | nieudane dodanie instrumentu (zła cena) nie zajmuje symbolu | `addInstrument` przyjmuje dane, a nie gotowy obiekt, więc musi wycofać wpis w `std::set` |
| – | `getCustomer("0002")` (literał tekstowy) | sprawdza, że wersja `const char*` chroni przed usuniętą wersją `bool` |

Wynik:

```
All tests passed (92 assertions in 35 test cases)
```
