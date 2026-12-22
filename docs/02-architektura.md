# 2. Architektura

Projekt jest wspólny dla trzech wersji. Klasy i ich zadania są takie same, a różnice wynikają tylko z języka.

## 2.1. Części programu

| Część | Klasy | Za co odpowiada |
|---|---|---|
| Menu | `ConsoleApp`, `main` | czyta to, co wpisuje użytkownik, i wypisuje wyniki; `main` tworzy przykładowe dane |
| System | `BankSystem` | łączy wszystkie banki: nadaje numery klientom, wykonuje przelewy, przesuwa czas |
| Logika banku | `Bank`, `Customer`, rachunki, opłaty, przelewy, `Transaction`, `Instrument` | zasady działania banku |
| Klasy pomocnicze | `Money`, `Repository<T>`, `BankError` | kwoty, przechowywanie list obiektów, błędy |

Klasy logiki banku nic nie wypisują na ekran i nic nie czytają z klawiatury. Robi to tylko menu. Nawet `BankSystem.next_day()` nie wypisuje komunikatów, tylko je zwraca, a wypisuje je `ConsoleApp`.

Dzięki temu:
- testy sprawdzają logikę banku bez menu;
- przy przepisywaniu programu do innego języka logikę można przenosić klasa po klasie, a zmienia się tylko menu.

## 2.2. Kto czym zarządza

- `BankSystem` przechowuje wszystkie banki, klientów, instrumenty, przelewy cykliczne i przelewy w drodze.
- `Bank` ma listę swoich klientów.
- `Customer` tworzy i przechowuje swoje rachunki.
- Każdy rachunek ma obiekt opłaty (`FeePolicy`) i historię transakcji.
- Przelew cykliczny (`CyclicTransfer`) ma w sobie zwykły przelew, który powtarza.

Na diagramie klas są dwa rodzaje „posiadania”:
- **kompozycja** (pełny romb): część należy do całości i bez niej nie istnieje, np. rachunek bez klienta;
- **agregacja** (pusty romb): całość tylko zna części, np. bank ma listę klientów, ale klientów tworzy i przechowuje `BankSystem`.

Obiekt tworzy ta klasa, która ma potrzebne dane:
- `BankSystem` tworzy klientów, bo zna wszystkich klientów i może nadać każdemu inny numer (0001, 0002, …);
- `Customer` tworzy swoje rachunki, bo zna swój numer i liczbę swoich rachunków (numer rachunku to np. 0001-2);
- przelew tworzy menu (z wyboru użytkownika) albo `BankSystem` (przelew cykliczny), a wykonuje go zawsze `BankSystem`.

## 2.3. Diagram klas

![Diagram klas](img/diagram_klas.png)

Plik draw.io: [`diagramy/diagram_klas.drawio`](../diagramy/diagram_klas.drawio). Nazwy pól i metod są według wersji w Pythonie. W Javie i C++ nazwy są zapisane według zwyczajów tych języków (np. `getBalance()` zamiast `balance`), ale klasy i powiązania są takie same.

## 2.4. Mechanizmy obiektowe w projekcie

Tabela odpowiada tabeli z treści zadania. Szczegóły dla każdego języka są w rozdziałach 3–5.

| Mechanizm | Co to znaczy | Gdzie w projekcie |
|---|---|---|
| Klasy i obiekty | klasa to opis, a obiekt to konkretna rzecz utworzona według tego opisu | `Bank`, `Customer`, `BankAccount`, `Transaction`; każdy klient to osobny obiekt klasy `Customer` |
| Hermetyzacja | obiekt ukrywa swoje dane i pozwala je zmieniać tylko przez swoje metody | saldo rachunku można z zewnątrz tylko odczytać; zmieniają je tylko `deposit` i `withdraw`, które sprawdzają kwotę i zapisują historię |
| Abstrakcja | klasa opisuje to, co wspólne, ale nie da się utworzyć jej obiektu | `BankAccount`, `Transfer`, `FeePolicy`: nie ma „rachunku w ogóle”, zawsze jest konkretny rodzaj |
| Dziedziczenie | klasa przejmuje pola i metody innej klasy i dodaje swoje | 4 rodzaje rachunków dziedziczą po `BankAccount`, 3 rodzaje przelewów po `Transfer`, 3 rodzaje opłat po `FeePolicy` |
| Polimorfizm | to samo wywołanie działa inaczej dla różnych rodzajów obiektów | `execute_transfer` działa dla każdego przelewu, a opłatę i termin podaje sam przelew; `end_of_month` coś robi tylko na rachunku oszczędnościowym |
| Kompozycja | obiekt składa się z innych obiektów | rachunek ma obiekt opłaty i historię; klient ma rachunki; przelew cykliczny ma zwykły przelew |
| Przesłanianie metod | podklasa podaje własną wersję metody z klasy bazowej | `calculate_fee` w `NoFee`, `FixedFee`, `PercentFee`; `type_name` w każdym rachunku; `extra_fee` w `InstantTransfer` |
| Przeciążanie metod | kilka wersji metody o tej samej nazwie, różniących się argumentami | `get_customer` (numer jako liczba albo jako tekst), `get_accounts` (dla banku albo dla klienta) |
| Przeciążanie operatorów | własne znaczenie znaków `+`, `<`, `==` dla swojej klasy | `Money`: kwota + kwota, porównywanie kwot |
| Szablony i generyki | jedna klasa działa dla różnych typów | `Repository<T>` przechowuje banki, klientów, instrumenty i przelewy cykliczne (w Pythonie i Javie także historię rachunku) |
| Funkcje lambda | krótka funkcja bez nazwy, podawana jako argument | filtry historii (tylko wpływy, tylko wydatki), sortowanie historii od największej kwoty |
| Wyjątki | sposób zgłoszenia błędu, który przerywa operację | `InsufficientFundsError` przy wypłacie większej niż saldo; menu łapie błąd i wypisuje komunikat |
| Wskaźniki i referencje (C++) | sposób wskazania obiektu bez robienia jego kopii | klient trzyma swoje rachunki przez `unique_ptr`; rachunek zna właściciela przez referencję |
| Konstruktory i destruktory | konstruktor przygotowuje nowy obiekt, a destruktor sprząta przed jego usunięciem | konstruktor `Transaction` sprawdza dane; w C++ destruktor `BankSystem` dostarcza przelewy w drodze |

