from accounts import BusinessAccount, InvestmentAccount, SavingsAccount
from bank_system import BankSystem
from console_app import ConsoleApp
from fees import FixedFee
from instrument import Instrument
from money import Money


def add_sample_data(system: BankSystem) -> None:
    north = system.add_bank("Bank Północny")
    south = system.add_bank("Bank Południowy")

    jan = system.add_customer("Jan", "Kowalski", north)
    anna = system.add_customer("Anna", "Nowak", north)
    piotr = system.add_customer("Piotr", "Zieliński", south)

    # Pierwszy rachunek (osobisty) ma indeks 0. Kwoty w groszach: 100000 = 1000.00 zł
    jan.accounts[0].deposit(system.day, Money(100000))
    jan.open_account(SavingsAccount).deposit(system.day, Money(500000))
    anna.accounts[0].deposit(system.day, Money(200000))
    anna.open_account(InvestmentAccount).deposit(system.day, Money(300000))
    piotr.accounts[0].deposit(system.day, Money(300000))
    piotr.open_account(BusinessAccount, FixedFee(Money(200))).deposit(system.day, Money(1000000))

    system.add_instrument(Instrument("ABC", "Akcje ABC", Money(5000)))
    system.add_instrument(Instrument("XYZ", "Fundusz XYZ", Money(12000)))


def main() -> None:
    # "with" gwarantuje wywołanie system.close() przy wyjściu, także po błędzie.
    with BankSystem() as system:
        add_sample_data(system)
        ConsoleApp(system).run()
    print("System bankowy został zamknięty.")


if __name__ == "__main__":
    main()
