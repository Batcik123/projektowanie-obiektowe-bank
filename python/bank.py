from __future__ import annotations

from accounts import BankAccount
from customer import Customer
from repository import Repository


class Bank:
    """Jeden bank i jego klienci."""

    def __init__(self, name: str) -> None:
        self._name = name
        self._customers = Repository[Customer]()

    @property
    def name(self) -> str:
        return self._name

    def add_customer(self, customer: Customer) -> None:
        self._customers.add(customer)

    def get_accounts(self) -> list[BankAccount]:
        """Zwraca rachunki wszystkich klientów tego banku."""
        accounts = []
        for customer in self._customers:
            accounts.extend(customer.accounts)
        return accounts
