#include "Transfers.h"

#include "Customer.h"
#include "Errors.h"

// --- Transfer ---

Transfer::Transfer(BankAccount& source, BankAccount& target, const Money& amount)
    : source(source), target(target), amount(amount) {
    if (&source == &target) {  // porównanie adresów: czy to ten sam obiekt
        throw BankError("Rachunki muszą być różne.");
    }
    if (amount.isZero()) {
        throw BankError("Kwota musi być większa od zera.");
    }
}

Money Transfer::chargeSender(int day) {
    std::string description =
        getName() + " do: " + target.getNumber() + " " + target.getOwner().getFullName();
    // getName() i extraFee() są virtual: wywoła się wersja z podklasy.
    return source.withdraw(day, amount, description, extraFee());
}

void Transfer::deliver(int day) {
    std::string description =
        getName() + " od: " + source.getNumber() + " " + source.getOwner().getFullName();
    target.deposit(day, amount, description);
}

std::string Transfer::toString() const {
    return getName() + ": " + amount.toString() + " z " + source.getNumber() + " do "
           + target.getNumber() + " " + target.getOwner().getFullName();
}

std::ostream& operator<<(std::ostream& out, const Transfer& transfer) {
    return out << transfer.toString();
}

// --- Podklasy ---

InternalTransfer::InternalTransfer(BankAccount& source, BankAccount& target, const Money& amount)
    : Transfer(source, target, amount) {
    if (&source.getOwner().getBank() != &target.getOwner().getBank()) {
        throw BankError("Przelew wewnętrzny działa tylko w jednym banku.");
    }
}

ExternalTransfer::ExternalTransfer(BankAccount& source, BankAccount& target, const Money& amount)
    : Transfer(source, target, amount) {
    if (&source.getOwner().getBank() == &target.getOwner().getBank()) {
        throw BankError("Przelew zewnętrzny działa tylko do innego banku.");
    }
}

InstantTransfer::InstantTransfer(BankAccount& source, BankAccount& target, const Money& amount)
    : Transfer(source, target, amount) {
}

// --- CyclicTransfer ---

CyclicTransfer::CyclicTransfer(const std::shared_ptr<Transfer>& transfer, int intervalDays,
                               int currentDay)
    : transfer(transfer), intervalDays(intervalDays), nextDay(currentDay + intervalDays) {
    if (intervalDays <= 0) {
        throw BankError("Liczba dni musi być większa od zera.");
    }
}

std::ostream& operator<<(std::ostream& out, const CyclicTransfer& cyclic) {
    return out << *cyclic.transfer << " | co " << cyclic.intervalDays
               << " dni | następny: dzień " << cyclic.nextDay;
}
