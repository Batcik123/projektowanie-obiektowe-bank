# 8. Wnioski

## 8.1. Projekt nie zależy od języka

Klasy zaprojektowano raz, w Pythonie, a potem przeniesiono do Javy i C++ bez zmian w ich podziale i zadaniach. We wszystkich trzech wersjach działają te same pomysły: kwota jako klasa `Money`, opłaty jako osobne obiekty (`FeePolicy`), rodzaje przelewów jako podklasy `Transfer`, przelew cykliczny, który zawiera zwykły przelew, i jedno repozytorium `Repository<T>` dla różnych typów. Dobry podział na klasy to cecha projektu, a nie języka.

Język zmienia tylko to, jak się te pomysły zapisuje. Przykład: zasada „przebieg przelewu się nie zmienia” w Pythonie jest tylko umową, w Javie zapisuje ją słowo `final`, a w C++ brak słowa `virtual`.

## 8.2. Gdzie języki różnią się najbardziej

1. **Kiedy wychodzi błąd.** Python sprawdza typy i klasy abstrakcyjne dopiero podczas działania programu, więc część zasad trzeba zaprogramować samemu i sprawdzić testami (np. czy kwota jest liczbą całkowitą). Java i C++ wykrywają takie błędy przy kompilacji: błędny program w ogóle się nie uruchomi.
2. **Pamięć.** W Pythonie i Javie pamięć zwalnia się sama, ale nie wiadomo kiedy. Dlatego zamknięcie systemu wymaga osobnej konstrukcji: `with` albo `try-with-resources`. W C++ trzeba samemu zdecydować, kto usuwa każdy obiekt (`unique_ptr`, `shared_ptr`, zwykły wskaźnik). W zamian destruktor działa w znanym momencie. Tę różnicę widać też na diagramie klas. Kompozycja i agregacja, które w Pythonie i Javie są tylko opisem, w C++ wynikają z typu pola: `unique_ptr` (obiekt należy do nas) albo zwykły wskaźnik (tylko go znamy).
3. **Przeciążanie.** Java i C++ pozwalają napisać kilka metod o tej samej nazwie. Python nie, więc jedna metoda sprawdza typ argumentu. Operatory (`+`, `<`) można przeciążać w Pythonie i C++, a w Javie nie, więc tam są metody `plus` i `isLessThan`.
4. **Generyki i szablony.** Ta sama klasa `Repository<T>` jest w Pythonie tylko podpowiedzią dla programisty, w Javie typem sprawdzanym przez kompilator, a w C++ przepisem, z którego kompilator robi osobną klasę dla każdego typu.
5. **Prywatność.** W Pythonie to umowa (podkreślenia), a w Javie i C++ zakaz sprawdzany przez kompilator. C++ ma dodatkowo `friend`, czyli dostęp do części prywatnej dla jednej wybranej klasy.

## 8.3. Co z tego wynika

- **Python** daje najkrótszy kod i najszybciej się w nim pisze, ale poprawność bardziej zależy od testów. Dobrze się nadawał do zaprojektowania programu przed przeniesieniem go do pozostałych języków.
- **Java** wymaga więcej pisania (jedna klasa w pliku, metody do odczytu pól, kilka wersji metody zamiast argumentów domyślnych). W zamian kompilator pilnuje typów, a w większym programie łatwo się odnaleźć.
- **C++** wymaga najwięcej decyzji: kto usuwa obiekt, czy obiekt można kopiować, które metody są `virtual`. W zamian sprzątanie działa w znanym momencie, a kompilator sprawdza najwięcej. Nowy rodzaj błędu to użycie obiektu, który został już usunięty. Dlatego np. opis anulowanego przelewu cyklicznego trzeba zapamiętać przed jego usunięciem.
- Zamykanie systemu pokazuje różnice najlepiej. Ta sama metoda `close()` jest w Pythonie wywoływana przez `with`, w Javie przez `try-with-resources`, a w C++ przez destruktor zmiennej lokalnej, bez żadnego dodatkowego zapisu.

## 8.4. Wspólne testy

Testy w trzech językach sprawdzają te same sytuacje z tymi samymi kwotami (rozdział 7). Dzięki temu przy przepisywaniu programu do kolejnego języka było jasne, kiedy praca jest skończona: gdy wszystkie sytuacje dają te same wyniki.

## 8.5. Ograniczenia

- Program jest symulacją: dane są tylko w pamięci, czas to numer dnia, a wszystkie banki działają w jednym programie.
- Logowanie polega na wybraniu klienta z listy, bez haseł.
- Diagram klas używa nazw z wersji w Pythonie. Klasy i powiązania są takie same we wszystkich wersjach.
