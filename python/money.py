from __future__ import annotations

import re
from functools import total_ordering

from errors import BankError


@total_ordering
class Money:
    """Kwota w złotych, przechowywana jako nieujemna liczba całkowita groszy.

    Obiekt jest niezmienny: każda operacja zwraca nowy obiekt Money.
    Dzięki temu może być kluczem słownika i wartością domyślną argumentu.
    """

    # __slots__: obiekt ma tylko to jedno pole, nie da się dopisać innych.
    __slots__ = ("_grosze",)

    def __init__(self, grosze: int) -> None:
        # bool to podklasa int (True == 1), więc trzeba go odrzucić osobno.
        if not isinstance(grosze, int) or isinstance(grosze, bool):
            raise TypeError(f"Kwota musi być liczbą całkowitą groszy, a jest {type(grosze).__name__}.")
        if grosze < 0:
            raise BankError("Kwota nie może być ujemna.")
        # Zwykłe przypisanie blokuje __setattr__ poniżej, więc omijamy go jeden raz.
        object.__setattr__(self, "_grosze", grosze)

    def __setattr__(self, name: str, value: object) -> None:
        raise AttributeError("Money jest niezmienne: utwórz nowy obiekt.")

    def __delattr__(self, name: str) -> None:
        raise AttributeError("Money jest niezmienne.")

    @classmethod
    def parse(cls, text: str) -> Money:
        """Zamienia tekst, np. "12.50" lub "12,50", na obiekt Money.

        Bez float: 0.1 + 0.2 != 0.3 w liczbach zmiennoprzecinkowych,
        więc złote i grosze są czytane osobno jako liczby całkowite.
        """
        text = text.strip().replace(",", ".")
        if not re.fullmatch(r"[0-9]{1,7}(\.[0-9]{1,2})?", text):
            raise BankError("Niepoprawna kwota.")
        zlote, _, grosze = text.partition(".")
        return cls(int(zlote) * 100 + int(grosze.ljust(2, "0")))

    @property
    def grosze(self) -> int:
        return self._grosze

    def is_zero(self) -> bool:
        return self._grosze == 0

    # --- Przeciążanie operatorów ---

    def __add__(self, other: Money) -> Money:
        return Money(self._grosze + other._grosze)

    def __sub__(self, other: Money) -> Money:
        # Wynik ujemny zgłosi wyjątek w __init__: kwota nigdy nie jest ujemna.
        return Money(self._grosze - other._grosze)

    def __mul__(self, number: int) -> Money:
        return Money(self._grosze * number)

    def __floordiv__(self, number: int) -> Money:
        """Dzielenie bez reszty: ułamki grosza są odrzucane."""
        return Money(self._grosze // number)

    def __eq__(self, other: object) -> bool:
        if not isinstance(other, Money):
            return NotImplemented
        return self._grosze == other._grosze

    def __lt__(self, other: Money) -> bool:
        # @total_ordering dopisuje na tej podstawie <=, > i >=.
        if not isinstance(other, Money):
            return NotImplemented
        return self._grosze < other._grosze

    def __hash__(self) -> int:
        # Równe obiekty muszą mieć równy hash, więc liczymy go z groszy.
        return hash(self._grosze)

    def __str__(self) -> str:
        return f"{self._grosze // 100}.{self._grosze % 100:02d} zł"

    def __repr__(self) -> str:
        return f"Money({self._grosze})"
