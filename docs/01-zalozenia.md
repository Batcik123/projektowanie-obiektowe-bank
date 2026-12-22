# 1. Założenia i wymagania

## 1.1. Cel

Celem projektu jest zaprojektowanie prostego systemu bankowego i napisanie go trzy razy: w Pythonie, Javie i C++. We wszystkich trzech wersjach program robi to samo i ma te same klasy. Dzięki temu można porównać, jak każdy język realizuje podstawowe mechanizmy programowania obiektowego: hermetyzację, abstrakcję, dziedziczenie, polimorfizm, kompozycję, przeciążanie operatorów, programowanie generyczne i zarządzanie pamięcią. Program działa w terminalu.

## 1.2. Co program potrafi

| Element | Jak działa w projekcie |
|---|---|
| Bank | w systemie jest kilka banków; każdy ma swoich klientów |
| Klient | ma numer, imię i nazwisko, bank i listę rachunków; przy rejestracji dostaje rachunek osobisty |
| Rachunek osobisty | wpłaty, wypłaty, przelewy, bez opłat |
| Rachunek oszczędnościowy | 5% w skali roku, odsetki dopisywane co miesiąc |
| Rachunek firmowy | opłata za wypłatę i przelew; klient wybiera przy otwieraniu, czy jest stała, czy procentowa |
| Rachunek inwestycyjny | kupno i sprzedaż instrumentów (np. akcji); wartość portfela liczona po aktualnych cenach |
| Przelew wewnętrzny | między rachunkami tego samego banku, od razu |
| Przelew zewnętrzny | do innego banku; odbiorca dostaje pieniądze następnego dnia |
| Przelew natychmiastowy | do dowolnego banku, od razu, z dodatkową opłatą |
| Przelew cykliczny | powtarza się co podaną liczbę dni; można go wyświetlić i anulować |
| Historia transakcji | zapisuje każdą operację i opłatę; można pokazać wszystko, same wpływy, same wydatki albo od największej kwoty |
| Administrator | zmienia ceny instrumentów; dwa instrumenty nie mogą mieć tego samego symbolu |

## 1.3. Uproszczenia

- Kwoty są zapisane w groszach jako liczby całkowite, nigdy ujemne. Ułamki grosza są odrzucane.
- Czas jest udawany: to numer dnia, a miesiąc ma 30 dni. Czas przesuwa użytkownik w menu.
- Wszystkie banki działają w jednym programie, więc przelew zewnętrzny trafia do innego banku w tym samym programie.
- Przelew wewnętrzny działa tylko w jednym banku, a zewnętrzny tylko między różnymi bankami.
- Przelew cykliczny w tym samym banku jest przelewem wewnętrznym, a do innego banku zewnętrznym. Gdy brakuje pieniędzy, jest pomijany do następnego terminu.
- Odsetki są liczone od salda na koniec miesiąca.
- Przy zamykaniu programu przelewy, które są jeszcze w drodze, są dostarczane. Dane nie są zapisywane na dysku.

## 1.4. Opłaty

| Operacja | Opłata |
|---|---|
| Wypłata lub przelew z rachunku osobistego, oszczędnościowego i inwestycyjnego | brak |
| Wypłata lub przelew z rachunku firmowego | 2.00 zł albo 1% kwoty (wybór przy otwieraniu) |
| Przelew wewnętrzny i zewnętrzny | bez dodatkowej opłaty |
| Przelew natychmiastowy | dodatkowo 5.00 zł |
| Kupno i sprzedaż instrumentów | brak |

Opłata rachunku i opłata za rodzaj przelewu się sumują. Odbiorca zawsze dostaje pełną kwotę przelewu.

## 1.5. Przypadki użycia

![Diagram przypadków użycia](img/diagram_przypadkow_uzycia.png)

Plik draw.io: [`diagramy/diagram_przypadkow_uzycia.drawio`](../diagramy/diagram_przypadkow_uzycia.drawio).

| Aktor | Co może zrobić |
|---|---|
| Użytkownik (każdy, także ktoś, kto nie jest jeszcze klientem) | przesunąć czas, zarejestrować się jako nowy klient |
| Klient (to też użytkownik) | zalogować się, otworzyć rachunek, wpłacić, wypłacić, obejrzeć historię i swoje rachunki, zrobić przelew, ustawić, obejrzeć i anulować przelew cykliczny, obejrzeć portfel, kupić i sprzedać instrument |
| Administrator (to też użytkownik) | zmienić cenę instrumentu |
