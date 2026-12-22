#include "ConsoleApp.h"

#include <iostream>
#include <sstream>
#include <stdexcept>

#include "Errors.h"

// --- Funkcje pomocnicze ---

// Zamienia cały tekst na liczbę, np. "12". Przy złym tekście zgłasza wyjątek.
int parseWholeNumber(const std::string& text) {
    std::size_t used = 0;  // ile znaków udało się zamienić na liczbę
    int number = std::stoi(text, &used);
    if (used != text.size()) {  // np. "12ab": po liczbie są jeszcze inne znaki
        throw std::invalid_argument(text);
    }
    return number;
}

// Szablon funkcji: zamienia na tekst każdy obiekt, który ma operator<<.
template <typename T>
std::string toText(const T& item) {
    std::ostringstream text;
    text << item;
    return text.str();
}

// Szablon funkcji: wypisuje listę wskaźników, każdy obiekt w osobnej linii.
template <typename T>
void printList(const std::vector<T*>& items) {
    if (items.empty()) {
        std::cout << "Brak.\n";
    }
    for (const T* item : items) {
        std::cout << *item << '\n';
    }
}

// Szablon funkcji: zwraca element listy o podanym numerze. Numery zaczynają się od 1.
template <typename T>
const T& getByNumber(const std::vector<T>& items, const std::string& text) {
    try {
        int number = parseWholeNumber(text);
        if (number >= 1 && number <= static_cast<int>(items.size())) {
            return items[number - 1];
        }
    } catch (const std::exception&) {
        // tekst, który nie jest liczbą, traktujemy tak samo jak numer spoza listy
    }
    throw BankError("Nie ma takiego numeru na liście.");
}

void printFee(const Money& fee) {
    if (!fee.isZero()) {
        std::cout << "Pobrano opłatę: " << fee << '\n';
    }
}

// Szablon metody choose jest używany tylko w tym pliku, więc może być zdefiniowany tutaj.
template <typename T, typename Describe>
T ConsoleApp::choose(const std::vector<T>& items, Describe describe) {
    if (items.empty()) {
        throw BankError("Lista jest pusta.");
    }
    for (std::size_t i = 0; i < items.size(); ++i) {
        std::cout << "  " << i + 1 << ". " << describe(items[i]) << '\n';
    }
    return getByNumber(items, readText("Numer z listy: "));
}

// --- Menu ---

void ConsoleApp::runMenu(const std::function<void()>& printHeader,
                         const std::vector<MenuOption>& options, const std::string& exitLabel) {
    std::string choice;
    while (choice != "0") {
        std::cout << '\n';
        printHeader();
        for (std::size_t i = 0; i < options.size(); ++i) {
            std::cout << i + 1 << ". " << options[i].label << '\n';
        }
        std::cout << "0. " << exitLabel << '\n';
        choice = readText("Wybór: ");
        try {
            if (choice != "0") {
                getByNumber(options, choice).action();
            }
        } catch (const BankError& error) {  // tu łapiemy wszystkie błędy biznesowe
            std::cout << "Błąd: " << error.what() << '\n';
        }
    }
}

// --- Ekran startowy ---

void ConsoleApp::run() {
    // Lambdy z [this] mogą wołać metody tego obiektu.
    std::vector<MenuOption> options = {
        {"Zaloguj się (wybierz klienta)", [this] { logIn(); }},
        {"Zostań nowym klientem", [this] { registerCustomer(); }},
        {"Przesuń czas", [this] { moveTime(); }},
        {"Panel administratora", [this] { runAdminPanel(); }},
    };
    runMenu([this] { std::cout << "=== WITAMY | dzień " << system.getDay() << " ===\n"; }, options,
            "Zamknij program");
}

void ConsoleApp::logIn() {
    printList(system.getCustomers());
    // getCustomer jest przeciążone: tekst trafia do wersji dla std::string.
    Customer& chosen = system.getCustomer(readText("Numer klienta (np. 0001): "));
    customer = &chosen;
    runCustomerPanel();
    customer = nullptr;
    std::cout << "Wylogowano: " << chosen.getFullName() << '\n';
}

void ConsoleApp::registerCustomer() {
    std::string firstName = readText("Imię: ");
    std::string lastName = readText("Nazwisko: ");
    std::cout << "Wybierz bank:\n";
    Bank* bank = choose(system.getBanks(), [](const Bank* b) { return b->getName(); });
    Customer& created = system.addCustomer(firstName, lastName, *bank);
    std::cout << "Konto klienta utworzone. Masz już rachunek osobisty.\n";
    customer = &created;
    runCustomerPanel();
    customer = nullptr;
    std::cout << "Wylogowano: " << created.getFullName() << '\n';
}

