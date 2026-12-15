# 1. Założenia i wymagania

## 1.1. Cel

Celem projektu jest zaprojektowanie obiektowego systemu bankowego i zaimplementowanie tej samej logiki biznesowej w trzech językach: Pythonie, Javie i C++. Wspólny projekt pozwala porównać, jak każdy język realizuje hermetyzację, abstrakcję, dziedziczenie, polimorfizm, kompozycję, przeciążanie, programowanie generyczne i zarządzanie cyklem życia obiektów.

Aplikacja działa w terminalu. Zgodnie z treścią zadania nie ma interfejsu graficznego, bazy danych ani połączenia z prawdziwymi usługami bankowymi.

## 1.2. Zakres funkcjonalny

| Element | Realizacja w projekcie |
|---|---|
| Bank | kilka banków w jednym systemie; każdy ma swoich klientów |
| Klient | numer, imię i nazwisko, bank, lista rachunków; przy rejestracji dostaje rachunek osobisty |
| Rachunek osobisty | wpłaty, wypłaty, przelewy, bez opłat |
| Rachunek oszczędnościowy | 5% w skali roku, kapitalizacja co miesiąc |
| Rachunek firmowy | opłata za wypłatę i przelew wybierana przy otwarciu: stała albo procentowa |
| Rachunek inwestycyjny | kupno i sprzedaż instrumentów, portfel wyceniany po aktualnych cenach |
| Przelew wewnętrzny | między rachunkami tego samego banku, od razu |
| Przelew zewnętrzny | do innego banku, odbiorca dostaje pieniądze następnego dnia |
| Przelew natychmiastowy | do dowolnego banku, od razu, z dodatkową opłatą |
| Przelew cykliczny | powtarzany co określoną liczbę dni; można go przeglądać i anulować |
| Historia transakcji | każda operacja i opłata jest zapisywana; widoki: wszystko, wpływy, wydatki, od największej kwoty |
| Administrator | zmienia ceny instrumentów finansowych; symbol instrumentu jest unikalny |

## 1.3. Przyjęte uproszczenia

- Kwoty są przechowywane w groszach jako nieujemne liczby całkowite. Ułamki grosza są odrzucane.
- Czas jest symulowany: to numer dnia, a miesiąc ma 30 dni. Czas przesuwa użytkownik.
- Wszystkie banki działają w jednym programie, więc przelew zewnętrzny trafia do innego banku tego samego systemu.
- Przelew wewnętrzny działa tylko w jednym banku, a zewnętrzny tylko między różnymi bankami.
- Przelew cykliczny w tym samym banku jest przelewem wewnętrznym, do innego banku zewnętrznym. Gdy brakuje środków, jest pomijany do następnego terminu.
- Odsetki są liczone od salda na koniec miesiąca, a nie od średniego salda.
- Przy zamykaniu programu przelewy w drodze są dostarczane. Dane nie są zapisywane na dysku.

## 1.4. Opłaty

| Operacja | Opłata |
|---|---|
| Wypłata lub przelew z rachunku osobistego, oszczędnościowego i inwestycyjnego | brak |
| Wypłata lub przelew z rachunku firmowego | 2.00 zł albo 1% kwoty (wybór przy otwieraniu) |
| Przelew wewnętrzny i zewnętrzny | bez dodatkowej opłaty |
| Przelew natychmiastowy | dodatkowo 5.00 zł |
| Zakup i sprzedaż instrumentów | brak |

Opłata rachunku i opłata za rodzaj przelewu sumują się. Odbiorca zawsze dostaje pełną kwotę przelewu.

## 1.5. Przypadki użycia

![Diagram przypadków użycia](img/diagram_przypadkow_uzycia.png)

Plik źródłowy draw.io: [`diagramy/diagram_przypadkow_uzycia.drawio`](../diagramy/diagram_przypadkow_uzycia.drawio). Poniżej uproszczona wersja tekstowa (Mermaid).

```mermaid
flowchart LR
    U(("Użytkownik"))
    K(("Klient"))
    A(("Administrator"))
    K -->|generalizacja| U
    A -->|generalizacja| U

    subgraph S["System bankowy"]
        T(["Przesuń czas"])
        T1(["Dostarcz przelewy zewnętrzne"])
        T2(["Wykonaj przelewy cykliczne"])
        T3(["Nalicz odsetki<br/>rachunek oszczędnościowy"])
        R(["Zostań nowym klientem"])

        L(["Zaloguj się"])
        O(["Otwórz rachunek<br/>osobisty / oszczędnościowy / firmowy / inwestycyjny"])
        D(["Wpłać środki"])
        W(["Wypłać środki"])
        H(["Przeglądaj historię"])
        B(["Przeglądaj swoje rachunki"])
        P(["Wykonaj przelew<br/>wewnętrzny / zewnętrzny / natychmiastowy"])
        C(["Zarządzaj przelewami cyklicznymi<br/>ustaw / przeglądaj / anuluj"])
        PF(["Przeglądaj portfel inwestycyjny"])
        I(["Kup lub sprzedaj instrument"])
        F(["Pobierz opłatę"])

        Z(["Zmień cenę instrumentu"])
    end

    U --- T
    U --- R
    T -.->|include| T1
    T -.->|include| T2
    T3 -.->|"extend {koniec miesiąca}"| T
    K --- L
    K --- O
    K --- D
    K --- W
    K --- H
    K --- B
    K --- P
    K --- C
    K --- PF
    K --- I
    W -.->|include| F
    P -.->|include| F
    A --- Z
```

Mermaid nie ma grotu w kształcie pustego trójkąta, dlatego uogólnienie aktorów jest tu zwykłą strzałką z podpisem. Na diagramie draw.io jest to poprawny symbol UML.

| Aktor | Przypadki użycia |
|---|---|
| Użytkownik (każdy, także osoba, która nie jest jeszcze klientem) | przesunięcie czasu, rejestracja jako nowy klient |
| Klient | logowanie, otwieranie rachunków (także inwestycyjnego), wpłaty, wypłaty, historia, przegląd swoich rachunków, przelewy, przelewy cykliczne, przegląd portfela, kupno i sprzedaż instrumentów |
| Administrator | zmiana ceny instrumentu |

Relacje między przypadkami użycia:

- **«include»**: krok wykonywany zawsze. Strzałka biegnie od przypadku bazowego do dołączanego. Przy każdym przesunięciu dnia system dostarcza przelewy zewnętrzne i wykonuje przelewy cykliczne, nawet gdy nie ma żadnego do wykonania. Każda wypłata i każdy przelew liczy opłatę; dla rachunków bez opłat wynosi ona zero (obiekt `NoFee`).
- **«extend»**: krok wykonywany tylko pod warunkiem. Strzałka biegnie od rozszerzenia do przypadku bazowego. Odsetki są naliczane tylko na koniec miesiąca i tylko na rachunkach oszczędnościowych. Wybór opłaty pojawia się tylko przy otwieraniu rachunku firmowego.
- Lista klientów na ekranie startowym nie jest osobnym przypadkiem użycia: zastępuje uwierzytelnianie i jest częścią logowania.
- Rachunek inwestycyjny otwiera się w menu inwestycji, ale cel użytkownika jest ten sam co przy innych rachunkach, więc na diagramie jest to jeden przypadek użycia.
