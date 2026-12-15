# 8. Wnioski

## 8.1. Projekt obiektowy nie zależy od języka

Architekturę zaprojektowano raz, w Pythonie, a potem przeniesiono do Javy i C++ bez zmian w klasach i odpowiedzialnościach. We wszystkich trzech wersjach działały te same decyzje: warstwy z zależnościami tylko w dół, `Money` jako obiekt wartości, strategia opłat (`FeePolicy` z `NoFee`), hierarchia przelewów (Template Method i Command), przelew cykliczny jako kompozycja i generyczne repozytorium. Wzorce projektowe i podział odpowiedzialności to cecha projektu, a nie języka.

Język zmieniał tylko **zapis** tych decyzji. Przykład: „przebieg przelewu jest stały, a podklasy zmieniają szczegóły” to w Pythonie umowa, w Javie metody `final`, a w C++ metody bez `virtual`.

## 8.2. Gdzie języki różnią się najbardziej

1. **Moment wykrycia błędu.** Python sprawdza typy, abstrakcyjność i poprawność argumentów w czasie działania, więc część reguł trzeba zaprogramować i przetestować (kontrola typu w `Money`, osobna wersja `get_customer` dla `bool`). Java i C++ wykrywają te błędy przy kompilacji. C++ pozwala dodatkowo zabronić wybranych operacji (`= delete`, `explicit`), a w testach sprawdzić to przez `static_assert`.
2. **Zarządzanie pamięcią i cyklem życia obiektów.** W Pythonie i Javie nie trzeba myśleć o tym, kto usuwa obiekt, ale nie wiadomo też, kiedy to nastąpi, więc sprzątanie wymaga jawnej konstrukcji (`with`, `try-with-resources`). W C++ trzeba zaprojektować własność każdego obiektu, ale destruktor działa w znanym momencie (RAII). Ta różnica dotyczy także diagramu klas: kompozycja i agregacja, które w Pythonie i Javie są tylko opisem, w C++ wynikają wprost z typu pola (`unique_ptr` kontra wskaźnik bez własności).
3. **Przeciążanie.** Java i C++ wybierają wersję metody przy kompilacji, Python nie ma przeciążania i zastępuje je `@singledispatchmethod` oraz argumentami domyślnymi. Operatory można przeciążać w Pythonie i C++, w Javie nie.
4. **Generyki i szablony.** Ta sama klasa `Repository<T>` jest w Pythonie podpowiedzią dla narzędzi, w Javie typem sprawdzanym przy kompilacji, a w C++ przepisem, z którego powstaje osobny kod dla każdego typu.
5. **Prywatność.** Python ma tylko umowę (`_`) i zmianę nazwy (`__`); Java i C++ mają modyfikatory sprawdzane przez kompilator. C++ ma dodatkowo `friend`, który pozwala dać dostęp jednej wybranej klasie (`BankSystem` do `CyclicTransfer`).

## 8.3. Co z tych różnic wynika dla projektowania

- **Python** daje najkrótszy kod i najszybszą zmianę projektu, ale poprawność zależy od dyscypliny i testów. Dobrze nadawał się do dopracowania architektury przed przeniesieniem jej do pozostałych języków.
- **Java** wymusza jawne typy i jedną klasę na plik, co wydłuża kod, ale ułatwia orientację w większym projekcie. Brak przeciążania operatorów i argumentów domyślnych jest widoczny w klasie `Money` i w metodach `deposit` / `withdraw`.
- **C++** wymaga najwięcej decyzji: o własności, kopiowaniu, wirtualności i stałości (`const`). W zamian daje przewidywalne sprzątanie i najwięcej kontroli kompilatora. Nowym rodzajem błędu są nieważne referencje: obiekt usunięty z repozytorium przestaje istnieć, więc np. opis anulowanego przelewu cyklicznego trzeba zapamiętać przed jego usunięciem.
- Zamykanie zasobów pokazuje różnicę najlepiej: ta sama metoda `close()` jest w Pythonie wywoływana przez `with`, w Javie przez `try-with-resources`, a w C++ przez destruktor obiektu na stosie, bez żadnej dodatkowej konstrukcji w miejscu użycia.

## 8.4. Jeden projekt i wspólne testy

Testy w trzech językach sprawdzają te same scenariusze z tymi samymi kwotami (rozdział 7). Dzięki temu przeniesienie programu do kolejnego języka miało jasne kryterium ukończenia: wszystkie scenariusze dają te same wyniki. Różnice między zestawami testów same są wnioskiem z porównania: testy reguł, które w Pythonie trzeba sprawdzać w czasie działania, w Javie znikają, a w C++ zamieniają się w sprawdzenia przy kompilacji.

## 8.5. Ograniczenia

- Program jest symulacją: dane są tylko w pamięci, czas jest numerem dnia, a wszystkie banki działają w jednym programie.
- Zakończenie wejścia (Ctrl+C, koniec danych) kończy wersje w Pythonie i Javie komunikatem błędu interpretera; wersja w C++ obsługuje koniec danych i kończy się normalnie.
- Diagram klas używa nazw z wersji w Pythonie; klasy i powiązania są takie same we wszystkich wersjach.
- `Money` w C++ nie sprawdza przepełnienia liczby (Java robi to przez `Math.addExact`, a w Pythonie liczby całkowite nie mają limitu); zakres `long long` jest jednak daleko poza kwotami, które można wpisać.