void ConsoleApp::moveTime() {
    int days = readNumber("O ile dni", 365);
    for (int i = 0; i < days; ++i) {
        for (const std::string& message : system.nextDay()) {
            std::cout << message << '\n';
        }
    }
}

// --- Panel administratora ---

void ConsoleApp::runAdminPanel() {
    std::vector<MenuOption> options = {{"Zmień cenę instrumentu", [this] { changePrice(); }}};
    runMenu(
        [this] {
            std::cout << "=== ADMINISTRATOR ===\n";
            printList(system.getInstruments());
        },
        options, "Wyloguj się");
}

void ConsoleApp::changePrice() {
    std::cout << "Cenę którego instrumentu zmienić?\n";
    Instrument* instrument =
        choose(system.getInstruments(), [](const Instrument* i) { return toText(*i); });
    instrument->setPrice(Money::parse(readText("Nowa cena: ")));
    std::cout << "Zmieniono: " << *instrument << '\n';
}

// --- Panel klienta ---

void ConsoleApp::runCustomerPanel() {
    std::vector<MenuOption> options = {
        {"Otwórz kolejny rachunek", [this] { openAccount(); }},
        {"Wpłata", [this] { deposit(); }},
        {"Wypłata", [this] { withdraw(); }},
        {"Przelewy", [this] { runTransfersMenu(); }},
        {"Historia rachunku", [this] { showHistory(); }},
        {"Inwestycje", [this] { runInvestmentsMenu(); }},
    };
    runMenu([this] { printCustomerHeader(); }, options, "Wyloguj się");
}

void ConsoleApp::printCustomerHeader() {
    std::cout << "=== " << *customer << " ===\n";
    printList(customer->getAccounts());
    std::cout << '\n';
}

void ConsoleApp::openAccount() {
    std::cout << "1. Osobisty\n";
    std::cout << "2. Oszczędnościowy (5% rocznie)\n";
    std::cout << "3. Firmowy\n";
    std::string kind = readText("Rodzaj rachunku: ");
    BankAccount* account = nullptr;
    if (kind == "1") {
        account = &customer->openPersonalAccount();
    } else if (kind == "2") {
        account = &customer->openSavingsAccount();
    } else if (kind == "3") {
        account = &customer->openBusinessAccount(chooseFeePolicy());
    } else {
        throw BankError("Nie ma takiego rodzaju rachunku.");
    }
    std::cout << "Otwarto: " << *account << '\n';
}

std::unique_ptr<FeePolicy> ConsoleApp::chooseFeePolicy() {
    std::cout << "Opłata za każdą wypłatę i przelew:\n";
    std::cout << "  1. " << FixedFee(Money(200)).describe() << '\n';
    std::cout << "  2. " << PercentFee(1).describe() << '\n';
    std::string choice = readText("Numer z listy: ");
    if (choice == "1") {
        return std::make_unique<FixedFee>(Money(200));
    }
    if (choice == "2") {
        return std::make_unique<PercentFee>(1);
    }
    throw BankError("Nie ma takiego numeru na liście.");
}

void ConsoleApp::deposit() {
    BankAccount& account = chooseMyAccount("Na który rachunek?");
    Money amount = readMoney();
    account.deposit(system.getDay(), amount);  // opis: argument domyślny "Wpłata"
    std::cout << "Wpłacono " << amount << ".\n";
}

void ConsoleApp::withdraw() {
    BankAccount& account = chooseMyAccount("Z którego rachunku?");
    Money amount = readMoney();
    Money fee = account.withdraw(system.getDay(), amount);
    std::cout << "Wypłacono " << amount << ".\n";
    printFee(fee);
}

void ConsoleApp::showHistory() {
    BankAccount& account = chooseMyAccount("Historia którego rachunku?");
    std::cout << "1. Wszystko\n";
    std::cout << "2. Tylko wpływy\n";
    std::cout << "3. Tylko wydatki\n";
    std::cout << "4. Od największej kwoty\n";
    std::string view = readText("Widok: ");
    std::vector<Transaction> history;
    if (view == "1") {
        history = account.getHistory();
    } else if (view == "2") {
        history = account.findTransactions([](const Transaction& t) { return t.isIncome(); });
    } else if (view == "3") {
        history = account.findTransactions([](const Transaction& t) { return !t.isIncome(); });
    } else if (view == "4") {
        history = account.getHistoryByAmount();
    } else {
        throw BankError("Nie ma takiego widoku.");
    }
    if (history.empty()) {
        std::cout << "Brak.\n";
    }
    for (const Transaction& transaction : history) {
        std::cout << transaction << '\n';
    }
}

