from __future__ import annotations

from dataclasses import dataclass
from enum import Enum

from errors import BankError
from money import Money


class TransactionType(Enum):
    DEPOSIT = "wpływ"
    WITHDRAWAL = "wydatek"
    FEE = "opłata"


@dataclass(frozen=True)
class Transaction:
    """Jeden wpis w historii. frozen=True: wpisu nie można później zmienić."""

    day: int
    kind: TransactionType
    amount: Money
    description: str

    def __post_init__(self) -> None:
        """Wywoływane przez wygenerowany __init__ po przypisaniu pól: sprawdza poprawność."""
        if self.day < 1:
            raise BankError("Dzień musi być liczbą od 1.")
        if self.amount.is_zero():
            raise BankError("Transakcja musi mieć kwotę większą od zera.")

    @property
    def is_income(self) -> bool:
        return self.kind is TransactionType.DEPOSIT

    def __str__(self) -> str:
        sign = "+" if self.is_income else "-"
        return f"Dzień {self.day} | {self.kind.value} | {sign}{self.amount} | {self.description}"
