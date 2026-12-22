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
    """Jeden wpis w historii. dataclass sam tworzy __init__; frozen=True: wpisu nie da się zmienić."""

    day: int
    kind: TransactionType
    amount: Money
    description: str

    def __post_init__(self) -> None:
        """Wywołuje się zaraz po __init__ i sprawdza, czy dane są poprawne."""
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