// --- Przelewy ---

void ConsoleApp::runTransfersMenu() {
    std::vector<MenuOption> options = {
        {"Wewnętrzny (w moim banku, od razu)", [this] { internalTransfer(); }},
        {"Zewnętrzny (inne banki, następnego dnia)", [this] { externalTransfer(); }},
        {"Natychmiastowy (wszystkie banki, od razu, opłata " + InstantTransfer::FEE.toString() + ")",
         [this] { instantTransfer(); }},
        {"Ustaw przelew cykliczny", [this] { addCyclicTransfer(); }},
        {"Moje przelewy cykliczne", [this] { showCyclicTransfers(); }},
        {"Anuluj przelew cykliczny", [this] { cancelCyclicTransfer(); }},
    };
    runMenu([] { std::cout << "=== PRZELEWY ===\n"; }, options, "Wróć");
}

void ConsoleApp::internalTransfer() {
    BankAccount& source = chooseMyAccount("Z którego rachunku?");
    BankAccount& target = chooseTarget(system.getInternalTargets(source));
    Money amount = readMoney();
    send(std::make_shared<InternalTransfer>(source, target, amount));
}

void ConsoleApp::externalTransfer() {
    BankAccount& source = chooseMyAccount("Z którego rachunku?");
    BankAccount& target = chooseTarget(system.getExternalTargets(source));
    Money amount = readMoney();
    send(std::make_shared<ExternalTransfer>(source, target, amount));
}

void ConsoleApp::instantTransfer() {
    BankAccount& source = chooseMyAccount("Z którego rachunku?");
    BankAccount& target = chooseTarget(system.getAllTargets(source));
    Money amount = readMoney();
    send(std::make_shared<InstantTransfer>(source, target, amount));
}

// Wspólna końcówka każdego przelewu. Dzięki polimorfizmowi działa dla każdego rodzaju przelewu.
void ConsoleApp::send(const std::shared_ptr<Transfer>& transfer) {
    Money fee = system.executeTransfer(transfer);
    std::cout << "Wysłano " << transfer->getAmount() << " do: "
              << transfer->getTarget().getContactInfo() << '\n';
    std::cout << "Twój rachunek: " << transfer->getSource() << '\n';
    printFee(fee);
    if (transfer->deliveryDelay() > 0) {
        std::cout << "Odbiorca dostanie pieniądze za " << transfer->deliveryDelay() << " dni.\n";
    }
}

void ConsoleApp::addCyclicTransfer() {
    BankAccount& source = chooseMyAccount("Z którego rachunku?");
    BankAccount& target = chooseTarget(system.getAllTargets(source));
    Money amount = readMoney();
    int intervalDays = readNumber("Co ile dni", 365);
    CyclicTransfer& cyclic = system.addCyclicTransfer(source, target, amount, intervalDays);
    std::cout << "Ustawiono: " << cyclic << '\n';
}

void ConsoleApp::showCyclicTransfers() {
    printList(system.getCyclicTransfers(*customer));
}

void ConsoleApp::cancelCyclicTransfer() {
    std::cout << "Który przelew anulować?\n";
    CyclicTransfer* cyclic = choose(system.getCyclicTransfers(*customer),
                                    [](const CyclicTransfer* c) { return toText(*c); });
    std::string description = toText(*cyclic);  // po usunięciu obiektu nie wolno go już czytać
    system.cancelCyclicTransfer(*cyclic);
    std::cout << "Anulowano: " << description << '\n';
}

// --- Inwestycje ---

void ConsoleApp::runInvestmentsMenu() {
    std::vector<MenuOption> options = {
        {"Kup instrument", [this] { buyInstrument(); }},
        {"Sprzedaj instrument", [this] { sellInstrument(); }},
        {"Otwórz rachunek inwestycyjny", [this] { openInvestmentAccount(); }},
    };
    runMenu([this] { printInvestmentsHeader(); }, options, "Wróć");
}

