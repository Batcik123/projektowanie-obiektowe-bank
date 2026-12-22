# 7. Testy

Testy sprawdzają działanie klas bez menu w konsoli. Wersje w Pythonie, Javie i C++ sprawdzają te same sytuacje z tymi samymi kwotami. Dzięki temu wiadomo, że trzy programy działają tak samo.

## 7.1. Uruchomienie

| Wersja | Polecenie | Wynik |
|---|---|---|
| Python | `python -m unittest discover -s tests -v` (z folderu `python`) | 36 testów, wszystkie zaliczone |
| Java | `java\test.bat` (JUnit 5, pobierany przy pierwszym uruchomieniu) | 35 testów, wszystkie zaliczone |
| C++ | `cpp\test.bat` (Catch2, pobierany przy pierwszym uruchomieniu) | 34 testy (87 sprawdzeń), wszystkie zaliczone |

## 7.2. Co sprawdzają testy

Każdy test zaczyna od tych samych danych: dwa banki (Północny i Południowy), Jan Kowalski i Anna Nowak w pierwszym banku, Piotr Zieliński w drugim i 1000 zł na rachunku Jana.

| Grupa | Co sprawdzamy |
|---|---|
| Kwoty i wpisy historii | zamiana tekstu na kwotę („12.5”, „12,05”, „7”; złe teksty, np. „-1”, „1.234”, „abc”, są odrzucane); dodawanie, odejmowanie i porównywanie kwot; kwota nigdy nie jest ujemna; wpis historii nie przyjmuje dnia 0 ani kwoty 0 |
| Rachunki | nowy klient ma rachunek osobisty; wypłata bez opłaty; przy braku środków saldo się nie zmienia; kwota 0 jest odrzucana; opłata stała 2 zł i opłata 1% na rachunku firmowym; opłata musi zmieścić się w saldzie; filtr historii lambdą; historia od największej kwoty; odsetki 5 zł od 1200 zł w dniu 30 |
| Przelewy | wewnętrzny działa tylko w jednym banku, a zewnętrzny tylko do innego; przelew na ten sam rachunek jest odrzucany; wewnętrzny jest bez opłaty; natychmiastowy kosztuje 5 zł; zewnętrzny dochodzi następnego dnia; zamknięcie systemu dostarcza przelew w drodze; zamknięty system odrzuca operacje; przelew cykliczny co 2 dni; rodzaj przelewu cyklicznego zależy od banków; przy braku środków przelew cykliczny jest pomijany; anulowanie przelewu cyklicznego |
| Przeciążanie metod | wyszukanie klienta po liczbie i po tekście (także zły tekst „abc” i nieistniejący numer); lista rachunków banku i lista rachunków klienta |
| Inwestycje | kupno i sprzedaż, wartość portfela po zmianie ceny; przy braku środków portfel się nie zmienia; nie można sprzedać więcej, niż się ma; symbol instrumentu jest unikalny; cena musi być większa od zera |

## 7.3. Różnice między językami

33 testy są takie same we wszystkich trzech wersjach. Pozostałe wynikają z różnic między językami:

| Test | Python | Java | C++ | Dlaczego |
|---|---|---|---|---|
| zły typ kwoty, np. `Money(0.5)` albo `Money("100")`, daje `TypeError` | jest | brak | brak | w Javie taki kod się nie skompiluje; w C++ tekst się nie skompiluje, a przy ułamku kompilator ostrzega |
| przypisanie do `money.grosze` i do `account.balance` daje `AttributeError` | są 2 testy | brak | brak | w Javie i C++ pola są `private` i nie ma metod `set...`, więc taki kod się nie skompiluje |
| `get_accounts(3.14)` daje `TypeError` | jest (w teście przeciążania) | brak | brak | w Javie i C++ wywołanie z liczbą się nie skompiluje |
| `equals()` i `hashCode()` w `Money` | brak | jest | brak | wymaganie zadania dla Javy |
| historii nie da się zmienić z zewnątrz (`getHistory().clear()` daje błąd) | brak | jest | brak | Java zwraca listę, której nie da się zmienić; w C++ `getHistory()` zwraca kopię |
| konstruktory kopiujący i przenoszący `Transaction` | brak | brak | jest (w teście `Transaction`) | wymaganie zadania dla C++ |
| anulowany przelew cykliczny, który jest w drodze, i tak dochodzi | brak | brak | jest | sprawdza, że `shared_ptr` utrzymuje przelew w kolejce (5.7) |

Wniosek: im więcej sprawdza kompilator, tym mniej testów potrzeba na złe użycie klas. Dlatego Python ma ich najwięcej.

## 7.4. Narzędzia

- **Python:** biblioteka `unittest`. Metoda `setUp` przygotowuje dane przed każdym testem, a `tearDown` zamyka system po teście.
- **Java:** JUnit 5. To samo robią metody z `@BeforeEach` i `@AfterEach`, a testy są pogrupowane w klasy `@Nested`.
- **C++:** Catch2 (jeden plik `catch.hpp`). Dane startowe są polami struktury `BaseFixture`, które tworzą się przed każdym testem. Po teście struktura znika, a destruktor `~BankSystem()` zamyka system.

## 7.5. Czego testy nie obejmują

- Menu w konsoli. Sprawdziliśmy je ręcznie, a do tego podaliśmy wszystkim trzem programom ten sam zestaw poleceń, łącznie z błędnymi danymi. Wszystkie trzy wypisały dokładnie ten sam tekst.
- `__del__` w Pythonie, bo nie wiadomo, kiedy się wykona.
