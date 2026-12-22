# System bankowy: Python, Java i C++

Program konsolowy symulujący kilka banków, ich klientów i rachunki. Po uruchomieniu są już przykładowe banki, klienci, rachunki i instrumenty finansowe.

**Sprawozdanie:** [docs/README.md](docs/README.md).

## Uruchomienie

| Wersja | Wymagania | Program | Testy |
|---|---|---|---|
| Python | Python 3.9+ | `python main.py` (w folderze `python`) | `python -m unittest discover -s tests -v` (w folderze `python`) |
| Java | JDK 17+ | `java\run.bat` | `java\test.bat` (przy pierwszym uruchomieniu pobiera JUnit 5) |
| C++ | Visual Studio 2022 (Build Tools) z kompilatorem C++, C++17 | `cpp\run.bat` | `cpp\test.bat` (przy pierwszym uruchomieniu pobiera Catch2) |

## Menu

- **Ekran startowy:** logowanie (wybór klienta), rejestracja nowego klienta, przesuwanie czasu, panel administratora.
- **Panel klienta:** otwarcie rachunku, wpłata, wypłata, przelewy, historia rachunku (wszystko / wpływy / wydatki / od największej kwoty), inwestycje.
- **Przelewy:** wewnętrzny, zewnętrzny, natychmiastowy, przelewy cykliczne (ustawienie, lista, anulowanie).
- **Inwestycje:** podgląd portfela, otwarcie rachunku inwestycyjnego, kupno i sprzedaż instrumentów.
- **Panel administratora:** zmiana ceny instrumentu.

## Struktura

Wszystkie trzy wersje mają te same klasy. W Javie każda klasa jest w osobnym pliku w `java/src/bank`, a testy w `java/test/bank/BankTest.java`. W C++ każdy plik z wersji w Pythonie to para plików `.h` (opis klasy) + `.cpp` (kod metod) w `cpp/src` (np. `accounts.py` → `Accounts.h`, `Accounts.cpp`; `Repository.h` i `Errors.h` bez pliku `.cpp`), a testy są w `cpp/test/test_bank.cpp`. Pliki wersji w Pythonie:

| Plik (folder `python`) | Zawartość |
|---|---|
| `money.py` | `Money`: kwota w groszach, przeciążone operatory |
| `errors.py` | `BankError`, `InsufficientFundsError` |
| `repository.py` | `Repository[T]`: przechowuje obiekty dowolnego typu T |
| `transaction.py` | `Transaction` (dataclass), `TransactionType` (enum) |
| `fees.py` | `FeePolicy` (klasa abstrakcyjna: strategia opłat) i `NoFee`, `FixedFee`, `PercentFee` |
| `accounts.py` | `BankAccount` (klasa abstrakcyjna) i 4 rodzaje rachunków |
| `instrument.py` | `Instrument`: instrument finansowy z ceną |
| `customer.py` | `Customer`: klient i jego rachunki |
| `bank.py` | `Bank`: bank i jego klienci |
| `transfers.py` | `Transfer` (klasa abstrakcyjna), 3 rodzaje przelewów, `CyclicTransfer` (przelew cykliczny), `PendingDelivery` (przelew w drodze) |
| `bank_system.py` | `BankSystem`: banki, klienci, przelewy, czas |
| `console_app.py` | `ConsoleApp`: menu tekstowe |
| `main.py` | dane przykładowe i start programu |
| `tests/test_bank.py` | testy logiki biznesowej (`unittest`) |

## Przyjęte uproszczenia

- Kwoty są przechowywane w groszach jako nieujemne liczby całkowite. Ułamki grosza są odrzucane.
- Czas to numer dnia, a miesiąc ma 30 dni. Czas przesuwa opcja „Przesuń czas”.
- Wszystkie banki działają w jednym programie, więc przelew zewnętrzny trafia do innego banku tego samego systemu. Przelew wewnętrzny działa tylko w jednym banku, a zewnętrzny tylko między różnymi bankami.
- Przelew zewnętrzny jest pobierany od razu, a odbiorca dostaje pieniądze następnego dnia. Przy zamykaniu programu przelewy w drodze są dostarczane.
- Przelew cykliczny w tym samym banku jest przelewem wewnętrznym, do innego banku zewnętrznym. Gdy brakuje środków, jest pomijany do następnego terminu.
- Ceny instrumentów zmienia administrator.
- Po zamknięciu system nie przyjmuje już operacji. Dane znikają po zamknięciu programu.

## Opłaty

| Operacja | Opłata |
|---|---|
| Wypłata lub przelew z rachunku osobistego, oszczędnościowego i inwestycyjnego | brak |
| Wypłata lub przelew z rachunku firmowego | 2.00 zł albo 1% kwoty (wybór przy otwieraniu) |
| Przelew wewnętrzny i zewnętrzny | bez dodatkowej opłaty |
| Przelew natychmiastowy | dodatkowo 5.00 zł |
| Zakup i sprzedaż instrumentów | brak |

Rachunek oszczędnościowy dostaje co miesiąc 1/12 z 5% salda (kapitalizacja miesięczna).

## Diagramy

Folder `diagramy`: `diagram_klas.drawio` i `diagram_przypadkow_uzycia.drawio`, do otwarcia na https://app.diagrams.net. Obrazy PNG są w `docs/img`.
Pliki są tworzone skryptem `generate_diagrams.py` (`python generate_diagrams.py` w folderze `diagramy`), a potem można je poprawiać ręcznie.
