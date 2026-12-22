from __future__ import annotations

from abc import ABC, abstractmethod

from money import Money


class FeePolicy(ABC):
    """Strategia opłat za wypłatę lub przelew. Każda podklasa przesłania calculate_fee."""

    @abstractmethod
    def calculate_fee(self, amount: Money) -> Money:
        pass


class NoFee(FeePolicy):
    def calculate_fee(self, amount: Money) -> Money:
        return Money(0)

    def __str__(self) -> str:
        return "brak"


class FixedFee(FeePolicy):
    """Stała opłata, niezależna od kwoty."""

    def __init__(self, fee: Money) -> None:
        self._fee = fee

    def calculate_fee(self, amount: Money) -> Money:
        return self._fee

    def __str__(self) -> str:
        return f"stała {self._fee}"


class PercentFee(FeePolicy):
    """Prowizja: procent od kwoty, ułamki grosza są odrzucane."""

    def __init__(self, percent: int) -> None:
        self._percent = percent

    def calculate_fee(self, amount: Money) -> Money:
        return amount * self._percent // 100

    def __str__(self) -> str:
        return f"{self._percent}% kwoty"
