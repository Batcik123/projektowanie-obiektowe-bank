#include "FeePolicy.h"

Money NoFee::calculateFee(const Money&) const {
    return Money(0);
}

Money FixedFee::calculateFee(const Money&) const {
    return fee;
}

Money PercentFee::calculateFee(const Money& amount) const {
    return amount * percent / 100;
}
