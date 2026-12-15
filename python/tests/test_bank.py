"""Testy logiki biznesowej. Uruchomienie z folderu python:

    python -m unittest discover -s tests -v

Te same scenariusze posłużą do sprawdzenia wersji w Javie i C++.
"""

import io
import os
import sys
import unittest
from contextlib import redirect_stdout

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from accounts import BusinessAccount, InvestmentAccount, SavingsAccount  # noqa: E402
from bank_system import BankSystem  # noqa: E402
from console_app import ConsoleApp  # noqa: E402
from errors import BankError, InsufficientFundsError  # noqa: E402
from fees import FixedFee, PercentFee  # noqa: E402
from instrument import Instrument  # noqa: E402
from money import Money  # noqa: E402
from transaction import Transaction, TransactionType  # noqa: E402
from transfers import ExternalTransfer, InstantTransfer, InternalTransfer  # noqa: E402


def zl(amount: str) -> Money:
    return Money.parse(amount)


class MoneyTest(unittest.TestCase):
    def test_parse(self):
        self.assertEqual(zl("12.5"), Money(1250))
        self.assertEqual(zl("12,05"), Money(1205))
        self.assertEqual(zl("7"), Money(700))
        for bad in ["", "-1", "1.234", "abc", "1e3"]:
            with self.assertRaises(BankError):
                zl(bad)

    def test_operators(self):
        self.assertEqual(zl("1.50") + zl("2.25"), zl("3.75"))
        self.assertEqual(zl("5") - zl("2"), zl("3"))
        self.assertEqual(zl("2.50") * 3, zl("7.50"))
        self.assertEqual(zl("0.99") // 2, Money(49))
        self.assertTrue(zl("1") < zl("2") <= zl("2") and zl("3") > zl("2"))
        self.assertEqual(str(Money(1205)), "12.05 zł")

    def test_never_negative(self):
        with self.assertRaises(BankError):
            Money(-1)
        with self.assertRaises(BankError):
            zl("1") - zl("2")

    def test_transaction_validated_in_post_init(self):
        with self.assertRaises(BankError):
            Transaction(0, TransactionType.DEPOSIT, Money(100), "zły dzień")
        with self.assertRaises(BankError):
            Transaction(1, TransactionType.DEPOSIT, Money(0), "zero")

    def test_only_whole_grosze(self):
        for bad in [0.5, "100", True, None]:
            with self.assertRaises(TypeError):
                Money(bad)
        with self.assertRaises(TypeError):
            Money(100) * 1.5

    def test_immutable(self):
        money = Money(100)
        with self.assertRaises(AttributeError):
            money._grosze = 5
        with self.assertRaises(AttributeError):
            money.other = 1
        self.assertEqual(money, Money(100))

    def test_hashable(self):
        self.assertEqual(len({Money(100), Money(100), Money(200)}), 2)


class BaseTest(unittest.TestCase):
    def setUp(self):
        self.system = BankSystem()
        self.north = self.system.add_bank("Północny")
        self.south = self.system.add_bank("Południowy")
        self.jan = self.system.add_customer("Jan", "Kowalski", self.north)
        self.anna = self.system.add_customer("Anna", "Nowak", self.north)
        self.piotr = self.system.add_customer("Piotr", "Zieliński", self.south)
        self.jan_acc = self.jan.accounts[0]
        self.anna_acc = self.anna.accounts[0]
        self.piotr_acc = self.piotr.accounts[0]
        self.jan_acc.deposit(1, zl("1000"))

    def tearDown(self):
        self.system.close()


class AccountTest(BaseTest):
    def test_new_customer_has_personal_account(self):
        self.assertEqual(self.anna.accounts[0].type_name, "Rachunek osobisty")
        self.assertEqual(self.anna.accounts[0].number, "0002-1")

    def test_withdraw_without_fee(self):
        fee = self.jan_acc.withdraw(1, zl("100"))
        self.assertEqual(fee, Money(0))
        self.assertEqual(self.jan_acc.balance, zl("900"))

    def test_insufficient_funds_leaves_balance(self):
        with self.assertRaises(InsufficientFundsError):
            self.jan_acc.withdraw(1, zl("1000.01"))
        self.assertEqual(self.jan_acc.balance, zl("1000"))
        self.assertEqual(len(self.jan_acc.history), 1)

    def test_zero_amount_rejected(self):
        with self.assertRaises(BankError):
            self.jan_acc.deposit(1, Money(0))

    def test_balance_is_read_only(self):
        with self.assertRaises(AttributeError):
            self.jan_acc.balance = zl("1000000")

    def test_business_fixed_fee(self):
        account = self.jan.open_account(BusinessAccount, FixedFee(zl("2")))
        account.deposit(1, zl("100"))
        self.assertEqual(account.withdraw(1, zl("10")), zl("2"))
        self.assertEqual(account.balance, zl("88"))
        kinds = [t.kind for t in account.history]
        self.assertEqual(kinds, [TransactionType.DEPOSIT, TransactionType.WITHDRAWAL, TransactionType.FEE])

    def test_business_percent_fee(self):
        account = self.jan.open_account(BusinessAccount, PercentFee(1))
        account.deposit(1, zl("1000"))
        self.assertEqual(account.withdraw(1, zl("250")), zl("2.50"))

    def test_fee_must_fit_in_balance(self):
        account = self.jan.open_account(BusinessAccount, FixedFee(zl("2")))
        account.deposit(1, zl("10"))
        with self.assertRaises(InsufficientFundsError):
            account.withdraw(1, zl("9"))

    def test_history_filter_with_lambda(self):
        self.jan_acc.withdraw(1, zl("10"))
        incomes = self.jan_acc.find_transactions(lambda t: t.is_income)
        self.assertEqual([t.amount for t in incomes], [zl("1000")])

    def test_history_sorted_by_amount(self):
        self.jan_acc.withdraw(1, zl("10"))
        self.jan_acc.deposit(1, zl("250"))
        amounts = [t.amount for t in self.jan_acc.get_history_by_amount()]
        self.assertEqual(amounts, [zl("1000"), zl("250"), zl("10")])

    def test_savings_interest_at_month_end(self):
        savings = self.jan.open_account(SavingsAccount)
        savings.deposit(1, zl("1200"))
        for _ in range(28):  # dzień 2..29
            self.system.next_day()
        self.assertEqual(savings.balance, zl("1200"))
        self.system.next_day()  # dzień 30
        self.assertEqual(savings.balance, zl("1205"))  # 1200 * 5% / 12


class TransferTest(BaseTest):
    def test_internal_same_bank_only(self):
        with self.assertRaises(BankError):
            InternalTransfer(self.jan_acc, self.piotr_acc, zl("10"))

    def test_same_account_rejected(self):
        with self.assertRaises(BankError):
            InstantTransfer(self.jan_acc, self.jan_acc, zl("10"))

    def test_internal_transfer(self):
        fee = self.system.execute_transfer(InternalTransfer(self.jan_acc, self.anna_acc, zl("100")))
        self.assertEqual(fee, Money(0))
        self.assertEqual(self.jan_acc.balance, zl("900"))
        self.assertEqual(self.anna_acc.balance, zl("100"))

    def test_instant_transfer_fee(self):
        fee = self.system.execute_transfer(InstantTransfer(self.jan_acc, self.piotr_acc, zl("100")))
        self.assertEqual(fee, zl("5"))
        self.assertEqual(self.jan_acc.balance, zl("895"))
        self.assertEqual(self.piotr_acc.balance, zl("100"))

    def test_external_other_bank_only(self):
        with self.assertRaises(BankError):
            ExternalTransfer(self.jan_acc, self.anna_acc, zl("10"))
        self.assertEqual(self.system.get_external_targets(self.jan_acc), [self.piotr_acc])

    def test_closed_system_rejects_operations(self):
        self.system.close()
        with self.assertRaises(BankError):
            self.system.execute_transfer(InternalTransfer(self.jan_acc, self.anna_acc, zl("10")))
        with self.assertRaises(BankError):
            self.system.next_day()
        self.assertEqual(self.jan_acc.balance, zl("1000"))

    def test_external_transfer_arrives_next_day(self):
        self.system.execute_transfer(ExternalTransfer(self.jan_acc, self.piotr_acc, zl("100")))
        self.assertEqual(self.jan_acc.balance, zl("900"))
        self.assertEqual(self.piotr_acc.balance, Money(0))
        self.system.next_day()
        self.assertEqual(self.piotr_acc.balance, zl("100"))

    def test_close_delivers_money_in_transit(self):
        self.system.execute_transfer(ExternalTransfer(self.jan_acc, self.piotr_acc, zl("100")))
        with self.system:
            pass  # __exit__ wywołuje close()
        self.assertEqual(self.piotr_acc.balance, zl("100"))

    def test_cyclic_transfer(self):
        cyclic = self.system.add_cyclic_transfer(self.jan_acc, self.anna_acc, zl("100"), 2)
        self.assertIsInstance(cyclic.transfer, InternalTransfer)
        self.system.next_day()  # dzień 2
        self.assertEqual(self.anna_acc.balance, Money(0))
        self.system.next_day()  # dzień 3
        self.assertEqual(self.anna_acc.balance, zl("100"))
        self.system.next_day()
        self.system.next_day()  # dzień 5
        self.assertEqual(self.anna_acc.balance, zl("200"))

    def test_cyclic_to_other_bank_is_external(self):
        cyclic = self.system.add_cyclic_transfer(self.jan_acc, self.piotr_acc, zl("100"), 1)
        self.assertIsInstance(cyclic.transfer, ExternalTransfer)

    def test_cyclic_skipped_without_funds(self):
        self.system.add_cyclic_transfer(self.anna_acc, self.jan_acc, zl("100"), 1)
        messages = self.system.next_day()
        self.assertIn("pominięto", messages[0])
        self.assertEqual(self.jan_acc.balance, zl("1000"))

    def test_cancel_cyclic(self):
        cyclic = self.system.add_cyclic_transfer(self.jan_acc, self.anna_acc, zl("100"), 1)
        self.system.cancel_cyclic_transfer(cyclic)
        self.system.next_day()
        self.assertEqual(self.anna_acc.balance, Money(0))
        self.assertEqual(self.system.get_cyclic_transfers(self.jan), [])


class OverloadTest(BaseTest):
    def test_get_customer_by_int_and_str(self):
        self.assertIs(self.system.get_customer(2), self.anna)
        self.assertIs(self.system.get_customer("0002"), self.anna)
        with self.assertRaises(BankError) as caught:
            self.system.get_customer("abc")
        # raise ... from: pierwotny błąd jest zachowany jako przyczyna.
        self.assertIsInstance(caught.exception.__cause__, ValueError)
        with self.assertRaises(BankError):
            self.system.get_customer(99)
        with self.assertRaises(TypeError):
            self.system.get_customer(True)

    def test_get_accounts_by_bank_and_customer(self):
        self.assertEqual(self.system.get_accounts(self.north), [self.jan_acc, self.anna_acc])
        self.assertEqual(self.system.get_accounts(self.piotr), [self.piotr_acc])
        with self.assertRaises(TypeError):
            self.system.get_accounts(3.14)


class SessionTest(BaseTest):
    def test_logout_even_after_error(self):
        app = ConsoleApp(self.system)
        # redirect_stdout: komunikat "Wylogowano" nie trafia do wyniku testów.
        with redirect_stdout(io.StringIO()), self.assertRaises(BankError):
            with app._logged_in(self.jan):
                self.assertIs(app._customer, self.jan)
                raise BankError("błąd w panelu")
        self.assertIsNone(app._customer)


class InvestmentTest(BaseTest):
    def setUp(self):
        super().setUp()
        self.account = self.jan.open_account(InvestmentAccount)
        self.account.deposit(1, zl("1000"))
        self.abc = Instrument("ABC", "Akcje ABC", zl("50"))

    def test_buy_and_sell(self):
        self.account.buy(1, self.abc, 4)
        self.assertEqual(self.account.balance, zl("800"))
        self.assertEqual(self.account.get_quantity(self.abc), 4)
        self.abc.price = zl("60")
        self.assertEqual(self.account.get_portfolio_value(), zl("240"))
        self.account.sell(1, self.abc, 4)
        self.assertEqual(self.account.balance, zl("1040"))
        self.assertEqual(self.account.get_quantity(self.abc), 0)

    def test_buy_without_funds_keeps_portfolio(self):
        with self.assertRaises(InsufficientFundsError):
            self.account.buy(1, self.abc, 21)
        self.assertEqual(self.account.get_quantity(self.abc), 0)

    def test_sell_more_than_owned(self):
        with self.assertRaises(BankError):
            self.account.sell(1, self.abc, 1)

    def test_instrument_symbol_unique(self):
        self.system.add_instrument(self.abc)
        with self.assertRaises(BankError):
            self.system.add_instrument(Instrument("ABC", "Inne ABC", zl("1")))
        self.assertEqual(len(self.system.get_instruments()), 1)

    def test_price_must_be_positive(self):
        with self.assertRaises(BankError):
            self.abc.price = Money(0)


if __name__ == "__main__":
    unittest.main()
