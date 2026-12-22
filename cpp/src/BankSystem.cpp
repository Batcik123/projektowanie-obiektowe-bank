#include "BankSystem.h"

#include <exception>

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
    int id = static_cast<int>(customers.size()) + 1;  // kolejny wolny numer
    if (id > MAX_CUSTOMERS) {
        throw BankError("Nie można dodać więcej klientów.");
    }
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
    std::size_t used = 0;  // ile znaków udało się zamienić na liczbę
    try {
        id = std::stoi(text, &used);
    } catch (const std::exception&) {  // std::stoi zgłasza wyjątek, gdy tekst nie jest liczbą
        throw BankError("Numer klienta musi być liczbą.");
    }
    if (used != text.size()) {  // np. "12ab": po liczbie są jeszcze inne znaki
        throw BankError("Numer klienta musi być liczbą.");
    }
    return getCustomer(id);  // dalej działa wersja dla int
}

BankSystem::AccountList BankSystem::getAllAccounts() const {
    AccountList result;
    for (const Bank* bank : banks.getAll()) {
        for (BankAccount* account : getAccounts(*bank)) {
            result.push_back(account);
        }
    }
    return result;
}

// --- Instrumenty finansowe ---

Instrument& BankSystem::addInstrument(const std::string& symbol, const std::string& name,
                                      const Money& price) {
    ensureOpen();
    if (instrumentSymbols.count(symbol) > 0) {
        throw BankError("Instrument " + symbol + " już istnieje.");
    }
    // Gdy cena jest zła, konstruktor Instrument zgłosi wyjątek i symbol nie zostanie zapisany.
    Instrument& instrument = instruments.add(std::make_unique<Instrument>(symbol, name, price));
    instrumentSymbols.insert(symbol);
    return instrument;
}

// --- Listy odbiorców ---

BankSystem::AccountList BankSystem::getInternalTargets(const BankAccount& source) const {
    AccountList result;
    for (BankAccount* account : getAccounts(source.getOwner().getBank())) {
        if (account != &source) {
            result.push_back(account);
        }
    }
    return result;
}

BankSystem::AccountList BankSystem::getExternalTargets(const BankAccount& source) const {
    const Bank* sourceBank = &source.getOwner().getBank();
    AccountList result;
    for (BankAccount* account : getAllAccounts()) {
        if (&account->getOwner().getBank() != sourceBank) {
            result.push_back(account);
        }
    }
    return result;
}

BankSystem::AccountList BankSystem::getAllTargets(const BankAccount& source) const {
    AccountList result;
    for (BankAccount* account : getAllAccounts()) {
        if (account != &source) {
            result.push_back(account);
        }
    }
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
        // Kopia shared_ptr: kolejka też korzysta z tego przelewu.
        pending.push_back(PendingDelivery{transfer, day + delay});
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
    cyclic.scheduleNext();  // metoda prywatna: wolno ją wołać dzięki "friend class BankSystem"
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
            account->endOfMonth(day);  // virtual: każdy rodzaj rachunku robi to po swojemu
        }
    }
    return messages;
}

void BankSystem::deliverPending() {
    std::vector<PendingDelivery> waiting;  // przelewy, na które jest jeszcze za wcześnie
    for (PendingDelivery& delivery : pending) {
        if (delivery.day <= day) {
            delivery.transfer->deliver(day);
        } else {
            waiting.push_back(delivery);
        }
    }
    pending = waiting;
}
