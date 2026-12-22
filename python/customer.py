from __future__ import annotations

from typing import TYPE_CHECKING

from accounts import (
    BankAccount,
    BusinessAccount,
    InvestmentAccount,
    PersonalAccount,
    SavingsAccount,
)
from fees import FeePolicy

if TYPE_CHECKING:
    # Bank jest tu tylko do podpowiedzi typów, bo bank.py sam importuje ten plik.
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
        self.open_personal_account()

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
        # Zwracamy kopię listy, żeby nikt z zewnątrz jej nie zmienił.
        return list(self._accounts)

    def open_personal_account(self) -> PersonalAccount:
        account = PersonalAccount(self._create_account_number(), self)
        self._accounts.append(account)
        return account

    def open_savings_account(self) -> SavingsAccount:
        account = SavingsAccount(self._create_account_number(), self)
        self._accounts.append(account)
        return account

    def open_business_account(self, fee_policy: FeePolicy) -> BusinessAccount:
        account = BusinessAccount(self._create_account_number(), self, fee_policy)
        self._accounts.append(account)
        return account

    def open_investment_account(self) -> InvestmentAccount:
        account = InvestmentAccount(self._create_account_number(), self)
        self._accounts.append(account)
        return account

    def _create_account_number(self) -> str:
        # Numer klienta i kolejny numer rachunku, np. 0001-2.
        return f"{self._id:04d}-{len(self._accounts) + 1}"

    def __str__(self) -> str:
        return f"{self._id:04d} | {self.full_name} | {self._bank.name}"
