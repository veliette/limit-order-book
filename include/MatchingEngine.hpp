#include "Trade.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>

void testTradeConstruction();
void testTradeInvalidBuyOrderID();
void testTradeInvalidSellOrderID();
void testTradeInvalidPrice();
void testTradeInvalidQuantity();

int main() {
    
    testTradeConstruction();
    testTradeInvalidBuyOrderID();
    testTradeInvalidSellOrderID();
    testTradeInvalidPrice();
    testTradeInvalidQuantity();

    return 0;
}

void testTradeConstruction() {
    Timestamp before = std::chrono::system_clock::now();
    Trade trade(1, 2, 100, 10, std::chrono::system_clock::now());
    Timestamp after = std::chrono::system_clock::now();

    assert(trade.getBuyOrderID() == 1);
    assert(trade.getSellOrderID() == 2);
    assert(trade.getPrice() == 100);
    assert(trade.getQuantity() == 10);
    assert(trade.getTimestamp() >= before);
    assert(trade.getTimestamp() <= after);

    std::cout << "test TradeConstruction(): PASSED\n";
}

void testTradeInvalidBuyOrderID() {
    bool exceptionThrown = false;

    try {
        Trade trade(0, 1, 100, 10, std::chrono::system_clock::now());
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    
    std::cout << "test TradeInvalidBuyOrderID(): PASSED\n";
}

void testTradeInvalidSellOrderID() {
    bool exceptionThrown = false;

    try {
        Trade trade(1, 0, 100, 10, std::chrono::system_clock::now());
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    
    std::cout << "test TradeInvalidSellOrderID(): PASSED\n";
}

void testTradeInvalidPrice() {
    bool exceptionThrown = false;

    try {
        Trade trade(1, 2, -100, 10, std::chrono::system_clock::now());
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    
    std::cout << "test TradeInvalidPrice(): PASSED\n";
}

void testTradeInvalidQuantity() {
    bool exceptionThrown = false;

    try {
        Trade trade(1, 2, 100, -10, std::chrono::system_clock::now());
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    
    std::cout << "test TradeInvalidQuantity(): PASSED\n";
}

