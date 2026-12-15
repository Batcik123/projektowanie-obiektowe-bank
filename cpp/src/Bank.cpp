#include "Bank.h"

Customer::AccountList Bank::getAccounts() const {
    Customer::AccountList result;
    for (const Customer* customer : customers) {
        Customer::AccountList accounts = customer->getAccounts();
        result.insert(result.end(), accounts.begin(), accounts.end());
    }
    return result;
}
