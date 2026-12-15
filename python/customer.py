from __future__ import annotations

from typing import TYPE_CHECKING

from accounts import BankAccount, PersonalAccount

if TYPE_CHECKING:
    from bank import Bank


class Customer:
    """Klient: numer, dane, bank i lista rachunków."""

    def __init__(self, customer_id: int, first_name: str, last_name: str, bank: Bank) -> None:
        self._id = customer_id
        self._first_name = first_name
        self._last_name = last_name
        self._bank = bank
        self._accounts: list[BankAccount] = []
        # Każdy nowy klient od razu dostaje rachunek osobisty.
        self.open_account(PersonalAccount)

    @property
    def id(self) -> int:
        return self._id

    @property
    def full_name(self) -> str:
        return f"{self._first_name} {self._last_name}"

    @property
    def bank(self) -> Bank:
        return self._bank

    @property
    def accounts(self) -> list[BankAccount]:
        # Kopia listy, żeby nikt z zewnątrz nie zmienił listy rachunków.
        return list(self._accounts)

    def open_account(self, account_class: type[BankAccount], *args: object) -> BankAccount:
        """Tworzy rachunek podanej klasy. Dodatkowe argumenty trafiają do konstruktora,
        np. open_account(BusinessAccount, FixedFee(Money(200)))."""
        account = account_class(self._create_account_number(), self, *args)
        self._accounts.append(account)
        return account

    def _create_account_number(self) -> str:
        # Numer klienta i kolejny numer rachunku, np. 0001-2.
        return f"{self._id:04d}-{len(self._accounts) + 1}"

    def __str__(self) -> str:
        return f"{self._id:04d} | {self.full_name} | {self._bank.name}"
