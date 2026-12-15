from __future__ import annotations

from errors import BankError
from money import Money


class Instrument:
    """Instrument finansowy, np. akcje. Cenę może zmienić administrator."""

    def __init__(self, symbol: str, name: str, price: Money) -> None:
        self._symbol = symbol
        self._name = name
        self.price = price  # przez setter, więc cena jest sprawdzana także tutaj

    @property
    def symbol(self) -> str:
        return self._symbol

    @property
    def price(self) -> Money:
        return self._price

    @price.setter
    def price(self, new_price: Money) -> None:
        # Money nie może być ujemne, więc wystarczy odrzucić zero.
        if new_price.is_zero():
            raise BankError("Cena musi być większa od zera.")
        self._price = new_price

    def __str__(self) -> str:
        return f"{self._symbol} | {self._name} | cena: {self._price}"
