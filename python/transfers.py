from __future__ import annotations

from abc import ABC, abstractmethod
from dataclasses import dataclass

from accounts import BankAccount
from errors import BankError
from money import Money

INSTANT_TRANSFER_FEE = Money(500)  # 5.00 zł


class Transfer(ABC):
    """Wspólna część wszystkich przelewów.

    Przebieg (charge_sender, potem deliver) jest wspólny; podklasy zmieniają
    tylko nazwę, dodatkową opłatę, opóźnienie i dodatkowe warunki.
    """

    def __init__(self, source: BankAccount, target: BankAccount, amount: Money) -> None:
        if source is target:
            raise BankError("Rachunki muszą być różne.")
        if amount.is_zero():
            raise BankError("Kwota musi być większa od zera.")
        self._source = source
        self._target = target
        self._amount = amount

    @property
    def source(self) -> BankAccount:
        return self._source

    @property
    def target(self) -> BankAccount:
        return self._target

    @property
    def amount(self) -> Money:
        return self._amount

    @property
    @abstractmethod
    def name(self) -> str:
        """Nazwa rodzaju przelewu, widoczna w historii."""

    def extra_fee(self) -> Money:
        """Opłata za rodzaj przelewu, doliczana do opłaty rachunku."""
        return Money(0)

    def delivery_delay(self) -> int:
        """Po ilu dniach odbiorca dostaje pieniądze. 0 = od razu."""
        return 0

    def charge_sender(self, day: int) -> Money:
        """Pobiera od nadawcy kwotę i opłaty. Zwraca łączną opłatę."""
        description = f"{self.name} do: {self._target.number} {self._target.owner.full_name}"
        return self._source.withdraw(day, self._amount, description, self.extra_fee())

    def deliver(self, day: int) -> None:
        """Wpłaca odbiorcy samą kwotę, bez opłat."""
        description = f"{self.name} od: {self._source.number} {self._source.owner.full_name}"
        self._target.deposit(day, self._amount, description)

    def __str__(self) -> str:
        return (
            f"{self.name}: {self._amount} z {self._source.number}"
            f" do {self._target.number} {self._target.owner.full_name}"
        )


class InternalTransfer(Transfer):
    """Między rachunkami tego samego banku, od razu i bez dodatkowej opłaty."""

    def __init__(self, source: BankAccount, target: BankAccount, amount: Money) -> None:
        super().__init__(source, target, amount)
        if source.owner.bank is not target.owner.bank:
            raise BankError("Przelew wewnętrzny działa tylko w jednym banku.")

    @property
    def name(self) -> str:
        return "Przelew wewnętrzny"


class ExternalTransfer(Transfer):
    """Do innego banku; odbiorca dostaje pieniądze następnego dnia."""

    def __init__(self, source: BankAccount, target: BankAccount, amount: Money) -> None:
        super().__init__(source, target, amount)
        if source.owner.bank is target.owner.bank:
            raise BankError("Przelew zewnętrzny działa tylko do innego banku.")

    @property
    def name(self) -> str:
        return "Przelew zewnętrzny"

    def delivery_delay(self) -> int:
        return 1


class InstantTransfer(Transfer):
    """Do dowolnego banku, od razu, za dodatkową opłatą."""

    @property
    def name(self) -> str:
        return "Przelew natychmiastowy"

    def extra_fee(self) -> Money:
        return INSTANT_TRANSFER_FEE


@dataclass(frozen=True)
class PendingDelivery:
    """Przelew, który został pobrany od nadawcy i czeka na dostarczenie."""

    transfer: Transfer
    day: int  # dzień, w którym odbiorca dostanie pieniądze


class CyclicTransfer:
    """Przelew cykliczny: powtarza dowolny przelew co określoną liczbę dni.

    Kompozycja zamiast dziedziczenia: zawiera obiekt Transfer, więc może
    powtarzać każdy rodzaj przelewu.
    """

    def __init__(self, transfer: Transfer, interval_days: int, current_day: int) -> None:
        if interval_days <= 0:
            raise BankError("Liczba dni musi być większa od zera.")
        self._transfer = transfer
        self._interval_days = interval_days
        self._next_day = current_day + interval_days

    @property
    def transfer(self) -> Transfer:
        return self._transfer

    @property
    def next_day(self) -> int:
        return self._next_day

    def is_due(self, day: int) -> bool:
        return day >= self._next_day

    def schedule_next(self) -> None:
        self._next_day += self._interval_days

    def __str__(self) -> str:
        return f"{self._transfer} | co {self._interval_days} dni | następny: dzień {self._next_day}"
