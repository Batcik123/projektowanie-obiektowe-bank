package bank;

import java.util.LinkedHashMap;
import java.util.Map;

/** Rachunek z portfelem, czyli liczbą posiadanych sztuk każdego instrumentu. */
public class InvestmentAccount extends BankAccount {
    // LinkedHashMap pamięta kolejność dodawania (tak jak słownik w Pythonie).
    private final Map<Instrument, Integer> portfolio = new LinkedHashMap<>();

    public InvestmentAccount(String number, Customer owner) {
        super(number, owner, new NoFee());
    }

    @Override
    public String getTypeName() {
        return "Rachunek inwestycyjny";
    }

    /** Zwraca liczbę posiadanych sztuk, 0 gdy instrumentu nie ma w portfelu. */
    public int getQuantity(Instrument instrument) {
        return portfolio.getOrDefault(instrument, 0);
    }

    public void buy(int day, Instrument instrument, int quantity) {
        Money cost = instrument.getPrice().times(quantity);
        // Gdy brakuje środków, withdraw zgłasza wyjątek i portfel się nie zmienia.
        withdraw(day, cost, "Zakup " + instrument.getSymbol() + " x " + quantity);
        portfolio.put(instrument, getQuantity(instrument) + quantity);
    }

    public void sell(int day, Instrument instrument, int quantity) {
        int owned = getQuantity(instrument);
        if (owned < quantity) {
            throw new BankException("Za mało sztuk w portfelu. Posiadane: " + owned + ".");
        }
        deposit(day, instrument.getPrice().times(quantity),
                "Sprzedaż " + instrument.getSymbol() + " x " + quantity);
        if (owned == quantity) {
            portfolio.remove(instrument);
        } else {
            portfolio.put(instrument, owned - quantity);
        }
    }

    /** Liczy wartość portfela po aktualnych cenach. */
    public Money getPortfolioValue() {
        Money value = Money.ZERO;
        for (Instrument instrument : portfolio.keySet()) {
            value = value.plus(instrument.getPrice().times(getQuantity(instrument)));
        }
        return value;
    }

    @Override
    public String toString() {
        String items = "";
        for (Instrument instrument : portfolio.keySet()) {
            if (!items.isEmpty()) {
                items += " ";
            }
            items += instrument.getSymbol() + " x " + getQuantity(instrument);
        }
        if (items.isEmpty()) {
            items = "pusty";
        }
        Money value = getPortfolioValue();
        return super.toString() + " | portfel: " + items + " | wartość portfela: " + value
                + " | razem: " + getBalance().plus(value);
    }
}
