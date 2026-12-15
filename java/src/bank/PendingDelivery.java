package bank;

/** Przelew, który został pobrany od nadawcy i czeka na dostarczenie w dniu "day". */
public record PendingDelivery(Transfer transfer, int day) {
}
