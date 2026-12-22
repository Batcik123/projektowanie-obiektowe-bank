from __future__ import annotations

from abc import ABC, abstractmethod
from typing import TYPE_CHECKING, Callable

from errors import BankError, InsufficientFundsError
from fees import FeePolicy, NoFee
from instrument import Instrument
from money import Money
from repository import Repository
from transaction import Transaction, TransactionType

if TYPE_CHECKING:
    # Customer jest tu tylko do podpowiedzi typów, bo customer.py sam importuje ten plik.
    from customer import Customer

YEARLY_INTEREST_PERCENT = 5
MONTHS_IN_YEAR = 12


class BankAccount(ABC):
    """Klasa abstrakcyjna: wspólna część wszystkich rachunków. Nie da się utworzyć jej obiektu."""

    def __init__(self, number: str, owner: Customer, fee_policy: FeePolicy) -> None:
        self._number = number
        self._owner = owner
        self._fee_policy = fee_policy  # kompozycja: rachunek "ma" strategię opłat
        # Hermetyzacja: saldo jest prywatne (dwa podkreślenia), zmieniają je tylko deposit i withdraw.
        self.__balance = Money(0)
        self._history = Repository[Transaction]()

    @property
    def number(self) -> str:
        return self._number

    @property
    def owner(self) -> Customer:
        return self._owner

    @property
    def balance(self) -> Money:
        # Saldo można odczytać, ale nie można go przypisać z zewnątrz (brak settera).
        return self.__balance

    @property
    def history(self) -> list[Transaction]:
        return self._history.get_all()

    @property
    @abstractmethod
    def type_name(self) -> str:
        """Nazwa rodzaju rachunku. Każda podklasa musi ją podać."""

    def calculate_fee(self, amount: Money) -> Money:
        """Opłata rachunku za wypłatę lub przelew. Liczy ją strategia opłat."""
        return self._fee_policy.calculate_fee(amount)

    def deposit(self, day: int, amount: Money, description: str = "Wpłata") -> None:
        if amount.is_zero():
            raise BankError("Kwota musi być większa od zera.")
        self.__balance = self.__balance + amount
        self._history.add(Transaction(day, TransactionType.DEPOSIT, amount, description))

    def withdraw(
        self,
        day: int,
        amount: Money,
        description: str = "Wypłata",
        extra_fee: Money = Money(0),
    ) -> Money:
        """Pobiera kwotę, opłatę rachunku i dodatkową opłatę. Zwraca łączną opłatę.

        Najpierw sprawdzamy, potem zmieniamy saldo, więc po wyjątku saldo się nie zmienia.
        """
        if amount.is_zero():
            raise BankError("Kwota musi być większa od zera.")
        fee = self.calculate_fee(amount) + extra_fee
        total = amount + fee
        if self.__balance < total:
            raise InsufficientFundsError(
                f"Brak środków. Potrzeba {total}, dostępne {self.__balance}."
            )
        self.__balance = self.__balance - total
        self._history.add(Transaction(day, TransactionType.WITHDRAWAL, amount, description))
        if not fee.is_zero():
            self._history.add(Transaction(day, TransactionType.FEE, fee, "Opłata"))
        return fee

    def end_of_month(self, day: int) -> None:
        """Operacje na koniec miesiąca. Tutaj nic; rachunek oszczędnościowy przesłania tę metodę."""

    def find_transactions(self, condition: Callable[[Transaction], bool]) -> list[Transaction]:
        """Zwraca wpisy z historii, które spełniają warunek (lambdę)."""
        return self._history.find(condition)

    def get_history_by_amount(self) -> list[Transaction]:
        """Historia od największej kwoty. sorted porównuje kwoty przez < (Money.__lt__)."""
        return sorted(self._history, key=lambda t: t.amount, reverse=True)

    def get_contact_info(self) -> str:
        """Dane dla osoby, która robi przelew. Bez salda, bo to cudzy rachunek."""
        return (
            f"{self._number} | {self._owner.full_name} | {self._owner.bank.name}"
            f" | {self.type_name}"
        )

    def __str__(self) -> str:
        return f"{self._number} | {self.type_name} | saldo: {self.__balance}"


class PersonalAccount(BankAccount):
    def __init__(self, number: str, owner: Customer) -> None:
        # Dziedziczenie: super() wywołuje konstruktor klasy BankAccount.
        super().__init__(number, owner, NoFee())

    @property
    def type_name(self) -> str:
        return "Rachunek osobisty"


class SavingsAccount(BankAccount):
    def __init__(self, number: str, owner: Customer) -> None:
        super().__init__(number, owner, NoFee())

    @property
    def type_name(self) -> str:
        return "Rachunek oszczędnościowy"

    def end_of_month(self, day: int) -> None:
        """Kapitalizacja: dopisuje odsetki za miesiąc, czyli 1/12 z 5% salda."""
        interest = self.balance * YEARLY_INTEREST_PERCENT // (100 * MONTHS_IN_YEAR)
        if not interest.is_zero():
            self.deposit(day, interest, "Odsetki")


class BusinessAccount(BankAccount):
    """Opłata (fee_policy) jest wybierana przy otwieraniu rachunku."""

    @property
    def type_name(self) -> str:
        return "Rachunek firmowy"

    def __str__(self) -> str:
        return f"{super().__str__()} | opłata: {self._fee_policy}"


class InvestmentAccount(BankAccount):
    """Rachunek z portfelem, czyli liczbą posiadanych sztuk każdego instrumentu."""

    def __init__(self, number: str, owner: Customer) -> None:
        super().__init__(number, owner, NoFee())
        self._portfolio: dict[Instrument, int] = {}

    @property
    def type_name(self) -> str:
        return "Rachunek inwestycyjny"

    def get_quantity(self, instrument: Instrument) -> int:
        """Zwraca liczbę posiadanych sztuk, 0 gdy instrumentu nie ma w portfelu."""
        return self._portfolio.get(instrument, 0)

    def buy(self, day: int, instrument: Instrument, quantity: int) -> None:
        cost = instrument.price * quantity
        # Gdy brakuje środków, withdraw zgłasza wyjątek i portfel się nie zmienia.
        self.withdraw(day, cost, f"Zakup {instrument.symbol} x {quantity}")
        self._portfolio[instrument] = self.get_quantity(instrument) + quantity

    def sell(self, day: int, instrument: Instrument, quantity: int) -> None:
        owned = self.get_quantity(instrument)
        if owned < quantity:
            raise BankError(f"Za mało sztuk w portfelu. Posiadane: {owned}.")
        self.deposit(day, instrument.price * quantity, f"Sprzedaż {instrument.symbol} x {quantity}")
        if owned == quantity:
            del self._portfolio[instrument]
        else:
            self._portfolio[instrument] = owned - quantity

    def get_portfolio_value(self) -> Money:
        """Liczy wartość portfela po aktualnych cenach."""
        value = Money(0)
        for instrument, quantity in self._portfolio.items():
            value = value + instrument.price * quantity
        return value

    def __str__(self) -> str:
        items = " ".join(f"{i.symbol} x {q}" for i, q in self._portfolio.items()) or "pusty"
        value = self.get_portfolio_value()
        return (
            f"{super().__str__()} | portfel: {items} | wartość portfela: {value}"
            f" | razem: {self.balance + value}"
        )
