from __future__ import annotations

from types import TracebackType

from accounts import BankAccount
from bank import Bank
from customer import Customer
from errors import BankError
from instrument import Instrument
from money import Money
from repository import Repository
from transfers import (
    CyclicTransfer,
    ExternalTransfer,
    InternalTransfer,
    PendingDelivery,
    Transfer,
)

MAX_CUSTOMERS = 9999
DAYS_IN_MONTH = 30


class BankSystem:
    """Łączy wszystkie banki: nadaje numery klientów, wykonuje przelewy i liczy czas."""

    def __init__(self) -> None:
        self._banks = Repository[Bank]()
        self._customers = Repository[Customer]()
        self._instruments = Repository[Instrument]()
        self._instrument_symbols: set[str] = set()  # zbiór: każdy symbol tylko raz
        self._pending: list[PendingDelivery] = []
        self._cyclic_transfers = Repository[CyclicTransfer]()
        self._day = 1
        self._closed = False

    # --- Cykl życia ---
    # Dzięki __enter__ i __exit__ system można używać w bloku "with".

    def __enter__(self) -> BankSystem:
        return self

    def __exit__(
        self,
        exc_type: type[BaseException] | None,
        exc_value: BaseException | None,
        traceback: TracebackType | None,
    ) -> bool:
        # Wywoływane zawsze na końcu bloku "with", także po błędzie.
        self.close()
        return False  # błąd (jeśli był) idzie dalej

    def close(self) -> None:
        """Dostarcza przelewy, które są jeszcze w drodze. Drugie wywołanie nic nie robi."""
        if self._closed:
            return
        for delivery in self._pending:
            delivery.transfer.deliver(self._day)
        self._pending = []
        self._closed = True

    def __del__(self) -> None:
        # Zabezpieczenie, gdyby ktoś nie użył "with" ani close().
        # Python nie obiecuje, kiedy __del__ się wykona, więc to tylko zapas.
        self.close()

    def _ensure_open(self) -> None:
        if self._closed:
            raise BankError("System bankowy jest zamknięty.")

    @property
    def day(self) -> int:
        return self._day

    # --- Banki i klienci ---

    def add_bank(self, name: str) -> Bank:
        self._ensure_open()
        bank = Bank(name)
        self._banks.add(bank)
        return bank

    def get_banks(self) -> list[Bank]:
        return self._banks.get_all()

    def add_customer(self, first_name: str, last_name: str, bank: Bank) -> Customer:
        self._ensure_open()
        if first_name == "" or last_name == "":
            raise BankError("Imię i nazwisko nie mogą być puste.")
        if len(self._customers) == MAX_CUSTOMERS:
            raise BankError("Nie można dodać więcej klientów.")
        customer = Customer(len(self._customers) + 1, first_name, last_name, bank)
        self._customers.add(customer)
        bank.add_customer(customer)
        return customer

    def get_customers(self) -> list[Customer]:
        return self._customers.get_all()

    # Przeciążanie metod: Python nie ma kilku metod o tej samej nazwie,
    # więc jedna metoda sprawdza typ argumentu (isinstance).

    def get_customer(self, key: int | str) -> Customer:
        """Szuka klienta po numerze: liczbie (2) albo tekście wpisanym przez użytkownika ("0002")."""
        if isinstance(key, str):
            try:
                key = int(key)
            except ValueError:
                # Zamieniamy błąd Pythona na nasz wyjątek z czytelnym komunikatem.
                raise BankError("Numer klienta musi być liczbą.")
        found = self._customers.find(lambda customer: customer.id == key)
        if not found:
            raise BankError("Nie ma takiego klienta.")
        return found[0]

    def get_accounts(self, owner: Bank | Customer) -> list[BankAccount]:
        """Rachunki banku albo klienta."""
        if isinstance(owner, Bank):
            return owner.get_accounts()
        elif isinstance(owner, Customer):
            return owner.accounts
        else:
            raise TypeError("Rachunki można pobrać tylko dla banku albo klienta.")

    def get_all_accounts(self) -> list[BankAccount]:
        accounts = []
        for bank in self._banks:
            accounts.extend(self.get_accounts(bank))
        return accounts

    # --- Instrumenty finansowe ---

    def add_instrument(self, instrument: Instrument) -> None:
        self._ensure_open()
        if instrument.symbol in self._instrument_symbols:
            raise BankError(f"Instrument {instrument.symbol} już istnieje.")
        self._instrument_symbols.add(instrument.symbol)
        self._instruments.add(instrument)

    def get_instruments(self) -> list[Instrument]:
        return self._instruments.get_all()

    # --- Listy odbiorców ---

    def get_internal_targets(self, source: BankAccount) -> list[BankAccount]:
        """Rachunki z tego samego banku, bez rachunku nadawcy."""
        return [a for a in self.get_accounts(source.owner.bank) if a is not source]

    def get_external_targets(self, source: BankAccount) -> list[BankAccount]:
        """Rachunki z innych banków niż bank nadawcy."""
        return [a for a in self.get_all_accounts() if a.owner.bank is not source.owner.bank]

    def get_all_targets(self, source: BankAccount) -> list[BankAccount]:
        """Rachunki ze wszystkich banków, bez rachunku nadawcy."""
        return [a for a in self.get_all_accounts() if a is not source]

    # --- Przelewy ---

    def execute_transfer(self, transfer: Transfer) -> Money:
        """Wykonuje dowolny przelew i zwraca pobraną opłatę.

        Polimorfizm: nie sprawdzamy rodzaju przelewu, opłatę i opóźnienie podaje sam obiekt.
        """
        self._ensure_open()
        fee = transfer.charge_sender(self._day)
        delay = transfer.delivery_delay()
        if delay == 0:
            transfer.deliver(self._day)
        else:
            self._pending.append(PendingDelivery(transfer, self._day + delay))
        return fee

    # --- Przelewy cykliczne ---

    def add_cyclic_transfer(
        self, source: BankAccount, target: BankAccount, amount: Money, interval_days: int
    ) -> CyclicTransfer:
        """Przelew powtarzany co interval_days dni (pierwszy raz za interval_days dni).

        W tym samym banku jest to przelew wewnętrzny, do innego banku zewnętrzny.
        """
        self._ensure_open()
        if source.owner.bank is target.owner.bank:
            transfer: Transfer = InternalTransfer(source, target, amount)
        else:
            transfer = ExternalTransfer(source, target, amount)
        cyclic = CyclicTransfer(transfer, interval_days, self._day)
        self._cyclic_transfers.add(cyclic)
        return cyclic

    def get_cyclic_transfers(self, customer: Customer) -> list[CyclicTransfer]:
        """Przelewy cykliczne wysyłane z rachunków tego klienta."""
        return self._cyclic_transfers.find(lambda c: c.transfer.source.owner is customer)

    def cancel_cyclic_transfer(self, cyclic: CyclicTransfer) -> None:
        self._cyclic_transfers.remove(cyclic)

    def _run_cyclic_transfer(self, cyclic: CyclicTransfer) -> str:
        """Wykonuje jeden przelew cykliczny i zwraca komunikat o wyniku."""
        # Najpierw nowy termin, żeby po nieudanym przelewie czekać do następnego.
        cyclic.schedule_next()
        prefix = f"Dzień {self._day}: przelew cykliczny {cyclic.transfer}"
        try:
            self.execute_transfer(cyclic.transfer)
            return f"{prefix} - wykonano."
        except BankError as error:
            # Błąd (np. brak środków) nie zatrzymuje programu, przelew jest tylko pomijany.
            return f"{prefix} - pominięto: {error}"

    # --- Czas ---

    def next_day(self) -> list[str]:
        """Zaczyna nowy dzień i zwraca komunikaty o przelewach cyklicznych."""
        self._ensure_open()
        self._day += 1
        self._deliver_pending()
        messages = [self._run_cyclic_transfer(c) for c in self._cyclic_transfers if c.is_due(self._day)]
        if self._day % DAYS_IN_MONTH == 0:
            for account in self.get_all_accounts():
                account.end_of_month(self._day)
        return messages

    def _deliver_pending(self) -> None:
        """Dostarcza przelewy, których termin właśnie nadszedł."""
        waiting = []
        for delivery in self._pending:
            if delivery.day <= self._day:
                delivery.transfer.deliver(self._day)
            else:
                waiting.append(delivery)
        self._pending = waiting
