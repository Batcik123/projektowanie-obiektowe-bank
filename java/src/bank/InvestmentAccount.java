package bank;

import java.util.LinkedHashMap;
import java.util.Map;
import java.util.stream.Collectors;

/** Rachunek z portfelem, czyli liczbą posiadanych sztuk każdego instrumentu. */
public class InvestmentAccount extends BankAccount {
    // LinkedHashMap zachowuje kolejność dodawania, tak jak słownik w Pythonie.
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
        portfolio.merge(instrument, quantity, Integer::sum);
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
        for (Map.Entry<Instrument, Integer> entry : portfolio.entrySet()) {
            value = value.plus(entry.getKey().getPrice().times(entry.getValue()));
        }
        return value;
    }

    @Override
    public String toString() {
        String items = portfolio.isEmpty() ? "pusty" : portfolio.entrySet().stream()
                .map(e -> e.getKey().getSymbol() + " x " + e.getValue())
                .collect(Collectors.joining(" "));
        Money value = getPortfolioValue();
        return super.toString() + " | portfel: " + items + " | wartość portfela: " + value
                + " | razem: " + getBalance().plus(value);
    }
}
