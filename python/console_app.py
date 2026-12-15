from __future__ import annotations

from contextlib import contextmanager
from typing import Callable, Iterator, TypeVar

from accounts import (
    BankAccount,
    BusinessAccount,
    InvestmentAccount,
    PersonalAccount,
    SavingsAccount,
)
from bank_system import BankSystem
from customer import Customer
from errors import BankError
from fees import FeePolicy, FixedFee, PercentFee
from money import Money
from transfers import (
    INSTANT_TRANSFER_FEE,
    ExternalTransfer,
    InstantTransfer,
    InternalTransfer,
    Transfer,
)

T = TypeVar("T")
MenuOptions = list[tuple[str, Callable[[], None]]]
BUSINESS_FEE_POLICIES: list[FeePolicy] = [FixedFee(Money(200)), PercentFee(1)]


class ConsoleApp:
    """Menu tekstowe: ekran startowy, panel administratora i panel klienta."""

    def __init__(self, system: BankSystem) -> None:
        self._system = system
        self._customer: Customer | None = None  # zalogowany klient

    def _run_menu(self, print_header: Callable[[], None], options: MenuOptions, exit_label: str) -> None:
        """Wyświetla menu, aż użytkownik wybierze 0.

        options to lista par: (nazwa opcji, metoda do wywołania).
        """
        choice = ""
        while choice != "0":
            print()
            print_header()
            for number, (label, action) in enumerate(options, start=1):
                print(f"{number}. {label}")
            print(f"0. {exit_label}")
            choice = self._read_text("Wybór: ")
            try:
                if choice != "0":
                    label, action = self._get_by_number(options, choice)
                    action()
            except BankError as error:
                print(f"Błąd: {error}")

    # --- Ekran startowy ---

    def run(self) -> None:
        options = [
            ("Zaloguj się (wybierz klienta)", self._log_in),
            ("Zostań nowym klientem", self._register),
            ("Przesuń czas", self._move_time),
            ("Panel administratora", self._run_admin_panel),
        ]
        self._run_menu(self._print_start_header, options, "Zamknij program")

    def _print_start_header(self) -> None:
        print(f"=== WITAMY | dzień {self._system.day} ===")

    def _log_in(self) -> None:
        for customer in self._system.get_customers():
            print(customer)
        # get_customer jest przeciążone: tu wywołujemy wersję dla tekstu (str).
        customer = self._system.get_customer(self._read_text("Numer klienta (np. 0001): "))
        with self._logged_in(customer):
            self._run_customer_panel()

    def _register(self) -> None:
        first_name = self._read_text("Imię: ")
        last_name = self._read_text("Nazwisko: ")
        print("Wybierz bank:")
        bank = self._choose(self._system.get_banks(), lambda bank: bank.name)
        customer = self._system.add_customer(first_name, last_name, bank)
        print("Konto klienta utworzone. Masz już rachunek osobisty.")
        with self._logged_in(customer):
            self._run_customer_panel()

    @contextmanager
    def _logged_in(self, customer: Customer) -> Iterator[Customer]:
        """Sesja klienta. Kod przed yield to logowanie, po yield wylogowanie.

        finally gwarantuje wylogowanie także wtedy, gdy panel przerwie wyjątek
        (np. Ctrl+C), więc dane klienta nie zostaną "zalogowane" po błędzie.
        """
        self._customer = customer
        try:
            yield customer
        finally:
            self._customer = None
            print(f"Wylogowano: {customer.full_name}")

    def _move_time(self) -> None:
        days = self._read_number("O ile dni", 365)
        for _ in range(days):
            for message in self._system.next_day():
                print(message)

    # --- Panel administratora ---

    def _run_admin_panel(self) -> None:
        options = [("Zmień cenę instrumentu", self._change_price)]
        self._run_menu(self._print_admin_header, options, "Wyloguj się")

    def _print_admin_header(self) -> None:
        print("=== ADMINISTRATOR ===")
        self._print_list(self._system.get_instruments())

    def _change_price(self) -> None:
        print("Cenę którego instrumentu zmienić?")
        instrument = self._choose(self._system.get_instruments(), str)
        instrument.price = Money.parse(self._read_text("Nowa cena: "))
        print(f"Zmieniono: {instrument}")

    # --- Panel klienta ---

    def _run_customer_panel(self) -> None:
        options = [
            ("Otwórz kolejny rachunek", self._open_account),
            ("Wpłata", self._deposit),
            ("Wypłata", self._withdraw),
            ("Przelewy", self._run_transfers_menu),
            ("Historia rachunku", self._show_history),
            ("Inwestycje", self._run_investments_menu),
        ]
        self._run_menu(self._print_customer_header, options, "Wyloguj się")

    def _print_customer_header(self) -> None:
        print(f"=== {self._customer} ===")
        self._print_list(self._customer.accounts)
        print()

    def _open_account(self) -> None:
        print("1. Osobisty")
        print("2. Oszczędnościowy (5% rocznie)")
        print("3. Firmowy")
        choice = self._read_text("Rodzaj rachunku: ")
        if choice == "1":
            account = self._customer.open_account(PersonalAccount)
        elif choice == "2":
            account = self._customer.open_account(SavingsAccount)
        elif choice == "3":
            account = self._customer.open_account(BusinessAccount, self._choose_fee_policy())
        else:
            raise BankError("Nie ma takiego rodzaju rachunku.")
        print(f"Otwarto: {account}")

    def _choose_fee_policy(self) -> FeePolicy:
        print("Opłata za każdą wypłatę i przelew:")
        return self._choose(BUSINESS_FEE_POLICIES, str)

    def _deposit(self) -> None:
        account = self._choose_my_account("Na który rachunek?")
        amount = self._read_money()
        account.deposit(self._system.day, amount)
        print(f"Wpłacono {amount}.")

    def _withdraw(self) -> None:
        account = self._choose_my_account("Z którego rachunku?")
        amount = self._read_money()
        fee = account.withdraw(self._system.day, amount)
        print(f"Wypłacono {amount}.")
        self._print_fee(fee)

    def _show_history(self) -> None:
        account = self._choose_my_account("Historia którego rachunku?")
        print("1. Wszystko")
        print("2. Tylko wpływy")
        print("3. Tylko wydatki")
        print("4. Od największej kwoty")
        choice = self._read_text("Widok: ")
        if choice == "1":
            self._print_list(account.history)
        elif choice == "2":
            self._print_list(account.find_transactions(lambda t: t.is_income))
        elif choice == "3":
            self._print_list(account.find_transactions(lambda t: not t.is_income))
        elif choice == "4":
            self._print_list(account.get_history_by_amount())
        else:
            raise BankError("Nie ma takiego widoku.")

    # --- Przelewy ---

    def _run_transfers_menu(self) -> None:
        options = [
            ("Wewnętrzny (w moim banku, od razu)", self._internal_transfer),
            ("Zewnętrzny (inne banki, następnego dnia)", self._external_transfer),
            (f"Natychmiastowy (wszystkie banki, od razu, opłata {INSTANT_TRANSFER_FEE})", self._instant_transfer),
            ("Ustaw przelew cykliczny", self._add_cyclic_transfer),
            ("Moje przelewy cykliczne", self._show_cyclic_transfers),
            ("Anuluj przelew cykliczny", self._cancel_cyclic_transfer),
        ]
        self._run_menu(self._print_transfers_header, options, "Wróć")

    def _print_transfers_header(self) -> None:
        print("=== PRZELEWY ===")

    def _internal_transfer(self) -> None:
        self._make_transfer(InternalTransfer, self._system.get_internal_targets)

    def _external_transfer(self) -> None:
        self._make_transfer(ExternalTransfer, self._system.get_external_targets)

    def _instant_transfer(self) -> None:
        self._make_transfer(InstantTransfer, self._system.get_all_targets)

    def _make_transfer(
        self,
        transfer_class: type[Transfer],
        get_targets: Callable[[BankAccount], list[BankAccount]],
    ) -> None:
        """Wspólny przebieg każdego przelewu. Klasa przelewu jest przekazana jako argument."""
        source = self._choose_my_account("Z którego rachunku?")
        target = self._choose_target(get_targets(source))
        amount = self._read_money()
        transfer = transfer_class(source, target, amount)
        fee = self._system.execute_transfer(transfer)
        print(f"Wysłano {amount} do: {target.get_contact_info()}")
        print(f"Twój rachunek: {source}")
        self._print_fee(fee)
        if transfer.delivery_delay() > 0:
            print(f"Odbiorca dostanie pieniądze za {transfer.delivery_delay()} dni.")

    def _add_cyclic_transfer(self) -> None:
        source = self._choose_my_account("Z którego rachunku?")
        target = self._choose_target(self._system.get_all_targets(source))
        amount = self._read_money()
        interval_days = self._read_number("Co ile dni", 365)
        cyclic = self._system.add_cyclic_transfer(source, target, amount, interval_days)
        print(f"Ustawiono: {cyclic}")

    def _show_cyclic_transfers(self) -> None:
        self._print_list(self._system.get_cyclic_transfers(self._customer))

    def _cancel_cyclic_transfer(self) -> None:
        print("Który przelew anulować?")
        transfers = self._system.get_cyclic_transfers(self._customer)
        transfer = self._choose(transfers, str)
        self._system.cancel_cyclic_transfer(transfer)
        print(f"Anulowano: {transfer}")

    # --- Inwestycje ---

    def _run_investments_menu(self) -> None:
        options = [
            ("Kup instrument", self._buy_instrument),
            ("Sprzedaj instrument", self._sell_instrument),
            ("Otwórz rachunek inwestycyjny", self._open_investment_account),
        ]
        self._run_menu(self._print_investments_header, options, "Wróć")

    def _print_investments_header(self) -> None:
        print("=== INWESTYCJE ===")
        print("Moje rachunki inwestycyjne:")
        self._print_list(self._get_investment_accounts())
        print("Aktualne ceny:")
        self._print_list(self._system.get_instruments())
        print()

    def _open_investment_account(self) -> None:
        account = self._customer.open_account(InvestmentAccount)
        print(f"Otwarto: {account}")

    def _buy_instrument(self) -> None:
        account = self._choose_investment_account()
        print("Co kupić?")
        instrument = self._choose(self._system.get_instruments(), str)
        quantity = self._read_number("Liczba sztuk", 10000)
        account.buy(self._system.day, instrument, quantity)
        print(f"Kupiono {instrument.symbol} x {quantity}.")

    def _sell_instrument(self) -> None:
        account = self._choose_investment_account()
        owned = [i for i in self._system.get_instruments() if account.get_quantity(i) > 0]
        if not owned:
            raise BankError("Portfel jest pusty.")
        print("Co sprzedać?")
        instrument = self._choose(owned, lambda i: f"{i} | posiadane: {account.get_quantity(i)}")
        quantity = self._read_number("Liczba sztuk", 10000)
        account.sell(self._system.day, instrument, quantity)
        print(f"Sprzedano {instrument.symbol} x {quantity}.")

    def _get_investment_accounts(self) -> list[InvestmentAccount]:
        return [a for a in self._customer.accounts if isinstance(a, InvestmentAccount)]

    def _choose_investment_account(self) -> InvestmentAccount:
        accounts = self._get_investment_accounts()
        if not accounts:
            raise BankError("Najpierw otwórz rachunek inwestycyjny.")
        print("Który rachunek inwestycyjny?")
        return self._choose(accounts, str)

    # --- Pobieranie danych ---

    def _read_text(self, prompt: str) -> str:
        return input(prompt).strip()

    def _read_money(self) -> Money:
        return Money.parse(self._read_text("Kwota: "))

    def _read_number(self, prompt: str, maximum: int) -> int:
        """Pobiera liczbę całkowitą od 1 do maximum."""
        text = self._read_text(f"{prompt} (1-{maximum}): ")
        try:
            number = int(text)
        except ValueError as error:
            # "from error": nowy wyjątek pamięta pierwotną przyczynę (__cause__).
            raise BankError(f"Podaj liczbę od 1 do {maximum}.") from error
        if not 1 <= number <= maximum:
            raise BankError(f"Podaj liczbę od 1 do {maximum}.")
        return number

    def _get_by_number(self, items: list[T], text: str) -> T:
        """Zwraca element listy o podanym numerze. Numery zaczynają się od 1."""
        if not text.isdecimal() or not 1 <= int(text) <= len(items):
            raise BankError("Nie ma takiego numeru na liście.")
        return items[int(text) - 1]

    def _choose(self, items: list[T], describe: Callable[[T], str]) -> T:
        """Wypisuje ponumerowaną listę i zwraca wybrany element."""
        if not items:
            raise BankError("Lista jest pusta.")
        for number, item in enumerate(items, start=1):
            print(f"  {number}. {describe(item)}")
        return self._get_by_number(items, self._read_text("Numer z listy: "))

    def _choose_my_account(self, question: str) -> BankAccount:
        print(question)
        return self._choose(self._customer.accounts, str)

    def _choose_target(self, targets: list[BankAccount]) -> BankAccount:
        print("Do kogo?")
        return self._choose(targets, lambda account: account.get_contact_info())

    # --- Wypisywanie ---

    def _print_list(self, items: list[object]) -> None:
        if not items:
            print("Brak.")
        for item in items:
            print(item)

    def _print_fee(self, fee: Money) -> None:
        if not fee.is_zero():
            print(f"Pobrano opłatę: {fee}")
