#include "Bank.h"

Customer::AccountList Bank::getAccounts() const {
    Customer::AccountList result;
    for (const Customer* customer : customers) {
        for (BankAccount* account : customer->getAccounts()) {
            result.push_back(account);
        }
    }
    return result;
}
