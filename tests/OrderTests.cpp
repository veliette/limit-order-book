#include "Order.hpp"

#include <cassert>
#include <iostream>
#include <optional>
#include <stdexcept>

// Order struct:
void testOrderConstruction();
void testInvalidLimitOrderConstruction();
void testInvalidMarketOrderConstruction();
void testInvalidZeroPriceConstruction();
void testInvalidNegativePriceConstruction();
void testInvalidZeroQuantityConstruction();
void testInvalidNegativeQuantityConstruction();
// Execute():
void testPartiallyFilledExecute();
void testFilledExecute();
void testExecuteInvalidFilledOrder();
void testExecuteInvalidZeroQuantity();
void testExecuteInvalidNegativeQuantity();
void testExecuteInvalidExceedingQuantity();
// CanExecute():
void testCanExecuteValidQuantity();
void testCanExecuteInvalidQuantity();
void testCanExecuteTerminalOrder();
// Cancel():
void testCancelOriginalOrder();
void testCancelPartiallyFilledOrder();
void testCancelInvalidFilledOrder();
void testCancelInvalidCanceledOrder();
// ID:
void testConstructorInvalidZeroID();
void testConstructorInvalidNegativeID();

int main() {

    // Test Order struct Construction:

    testOrderConstruction();
    testInvalidLimitOrderConstruction();
    testInvalidMarketOrderConstruction();
    testInvalidZeroPriceConstruction();
    testInvalidNegativePriceConstruction();
    testInvalidZeroQuantityConstruction();
    testInvalidNegativeQuantityConstruction();

    // Test Execute():

    testPartiallyFilledExecute();
    testFilledExecute();
    testExecuteInvalidFilledOrder();
    testExecuteInvalidZeroQuantity();
    testExecuteInvalidNegativeQuantity();
    testExecuteInvalidExceedingQuantity();

    // Test CanExecute():

    testCanExecuteValidQuantity();
    testCanExecuteInvalidQuantity();
    testCanExecuteTerminalOrder();

    // Test Cancel():

    testCancelOriginalOrder();
    testCancelPartiallyFilledOrder();
    testCancelInvalidFilledOrder();
    testCancelInvalidCanceledOrder();

    // Test ID:

    testConstructorInvalidZeroID();
    testConstructorInvalidNegativeID();

    return 0;
    }

// Order struct:

void testOrderConstruction() {

    Timestamp before = std::chrono::system_clock::now();
    Order order(1, Side::Buy, OrderType::Limit,	std::optional<Price>{12500}, 10);
    Timestamp after = std::chrono::system_clock::now();

    assert(order.getStatus() == OrderStatus::Original);
    assert(order.getID() == 1);
    assert(order.getSide() == Side::Buy);
    assert(order.getType() == OrderType::Limit);
    assert(order.getPrice().has_value());
    assert(order.getPrice().value() == 12500);
    assert(order.getOriginalQuantity() == 10);
    assert(order.getRemainingQuantity() == 10);
    assert(order.getTimestamp() >= before);
    assert(order.getTimestamp() <= after);

    std::cout << "test OrderConstruction(): PASSED\n";
}