void ConsoleApp::printInvestmentsHeader() {
    std::cout << "=== INWESTYCJE ===\n";
    std::cout << "Moje rachunki inwestycyjne:\n";
    printList(getInvestmentAccounts());
    std::cout << "Aktualne ceny:\n";
    printList(system.getInstruments());
    std::cout << '\n';
}

void ConsoleApp::openInvestmentAccount() {
    std::cout << "Otwarto: " << customer->openInvestmentAccount() << '\n';
}

void ConsoleApp::buyInstrument() {
    InvestmentAccount& account = chooseInvestmentAccount();
    std::cout << "Co kupić?\n";
    Instrument* instrument =
        choose(system.getInstruments(), [](const Instrument* i) { return toText(*i); });
    int quantity = readNumber("Liczba sztuk", 10000);
    account.buy(system.getDay(), *instrument, quantity);
    std::cout << "Kupiono " << instrument->getSymbol() << " x " << quantity << ".\n";
}

void ConsoleApp::sellInstrument() {
    InvestmentAccount& account = chooseInvestmentAccount();
    std::vector<Instrument*> owned;
    for (Instrument* instrument : system.getInstruments()) {
        if (account.getQuantity(*instrument) > 0) {
            owned.push_back(instrument);
        }
    }
    if (owned.empty()) {
        throw BankError("Portfel jest pusty.");
    }
    std::cout << "Co sprzedać?\n";
    // [&account]: lambda korzysta ze zmiennej account przez referencję.
    Instrument* instrument = choose(owned, [&account](const Instrument* i) {
        return toText(*i) + " | posiadane: " + std::to_string(account.getQuantity(*i));
    });
    int quantity = readNumber("Liczba sztuk", 10000);
    account.sell(system.getDay(), *instrument, quantity);
    std::cout << "Sprzedano " << instrument->getSymbol() << " x " << quantity << ".\n";
}

std::vector<InvestmentAccount*> ConsoleApp::getInvestmentAccounts() const {
    std::vector<InvestmentAccount*> result;
    for (BankAccount* account : customer->getAccounts()) {
        // dynamic_cast sprawdza prawdziwy typ obiektu; dla innego rodzaju rachunku daje nullptr.
        InvestmentAccount* investment = dynamic_cast<InvestmentAccount*>(account);
        if (investment != nullptr) {
            result.push_back(investment);
        }
    }
    return result;
}

InvestmentAccount& ConsoleApp::chooseInvestmentAccount() {
    std::vector<InvestmentAccount*> accounts = getInvestmentAccounts();
    if (accounts.empty()) {
        throw BankError("Najpierw otwórz rachunek inwestycyjny.");
    }
    std::cout << "Który rachunek inwestycyjny?\n";
    return *choose(accounts, [](const InvestmentAccount* a) { return a->toString(); });
}

// --- Pobieranie danych ---

std::string ConsoleApp::readText(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        // Koniec danych wejściowych (np. Ctrl+Z). To nie jest BankError, więc menu go nie łapie
        // i wyjątek trafia aż do main.
        throw std::runtime_error("Koniec danych wejściowych.");
    }
    // Usuwa spacje, tabulatory i znaki końca linii z początku i końca tekstu.
    const char* spaces = " \t\r\n";
    std::size_t first = line.find_first_not_of(spaces);
    if (first == std::string::npos) {
        return "";
    }
    std::size_t last = line.find_last_not_of(spaces);
    return line.substr(first, last - first + 1);
}

Money ConsoleApp::readMoney() {
    return Money::parse(readText("Kwota: "));
}

// Pobiera liczbę całkowitą od 1 do maximum.
int ConsoleApp::readNumber(const std::string& prompt, int maximum) {
    std::string message = "Podaj liczbę od 1 do " + std::to_string(maximum) + ".";
    std::string text = readText(prompt + " (1-" + std::to_string(maximum) + "): ");
    int number = 0;
    try {
        number = parseWholeNumber(text);
    } catch (const std::exception&) {
        throw BankError(message);
    }
    if (number < 1 || number > maximum) {
        throw BankError(message);
    }
    return number;
}

BankAccount& ConsoleApp::chooseMyAccount(const std::string& question) {
    std::cout << question << '\n';
    return *choose(customer->getAccounts(), [](const BankAccount* a) { return a->toString(); });
}

BankAccount& ConsoleApp::chooseTarget(const BankSystem::AccountList& targets) {
    std::cout << "Do kogo?\n";
    return *choose(targets, [](const BankAccount* a) { return a->getContactInfo(); });
}
