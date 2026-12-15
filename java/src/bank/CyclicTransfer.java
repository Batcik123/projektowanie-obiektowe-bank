package bank;

/**
 * Przelew cykliczny: powtarza dowolny przelew co określoną liczbę dni.
 * Kompozycja zamiast dziedziczenia: zawiera obiekt Transfer, więc może
 * powtarzać każdy rodzaj przelewu.
 */
public class CyclicTransfer {
    private final Transfer transfer;
    private final int intervalDays;
    private int nextDay;

    public CyclicTransfer(Transfer transfer, int intervalDays, int currentDay) {
        if (intervalDays <= 0) {
            throw new BankException("Liczba dni musi być większa od zera.");
        }
        this.transfer = transfer;
        this.intervalDays = intervalDays;
        this.nextDay = currentDay + intervalDays;
    }

    public Transfer getTransfer() {
        return transfer;
    }

    public int getNextDay() {
        return nextDay;
    }

    public boolean isDue(int day) {
        return day >= nextDay;
    }

    public void scheduleNext() {
        nextDay += intervalDays;
    }

    @Override
    public String toString() {
        return transfer + " | co " + intervalDays + " dni | następny: dzień " + nextDay;
    }
}