void testInvalidLimitOrderConstruction() {

    bool exceptionThrown = false;

    try {
        Order order(2, Side::Buy, OrderType::Limit, std::nullopt, 10);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test InvalidLimitOrderConstruction(): PASSED\n";
}

void testInvalidMarketOrderConstruction() {

    bool exceptionThrown = false;

    try {
        Order order(3, Side::Buy, OrderType::Market, std::optional<Price>{12500}, 10);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test InvalidMarketOrderConstruction(): PASSED\n";
}

void testInvalidZeroPriceConstruction() {

    bool exceptionThrown = false;

    try {
        Order order(4, Side::Buy, OrderType::Limit, std::optional<Price>{0}, 10);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test InvalidZeroPriceConstruction(): PASSED\n";
}

void testInvalidNegativePriceConstruction() {

    bool exceptionThrown = false;

    try {
        Order order(5, Side::Buy, OrderType::Limit, std::optional<Price>{-100}, 10);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test InvalidNegativePriceConstruction(): PASSED\n";
}

void testInvalidZeroQuantityConstruction() {

    bool exceptionThrown = false;

    try {
        Order order(6, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 0);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test InvalidZeroQuantityConstruction(): PASSED\n";
}

void testInvalidNegativeQuantityConstruction() {

    bool exceptionThrown = false;

    try {
        Order order(7, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, -10);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test InvalidNegativeQuantityConstruction(): PASSED\n";
}

// Execute():

void testPartiallyFilledExecute() {

    Order order(8, Side::Buy, OrderType::Limit,	std::optional<Price>{12500}, 10);

    order.execute(4);

    assert(order.getStatus() == OrderStatus::PartiallyFilled);
    assert(order.getOriginalQuantity() == 10);
    assert(order.getRemainingQuantity() == 6);

    std::cout << "test PartiallyFilledExecute(): PASSED\n";
}

void testFilledExecute() {

    Order order(9, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);

    order.execute(10);

    assert(order.getStatus() == OrderStatus::Filled);
    assert(order.getOriginalQuantity() == 10);
    assert(order.getRemainingQuantity() == 0);

    std::cout << "test FilledExecute(): PASSED\n";
}

void testExecuteInvalidFilledOrder() {
  
    Order order(10, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);
    bool exceptionThrown = false;

    order.execute(10);

    try {
        order.execute(1);
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test ExecuteInvalidFilledOrder(): PASSED\n";
}

void testExecuteInvalidZeroQuantity() {

    Order order(11, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);
    bool exceptionThrown = false;

    try {
        order.execute(0);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test ExecuteInvalidZeroQuantity(): PASSED\n";
}

void testExecuteInvalidNegativeQuantity() {

    Order order(12, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);
    bool exceptionThrown = false;

    try {
        order.execute(-3);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test ExecuteInvalidNegativeQuantity(): PASSED\n";
}

void testExecuteInvalidExceedingQuantity(){
  
    Order order(13, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);
    bool exceptionThrown = false;

    order.execute(4);

    try {
        order.execute(7);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test ExecuteInvalidExceedingQuantity(): PASSED\n";
}

// CanExecute():

void testCanExecuteValidQuantity() {
    Order order(100, Side::Buy, OrderType::Limit, Price{100}, 10);

    assert(order.canExecute(5));
    assert(order.canExecute(10));

    std::cout << "test CanExecuteValidQuantity(): PASSED\n";
}

void testCanExecuteInvalidQuantity() {
    Order order(101, Side::Buy, OrderType::Limit, Price{100}, 10);

    assert(!order.canExecute(0));
    assert(!order.canExecute(-1));
    assert(!order.canExecute(11));

    std::cout << "test CanExecuteInvalidQuantity(): PASSED\n";
}

void testCanExecuteTerminalOrder() {
    Order filled(102, Side::Buy, OrderType::Limit, Price{100}, 10);
    filled.execute(10);

    Order canceled(103, Side::Buy, OrderType::Limit, Price{100}, 10);
    canceled.cancel();

    assert(!filled.canExecute(1));
    assert(!canceled.canExecute(1));

    std::cout << "test CanExecuteTerminalOrder(): PASSED\n";
}

// Cancel():

void testCancelOriginalOrder() {

    Order order(14, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);

    order.cancel();

    assert(order.getStatus() == OrderStatus::Canceled);
    assert(order.getRemainingQuantity() == 10);

    std::cout << "test CancelOriginalOrder(): PASSED\n";
}

void testCancelPartiallyFilledOrder() {
  
    Order order(15, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);

    order.execute(4);
    order.cancel();

    assert(order.getStatus() == OrderStatus::Canceled);
    assert(order.getRemainingQuantity() == 6);

    std::cout << "test CancelPartiallyFilledOrder(): PASSED\n";
}

void testCancelInvalidFilledOrder() {
  
    Order order(16, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);
    bool exceptionThrown = false;

    order.execute(10);

    try {
        order.cancel();
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(order.getStatus() == OrderStatus::Filled);
    assert(order.getRemainingQuantity() == 0);

    std::cout << "test CancelInvalidFilledOrder(): PASSED\n";
}

void testCancelInvalidCanceledOrder() {

    Order order(17, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);
    bool exceptionThrown = false;

    order.cancel();

    try {
        order.cancel();
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(order.getStatus() == OrderStatus::Canceled);
    assert(order.getRemainingQuantity() == 10);

    std::cout << "test CancelInvalidCanceledOrder(): PASSED\n";
}

// ID:

void testConstructorInvalidZeroID() {

    bool exceptionThrown = false;

    try {
        Order order(0, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test ConstructorInvalidZeroID(): PASSED\n";
}

void testConstructorInvalidNegativeID() {

    bool exceptionThrown = false;

    try {
        Order order(-5, Side::Buy, OrderType::Limit, std::optional<Price>{12500}, 10);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test ConstructorInvalidNegativeID(): PASSED\n";
}

