#include "BankSystem.h"

#include <algorithm>
#include <exception>
#include <stdexcept>

#include "Errors.h"

BankSystem::~BankSystem() {
    close();
}

void BankSystem::close() {
    if (closed) {
        return;
    }
    for (PendingDelivery& delivery : pending) {
        delivery.transfer->deliver(day);
    }
    pending.clear();
    closed = true;
}

void BankSystem::ensureOpen() const {
    if (closed) {
        throw BankError("System bankowy jest zamknięty.");
    }
}

// --- Banki i klienci ---

Bank& BankSystem::addBank(const std::string& name) {
    ensureOpen();
    return banks.add(std::make_unique<Bank>(name));
}

Customer& BankSystem::addCustomer(const std::string& firstName, const std::string& lastName,
                                  Bank& bank) {
    ensureOpen();
    if (firstName.empty() || lastName.empty()) {
        throw BankError("Imię i nazwisko nie mogą być puste.");
    }
    if (customers.size() == static_cast<std::size_t>(MAX_CUSTOMERS)) {
        throw BankError("Nie można dodać więcej klientów.");
    }
    int id = static_cast<int>(customers.size()) + 1;
    Customer& customer = customers.add(std::make_unique<Customer>(id, firstName, lastName, bank));
    bank.addCustomer(customer);
    return customer;
}

Customer& BankSystem::getCustomer(int id) const {
    Customer* found = customers.findFirst([id](const Customer& c) { return c.getId() == id; });
    if (found == nullptr) {
        throw BankError("Nie ma takiego klienta.");
    }
    return *found;
}

Customer& BankSystem::getCustomer(const std::string& text) const {
    int id = 0;
    try {
        std::size_t used = 0;
        id = std::stoi(text, &used);
        if (used != text.size()) {
            throw std::invalid_argument("znaki po liczbie: " + text);
        }
    } catch (const std::logic_error&) {  // invalid_argument i out_of_range
        // Zamieniamy błąd techniczny na błąd biznesowy, zachowując przyczynę (wyjątek zagnieżdżony).
        std::throw_with_nested(BankError("Numer klienta musi być liczbą."));
    }
    return getCustomer(id);
}

BankSystem::AccountList BankSystem::getAllAccounts() const {
    AccountList result;
    for (const Bank* bank : banks.getAll()) {
        AccountList accounts = getAccounts(*bank);
        result.insert(result.end(), accounts.begin(), accounts.end());
    }
    return result;
}

// --- Instrumenty finansowe ---

Instrument& BankSystem::addInstrument(const std::string& symbol, const std::string& name,
                                      const Money& price) {
    ensureOpen();
    // set::insert zwraca parę: iterator i informację, czy element został dodany.
    if (!instrumentSymbols.insert(symbol).second) {
        throw BankError("Instrument " + symbol + " już istnieje.");
    }
    try {
        return instruments.add(std::make_unique<Instrument>(symbol, name, price));
    } catch (...) {
        instrumentSymbols.erase(symbol);  // np. zła cena: symbol nie może zostać zajęty
        throw;
    }
}

// --- Listy odbiorców ---

BankSystem::AccountList BankSystem::getInternalTargets(const BankAccount& source) const {
    AccountList result = getAccounts(source.getOwner().getBank());
    // Idiom erase-remove: remove_if przesuwa pasujące na koniec, erase je usuwa.
    result.erase(std::remove_if(result.begin(), result.end(),
                                [&source](const BankAccount* a) { return a == &source; }),
                 result.end());
    return result;
}

BankSystem::AccountList BankSystem::getExternalTargets(const BankAccount& source) const {
    const Bank* sourceBank = &source.getOwner().getBank();
    AccountList result = getAllAccounts();
    result.erase(std::remove_if(result.begin(), result.end(),
                                [sourceBank](const BankAccount* a) {
                                    return &a->getOwner().getBank() == sourceBank;
                                }),
                 result.end());
    return result;
}

BankSystem::AccountList BankSystem::getAllTargets(const BankAccount& source) const {
    AccountList result = getAllAccounts();
    result.erase(std::remove_if(result.begin(), result.end(),
                                [&source](const BankAccount* a) { return a == &source; }),
                 result.end());
    return result;
}

// --- Przelewy ---

Money BankSystem::executeTransfer(const std::shared_ptr<Transfer>& transfer) {
    ensureOpen();
    Money fee = transfer->chargeSender(day);
    int delay = transfer->deliveryDelay();
    if (delay == 0) {
        transfer->deliver(day);
    } else {
        pending.push_back(PendingDelivery{transfer, day + delay});  // kopia shared_ptr: wspólna własność
    }
    return fee;
}

CyclicTransfer& BankSystem::addCyclicTransfer(BankAccount& source, BankAccount& target,
                                              const Money& amount, int intervalDays) {
    ensureOpen();
    // W tym samym banku przelew wewnętrzny, do innego banku zewnętrzny.
    std::shared_ptr<Transfer> transfer;
    if (&source.getOwner().getBank() == &target.getOwner().getBank()) {
        transfer = std::make_shared<InternalTransfer>(source, target, amount);
    } else {
        transfer = std::make_shared<ExternalTransfer>(source, target, amount);
    }
    return cyclicTransfers.add(std::make_unique<CyclicTransfer>(transfer, intervalDays, day));
}

std::vector<CyclicTransfer*> BankSystem::getCyclicTransfers(const Customer& customer) const {
    return cyclicTransfers.find([&customer](const CyclicTransfer& c) {
        return &c.getTransfer().getSource().getOwner() == &customer;
    });
}

std::string BankSystem::runCyclicTransfer(CyclicTransfer& cyclic) {
    // Najpierw nowy termin, żeby po nieudanym przelewie czekać do następnego.
    cyclic.scheduleNext();  // metoda prywatna: dostęp dzięki "friend class BankSystem"
    std::string prefix = "Dzień " + std::to_string(day) + ": przelew cykliczny "
                         + cyclic.transfer->toString();
    try {
        executeTransfer(cyclic.transfer);
    } catch (const BankError& error) {
        return prefix + " - pominięto: " + error.what();
    }
    return prefix + " - wykonano.";
}

// --- Czas ---

std::vector<std::string> BankSystem::nextDay() {
    ensureOpen();
    ++day;
    deliverPending();
    std::vector<std::string> messages;
    for (CyclicTransfer* cyclic : cyclicTransfers.getAll()) {
        if (cyclic->isDue(day)) {
            messages.push_back(runCyclicTransfer(*cyclic));
        }
    }
    if (day % DAYS_IN_MONTH == 0) {
        for (BankAccount* account : getAllAccounts()) {
            account->endOfMonth(day);  // wywołanie wirtualne: każdy rachunek robi swoje
        }
    }
    return messages;
}

void BankSystem::deliverPending() {
    std::vector<PendingDelivery> waiting;
    for (PendingDelivery& delivery : pending) {
        if (delivery.day <= day) {
            delivery.transfer->deliver(day);
        } else {
            waiting.push_back(std::move(delivery));
        }
    }
    pending = std::move(waiting);  // przypisanie przenoszące: bez kopiowania elementów
}