## 2.5. Przykład: przelew natychmiastowy krok po kroku

1. Klient wybiera w menu przelew natychmiastowy, swój rachunek, odbiorcę i kwotę. `ConsoleApp` tworzy obiekt `InstantTransfer(source, target, amount)`. Konstruktor sprawdza, czy rachunki są różne, a kwota większa od zera.
2. `ConsoleApp` przekazuje przelew do `BankSystem.execute_transfer(transfer)`.
3. `execute_transfer` woła `transfer.charge_sender(day)`, a ta metoda woła `source.withdraw(...)` z dodatkową opłatą 5 zł.
4. `withdraw` pyta obiekt opłaty rachunku o opłatę, dodaje do niej 5 zł i sprawdza saldo. Gdy pieniędzy brakuje, zgłasza `InsufficientFundsError` i niczego nie zmienia. Gdy wystarcza, zmniejsza saldo, zapisuje historię i zwraca opłatę.
5. `delivery_delay()` przelewu natychmiastowego zwraca 0, więc system od razu woła `transfer.deliver(day)`, a ta metoda wpłaca kwotę odbiorcy.
6. Menu wypisuje pobraną opłatę.

`execute_transfer` nie sprawdza, jaki to przelew. O opłatę i termin pyta sam obiekt przelewu. To najważniejsze miejsce, w którym projekt korzysta z polimorfizmu.

## 2.6. Najważniejsze decyzje

| Decyzja | Dlaczego |
|---|---|
| Kwoty jako klasa `Money`, liczone w groszach | liczby z przecinkiem dają błędy zaokrągleń (0.1 + 0.2 to nie dokładnie 0.3); zasady dotyczące kwot są w jednym miejscu; można pokazać przeciążanie operatorów |
| `BankAccount` jest klasą abstrakcyjną | nie ma „zwykłego” rachunku; wspólny kod (saldo, historia, wypłata) jest w jednym miejscu |
| Opłaty jako osobne obiekty (`FeePolicy`) | rodzaj opłaty nie zależy od rodzaju rachunku: rachunek firmowy może mieć opłatę stałą albo procentową; bez tego potrzebna byłaby osobna klasa dla każdego połączenia |
| Rachunek bez opłat ma obiekt `NoFee` | `withdraw` zawsze pyta obiekt opłaty i nie musi sprawdzać, czy opłata w ogóle jest |
| Każdy rodzaj przelewu to osobna klasa | nowy rodzaj przelewu to nowa klasa, bez zmian w `BankSystem` |
| Przebieg przelewu jest zapisany raz, w klasie `Transfer` | podklasy zmieniają tylko szczegóły: nazwę, opłatę i termin dostarczenia |
| Przelew cykliczny zawiera zwykły przelew | może powtarzać przelew wewnętrzny albo zewnętrzny bez osobnych klas |
| Dane są sprawdzane w konstruktorach | nie da się utworzyć np. przelewu na zero złotych, więc później nie trzeba tego sprawdzać |
| Udawany czas (numer dnia) | wyniki są zawsze takie same, więc łatwo testować i pokazywać program |
| Jawne zamykanie systemu (`close`) | przelewy w drodze są dostarczane w znanym momencie; w Pythonie i Javie nie wiadomo, kiedy obiekt zostanie usunięty z pamięci |

## 2.7. Jak rozbudować system

Zadanie wymaga, żeby system dało się rozszerzać o kolejne rodzaje rachunków i operacji.

**Nowy rodzaj rachunku**, np. rachunek dla dziecka:
1. nowa klasa dziedzicząca po `BankAccount` z własną nazwą (`type_name`) i, jeśli trzeba, własnym `end_of_month`;
2. w `Customer` nowa metoda `open_..._account()`;
3. w menu nowa opcja.

Wpłaty, wypłaty, przelewy i historia działają od razu, bo są zapisane w `BankAccount`.

**Nowy rodzaj przelewu:** nowa klasa dziedzicząca po `Transfer` z własną nazwą i, jeśli trzeba, własną opłatą (`extra_fee`) albo terminem (`delivery_delay`), oraz nowa opcja w menu. `BankSystem` się nie zmienia.

**Nowy rodzaj opłaty:** nowa klasa dziedzicząca po `FeePolicy` z własnym `calculate_fee` i dopisanie jej do listy opłat w menu. Rachunki się nie zmieniają.
