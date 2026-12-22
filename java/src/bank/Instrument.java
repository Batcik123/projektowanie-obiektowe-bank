package bank;

/** Instrument finansowy, np. akcje. Cenę może zmienić administrator. */
public final class Instrument {
    private final String symbol;
    private final String name;
    private Money price;

    public Instrument(String symbol, String name, Money price) {
        this.symbol = symbol;
        this.name = name;
        // Przez setter, żeby cena była sprawdzona także tutaj.
        setPrice(price);
    }

    public String getSymbol() {
        return symbol;
    }

    public Money getPrice() {
        return price;
    }

    public void setPrice(Money newPrice) {
        // Money nie może być ujemne, więc wystarczy odrzucić zero.
        if (newPrice.isZero()) {
            throw new BankException("Cena musi być większa od zera.");
        }
        this.price = newPrice;
    }

    @Override
    public String toString() {
        return symbol + " | " + name + " | cena: " + price;
    }
}
