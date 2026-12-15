class BankError(Exception):
    """Ogólny błąd systemu bankowego."""


class InsufficientFundsError(BankError):
    """Na rachunku jest za mało środków."""
