from __future__ import annotations

import re

from errors import BankError


class Money:
    """Kwota w złotych, zapisana jako liczba całkowita groszy (np. 1250 = 12.50 zł).

    Każde działanie (+, -, *, //) tworzy nowy obiekt Money.
    """

    def __init__(self, grosze: int) -> None:
        if not isinstance(grosze, int):
            raise TypeError("Kwota musi być liczbą całkowitą groszy.")
        if grosze < 0:
            raise BankError("Kwota nie może być ujemna.")
        self._grosze = grosze

    @classmethod
    def parse(cls, text: str) -> Money:
        """Zamienia tekst, np. "12.50" lub "12,50", na obiekt Money.

        Nie używamy float, bo liczby z przecinkiem liczą się niedokładnie (0.1 + 0.2 != 0.3).
        """
        text = text.strip().replace(",", ".")
        # Od 1 do 7 cyfr złotych, potem ewentualnie kropka i 1-2 cyfry groszy.
        if not re.fullmatch(r"[0-9]{1,7}(\.[0-9]{1,2})?", text):
            raise BankError("Niepoprawna kwota.")
        zlote, _, grosze = text.partition(".")  # "12.5" -> "12" i "5"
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
        # Gdy wynik byłby ujemny, __init__ zgłosi wyjątek.
        return Money(self._grosze - other._grosze)

    def __mul__(self, number: int) -> Money:
        return Money(self._grosze * number)

    def __floordiv__(self, number: int) -> Money:
        # Dzielenie bez reszty: ułamki grosza są odrzucane.
        return Money(self._grosze // number)

    def __eq__(self, other: object) -> bool:
        if not isinstance(other, Money):
            return False
        return self._grosze == other._grosze

    def __lt__(self, other: Money) -> bool:
        # Python sam zamienia a > b na b < a, więc __gt__ nie jest potrzebne.
        return self._grosze < other._grosze

    def __le__(self, other: Money) -> bool:
        return self._grosze <= other._grosze

    def __str__(self) -> str:
        return f"{self._grosze // 100}.{self._grosze % 100:02d} zł"
