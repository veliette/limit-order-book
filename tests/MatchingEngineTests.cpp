#include "MatchingEngine.hpp"

#include <cassert>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

class MatchingEngineTestAccess {
public:
    static void setNextFifoPriority(MatchingEngine& engine, FifoPriority priority) {
        engine.nextFifoPriority = priority;
    }

    static bool hasInterruptedOrder(const MatchingEngine& engine, OrderID id) {
        return engine.interruptedOrders.find(id) != engine.interruptedOrders.end();
    }

    static std::size_t getFailedAttempts(const MatchingEngine& engine, OrderID id) {
        auto it = engine.interruptedOrders.find(id);

        assert(it != engine.interruptedOrders.end());

        return it->second.failedAttempts;
    }

    static FifoPriority getNextFifoPriority(const MatchingEngine& engine) {
        return engine.nextFifoPriority;
    }

    static std::optional<FifoPriority> getInterruptedOrderPriority(const MatchingEngine& engine, OrderID id) {
        auto it = engine.interruptedOrders.find(id);

        assert(it != engine.interruptedOrders.end());

        return it->second.order.getFifoPriority();
    }

    static bool isInterruptedOrderBlocked(const MatchingEngine& engine, OrderID id) {
        auto it = engine.interruptedOrders.find(id);

        assert(it != engine.interruptedOrders.end());

        return it->second.blocked;
    }
};

// Execute():
void testMultiplePartialExecutions();
void testFinalExecutionAfterPartialExecutions();
void testExecuteZeroQuantity();
void testExecuteExceedingRemainingQuantity();
// ProcessOrder():
//   Basic matching:
void testBuyLimitMatchesSellLimit();
void testSellLimitMatchesBuyLimit();
void testBuyMarketMatchesSellLimit();
void testSellMarketMatchesBuyLimit();
//   Price and quantity:
void testPartialExecution();
void testIncomingOrderMatchesMultipleRestingOrders();
void testRemainingLimitOrderRestsInOrderBook();
void testMarketOrderRemainderIsCanceled();
void testMarketOrderWithoutLiquidityIsCanceled();
//   Trade correctness:
void testTradePriceUsesRestingOrderPrice();
void testTradeIDsAreCorrect();
void testMultipleTradesAreStoredInOrder();
void testGetTradesForOrderWithMultipleTrades();
void testGetTradesForOrderWithoutTrades();
void testGetTradesForNonexistentOrder();
//   Invalid orders:
void testFilledOrderCannotBeProcessed();
void testCanceledOrderCannotBeProcessed();
void testZeroRemainingQuantityCannotBeProcessed();
//   OrderBook behavior:
void testFullyFilledRestingOrderIsRemoved();
void testPartiallyFilledRestingOrderRemainsInBook();
//   Edge cases:
void testNoMatchWhenBuyLimitBelowBestAsk();
void testNoMatchWhenSellLimitAboveBestBid();
void testBuyLimitMatchesBestAskFirst();
void testSellLimitMatchesBestBidFirst();
void testFIFOWhenMultipleOrdersHaveSamePrice();
void testIncomingOrderFullyFilledAcrossMultipleLevels();
//   ID:
void testProcessOrderUniqueID();
void testProcessOrderDuplicateID();
void testProcessOrderDuplicateIDAfterMarketOrder();
//   InterruptedOrders:
void testInterruptedOrderIsRegistered();
void testInterruptedOrderRecovery();
void testInterruptedOrderRecoveryAfterConfirmedExecution();
void testInterruptedOrderGetsBlockedAfterThreeFailures();
void testUnblockInterruptedOrder();
void testUnblockInterruptedOrderInvalidCases();
void testInterruptedOrderPreservesFifoPriority();
//    Sequence:
void testSequentialOrdersPreserveCumulativeState();

int main() {

    // Test Execute():

    testMultiplePartialExecutions();
    testFinalExecutionAfterPartialExecutions();
    testExecuteZeroQuantity();
    testExecuteExceedingRemainingQuantity();

    // Test ProcessOrder():

    //   Basic matching:

    testBuyLimitMatchesSellLimit();
    testSellLimitMatchesBuyLimit();
    testBuyMarketMatchesSellLimit();
    testSellMarketMatchesBuyLimit();

    //   Price and quantity:

    testPartialExecution();
    testIncomingOrderMatchesMultipleRestingOrders();
    testRemainingLimitOrderRestsInOrderBook();
    testMarketOrderRemainderIsCanceled();
    testMarketOrderWithoutLiquidityIsCanceled();

    //   Trade correctness:

    testTradePriceUsesRestingOrderPrice();
    testTradeIDsAreCorrect();
    testMultipleTradesAreStoredInOrder();
    testGetTradesForOrderWithMultipleTrades();
    testGetTradesForOrderWithoutTrades();
    testGetTradesForNonexistentOrder();

    //   Invalid orders:

    testFilledOrderCannotBeProcessed();
    testCanceledOrderCannotBeProcessed();
    testZeroRemainingQuantityCannotBeProcessed();

    //   OrderBook behavior:

    testFullyFilledRestingOrderIsRemoved();
    testPartiallyFilledRestingOrderRemainsInBook();

    //   Edge cases:

    testNoMatchWhenBuyLimitBelowBestAsk();
    testNoMatchWhenSellLimitAboveBestBid();
    testBuyLimitMatchesBestAskFirst();
    testSellLimitMatchesBestBidFirst();
    testFIFOWhenMultipleOrdersHaveSamePrice();
    testIncomingOrderFullyFilledAcrossMultipleLevels();

    //   ID:

    testProcessOrderUniqueID();
    testProcessOrderDuplicateID();
    testProcessOrderDuplicateIDAfterMarketOrder();

    //   InterruptedOrders:

    testInterruptedOrderIsRegistered();
    testInterruptedOrderRecovery();
    testInterruptedOrderRecoveryAfterConfirmedExecution();
    testInterruptedOrderGetsBlockedAfterThreeFailures();
    testUnblockInterruptedOrder();
    testUnblockInterruptedOrderInvalidCases();
    testInterruptedOrderPreservesFifoPriority();

    //    Sequence:

    testSequentialOrdersPreserveCumulativeState();

    return 0;
}

void testMultiplePartialExecutions() {
    Order order(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 100);

    order.execute(30);

    assert(order.getRemainingQuantity() == 70);
    assert(order.getStatus() == OrderStatus::PartiallyFilled);

    order.execute(20);

    assert(order.getRemainingQuantity() == 50);
    assert(order.getStatus() == OrderStatus::PartiallyFilled);

    std::cout << "test MultiplePartialExecutions(): PASSED\n";
}

void testFinalExecutionAfterPartialExecutions() {
    Order order(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 100);

    order.execute(30);
    order.execute(20);
    order.execute(50);

    assert(order.getRemainingQuantity() == 0);
    assert(order.getStatus() == OrderStatus::Filled);

    std::cout << "test FinalExecutionAfterPartialExecutions(): PASSED\n";
}

void testExecuteZeroQuantity() {
    Order order(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 100);

    bool exceptionThrown = false;

    try {
        order.execute(0);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(order.getRemainingQuantity() == 100);
    assert(order.getStatus() == OrderStatus::Original);

    std::cout << "test ExecuteZeroQuantity(): PASSED\n";
}

void testExecuteExceedingRemainingQuantity() {
    Order order(4, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 100);

    order.execute(60);

    bool exceptionThrown = false;

    try {
        order.execute(50);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(order.getRemainingQuantity() == 40);
    assert(order.getStatus() == OrderStatus::PartiallyFilled);

    std::cout << "test ExecuteExceedingRemainingQuantity(): PASSED\n";
}

// ProcessOrder():

//   Basic matching:

void testBuyLimitMatchesSellLimit() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 50);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 50);

    engine.processOrder(sell);
    engine.processOrder(buy);

    assert(book.getBestAsk() == nullptr);
    assert(book.getBestBid() == nullptr);

    assert(engine.getTrades().size() == 1);
    assert(engine.getTrades()[0].getQuantity() == 50);

    std::cout << "test BuyLimitMatchesSellLimit(): PASSED\n";
}

void testSellLimitMatchesBuyLimit() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy(1, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 50);
    Order sell(2, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 50);

    engine.processOrder(buy);
    engine.processOrder(sell);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    assert(engine.getTrades().size() == 1);
    assert(engine.getTrades()[0].getQuantity() == 50);

    std::cout << "test SellLimitMatchesBuyLimit(): PASSED\n";
}

void testBuyMarketMatchesSellLimit() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 50);
    Order buy(2, Side::Buy, OrderType::Market, std::nullopt, 50);

    engine.processOrder(sell);
    engine.processOrder(buy);

    assert(book.getBestAsk() == nullptr);
    assert(engine.getTrades().size() == 1);
    assert(engine.getTrades()[0].getQuantity() == 50);

    std::cout << "test BuyMarketMatchesSellLimit(): PASSED\n";
}

void testSellMarketMatchesBuyLimit() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);
    Order sell(2, Side::Sell, OrderType::Market, std::nullopt, 50);

    engine.processOrder(buy);
    engine.processOrder(sell);

    assert(book.getBestBid() == nullptr);
    assert(engine.getTrades().size() == 1);
    assert(engine.getTrades()[0].getQuantity() == 50);

    std::cout << "test SellMarketMatchesBuyLimit(): PASSED\n";
}

//   Price and quantity:

void testPartialExecution() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 100);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 40);

    engine.processOrder(sell);
    engine.processOrder(buy);

    assert(book.getBestAsk() != nullptr);
    assert(book.getBestAsk()->getRemainingQuantity() == 60);
    assert(book.getBestAsk()->getStatus() == OrderStatus::PartiallyFilled);

    assert(engine.getTrades().size() == 1);
    assert(engine.getTrades()[0].getQuantity() == 40);

    std::cout << "test PartialExecution(): PASSED\n";
}

void testIncomingOrderMatchesMultipleRestingOrders() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell1(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 20);
    Order sell2(2, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 30);
    Order buy(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    engine.processOrder(sell1);
    engine.processOrder(sell2);
    engine.processOrder(buy);

    assert(engine.getTrades().size() == 2);
    assert(engine.getTrades()[0].getQuantity() == 20);
    assert(engine.getTrades()[1].getQuantity() == 30);

    assert(book.getBestAsk() == nullptr);

    std::cout << "test IncomingOrderMatchesMultipleRestingOrders(): PASSED\n";
}

void testRemainingLimitOrderRestsInOrderBook() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 30);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    engine.processOrder(sell);
    engine.processOrder(buy);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestBid()->getID() == 2);
    assert(book.getBestBid()->getRemainingQuantity() == 20);
    assert(book.getBestBid()->getStatus() == OrderStatus::PartiallyFilled);

    std::cout << "test RemainingLimitOrderRestsInOrderBook(): PASSED\n";
}

void testMarketOrderRemainderIsCanceled() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 30);
    Order buy(2, Side::Buy, OrderType::Market, std::nullopt, 50);

    engine.processOrder(sell);
    engine.processOrder(buy);

    assert(book.getBestAsk() == nullptr);
    assert(book.getBestBid() == nullptr);

    assert(engine.getTrades().size() == 1);
    assert(engine.getTrades()[0].getQuantity() == 30);

    std::cout << "test MarketOrderRemainderIsCanceled(): PASSED\n";
}

void testMarketOrderWithoutLiquidityIsCanceled() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy(1, Side::Buy, OrderType::Market, std::nullopt, 50);

    ProcessOrderResult result = engine.processOrder(buy);

    assert(result.status == ProcessingStatus::Completed);

    assert(result.order.getID() == 1);
    assert(result.order.getStatus() == OrderStatus::Canceled);
    assert(result.order.getRemainingQuantity() == 50);

    assert(engine.getTrades().empty());

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);
    assert(book.findOrder(1) == nullptr);

    std::cout << "test MarketOrderWithoutLiquidityIsCanceled(): PASSED\n";
}

//   Trade correctness:

void testTradePriceUsesRestingOrderPrice() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 50);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{120}, 50);

    engine.processOrder(sell);
    engine.processOrder(buy);

    assert(engine.getTrades().size() == 1);
    assert(engine.getTrades()[0].getPrice() == 100);

    std::cout << "test TradePriceUsesRestingOrderPrice(): PASSED\n";
}

void testTradeIDsAreCorrect() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 50);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    engine.processOrder(sell);
    engine.processOrder(buy);

    assert(engine.getTrades()[0].getBuyOrderID() == 2);
    assert(engine.getTrades()[0].getSellOrderID() == 1);

    std::cout << "test TradeIDsAreCorrect(): PASSED\n";
}

void testMultipleTradesAreStoredInOrder() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell1(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 20);
    Order sell2(2, Side::Sell, OrderType::Limit, std::optional<Price>{105}, 30);
    Order buy(3, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 50);

    engine.processOrder(sell1);
    engine.processOrder(sell2);
    engine.processOrder(buy);

    assert(engine.getTrades().size() == 2);
    assert(engine.getTrades()[0].getPrice() == 100);
    assert(engine.getTrades()[1].getPrice() == 105);

    std::cout << "test MultipleTradesAreStoredInOrder(): PASSED\n";
}

void testGetTradesForOrderWithMultipleTrades() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell1(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 20);
    Order sell2(2, Side::Sell, OrderType::Limit, std::optional<Price>{105}, 30);
    Order buy(3, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 50);

    engine.processOrder(sell1);
    engine.processOrder(sell2);
    engine.processOrder(buy);

    auto buyTrades = engine.getTradesForOrder(buy.getID());
    auto sell1Trades = engine.getTradesForOrder(sell1.getID());
    auto sell2Trades = engine.getTradesForOrder(sell2.getID());

    assert(buyTrades.has_value());
    assert(sell1Trades.has_value());
    assert(sell2Trades.has_value());

    assert(buyTrades->size() == 2);
    assert((*buyTrades)[0] == 0);
    assert((*buyTrades)[1] == 1);

    assert(sell1Trades->size() == 1);
    assert((*sell1Trades)[0] == 0);

    assert(sell2Trades->size() == 1);
    assert((*sell2Trades)[0] == 1);

    std::cout << "test GetTradesForOrderWithMultipleTrades(): PASSED\n";
}

void testGetTradesForOrderWithoutTrades() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 20);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{90}, 10);

    engine.processOrder(sell);
    engine.processOrder(buy);

    auto buyTrades = engine.getTradesForOrder(buy.getID());

    assert(buyTrades.has_value());
    assert(buyTrades->empty());

    std::cout << "test GetTradesForOrderWithoutTrades(): PASSED\n";
}

void testGetTradesForNonexistentOrder() {
    OrderBook book;
    MatchingEngine engine(book);

    auto trades = engine.getTradesForOrder(999);

    assert(!trades.has_value());

    std::cout << "test GetTradesForNonexistentOrder(): PASSED\n";
}

//   Invalid orders:

void testFilledOrderCannotBeProcessed() {
    OrderBook book;
    MatchingEngine engine(book);

    Order order(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    order.execute(10);

    bool exceptionThrown = false;

    try {
        engine.processOrder(order);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(engine.getTrades().empty());

    std::cout << "test FilledOrderCannotBeProcessed(): PASSED\n";
}

void testCanceledOrderCannotBeProcessed() {
    OrderBook book;
    MatchingEngine engine(book);

    Order order(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    order.cancel();

    bool exceptionThrown = false;

    try {
        engine.processOrder(order);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(engine.getTrades().empty());

    std::cout << "test CanceledOrderCannotBeProcessed(): PASSED\n";
}

void testZeroRemainingQuantityCannotBeProcessed() {
    OrderBook book;
    MatchingEngine engine(book);

    Order order(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    order.execute(10);

    bool exceptionThrown = false;

    try {
        engine.processOrder(order);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "test ZeroRemainingQuantityCannotBeProcessed(): PASSED\n";
}

//   OrderBook behavior:

void testFullyFilledRestingOrderIsRemoved() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 50);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    engine.processOrder(sell);
    engine.processOrder(buy);

    assert(book.findOrder(1) == nullptr);

    std::cout << "test FullyFilledRestingOrderIsRemoved(): PASSED\n";
}

void testPartiallyFilledRestingOrderRemainsInBook() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 100);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 40);

    engine.processOrder(sell);
    engine.processOrder(buy);

    const Order* remaining = book.findOrder(1);

    assert(remaining != nullptr);
    assert(remaining->getRemainingQuantity() == 60);
    assert(remaining->getStatus() == OrderStatus::PartiallyFilled);

    std::cout << "test PartiallyFilledRestingOrderRemainsInBook(): PASSED\n";
}

//   Edge cases:

void testNoMatchWhenBuyLimitBelowBestAsk() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{110}, 50);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    engine.processOrder(sell);
    engine.processOrder(buy);

    const Order *found1 = book.findOrder(1);
    const Order *found2 = book.findOrder(2);

    assert(found1 != nullptr);
    assert(found2 != nullptr);

    assert(engine.getTrades().empty());

    assert(found1->getRemainingQuantity() == 50);
    assert(found2->getRemainingQuantity() == 50);
    assert(found1->getStatus() == OrderStatus::Original);
    assert(found2->getStatus() == OrderStatus::Original);
    assert(found1->getPrice().value() == 110);
    assert(found2->getPrice().value() == 100);

    std::cout << "test NoMatchWhenBuyLimitBelowBestAsk(): PASSED\n";
}

void testNoMatchWhenSellLimitAboveBestBid() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);
    Order sell(2, Side::Sell, OrderType::Limit, std::optional<Price>{110}, 50);

    engine.processOrder(buy);
    engine.processOrder(sell);

    const Order *found1 = book.findOrder(1);
    const Order *found2 = book.findOrder(2);

    assert(found1 != nullptr);
    assert(found2 != nullptr);

    assert(engine.getTrades().empty());

    assert(found1->getRemainingQuantity() == 50);
    assert(found2->getRemainingQuantity() == 50);
    assert(found1->getStatus() == OrderStatus::Original);
    assert(found2->getStatus() == OrderStatus::Original);
    assert(found1->getPrice().value() == 100);
    assert(found2->getPrice().value() == 110);

    std::cout << "test NoMatchWhenSellLimitAboveBestBid(): PASSED\n";
}

void testBuyLimitMatchesBestAskFirst() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell1(1, Side::Sell, OrderType::Limit, std::optional<Price>{110}, 30);
    Order sell2(2, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 40);
    Order buy(3, Side::Buy, OrderType::Limit, std::optional<Price>{120}, 50);

    engine.processOrder(sell1);
    engine.processOrder(sell2);
    engine.processOrder(buy);

    const Order *found1 = book.findOrder(1);
    const Order *found2 = book.findOrder(2);
    const Order *found3 = book.findOrder(3);

    assert(found1 != nullptr);
    assert(found2 == nullptr);
    assert(found3 == nullptr);

    assert(found1->getRemainingQuantity() == 20);
    assert(found1->getStatus() == OrderStatus::PartiallyFilled);
    assert(found1->getPrice().value() == 110);

    const std::vector<Trade>& trades = engine.getTrades();

    assert(trades.size() == 2);

    assert(trades[0].getBuyOrderID() == 3);
    assert(trades[0].getSellOrderID() == 2);
    assert(trades[0].getPrice() == 100);
    assert(trades[0].getQuantity() == 40);

    assert(trades[1].getBuyOrderID() == 3);
    assert(trades[1].getSellOrderID() == 1);
    assert(trades[1].getPrice() == 110);
    assert(trades[1].getQuantity() == 10);

    std::cout << "test BuyLimitMatchesBestAskFirst(): PASSED\n";
}

void testSellLimitMatchesBestBidFirst() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy1(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 30);
    Order buy2(2, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 40);
    Order sell(3, Side::Sell, OrderType::Limit, std::optional<Price>{90}, 50);

    engine.processOrder(buy1);
    engine.processOrder(buy2);
    engine.processOrder(sell);

    const Order *found1 = book.findOrder(1);
    const Order *found2 = book.findOrder(2);
    const Order *found3 = book.findOrder(3);

    assert(found1 != nullptr);
    assert(found2 == nullptr);
    assert(found3 == nullptr);

    assert(found1->getRemainingQuantity() == 20);
    assert(found1->getStatus() == OrderStatus::PartiallyFilled);
    assert(found1->getPrice().value() == 100);

    const std::vector<Trade>& trades = engine.getTrades();

    assert(trades.size() == 2);

    assert(trades[0].getBuyOrderID() == 2);
    assert(trades[0].getSellOrderID() == 3);
    assert(trades[0].getPrice() == 110);
    assert(trades[0].getQuantity() == 40);

    assert(trades[1].getBuyOrderID() == 1);
    assert(trades[1].getSellOrderID() == 3);
    assert(trades[1].getPrice() == 100);
    assert(trades[1].getQuantity() == 10);

    std::cout << "test SellLimitMatchesBestBidFirst(): PASSED\n";
}

void testFIFOWhenMultipleOrdersHaveSamePrice() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell1(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 20);
    Order sell2(2, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 30);
    Order sell3(3, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 40);
    Order buy(4, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 35);

    engine.processOrder(sell1);
    engine.processOrder(sell2);
    engine.processOrder(sell3);
    engine.processOrder(buy);

    const Order *found1 = book.findOrder(1);
    const Order *found2 = book.findOrder(2);
    const Order *found3 = book.findOrder(3);
    const Order *found4 = book.findOrder(4);

    assert(found1 == nullptr);
    assert(found2 != nullptr);
    assert(found3 != nullptr);
    assert(found4 == nullptr);

    assert(found2->getOriginalQuantity() == 30);
    assert(found2->getRemainingQuantity() == 15);
    assert(found2->getStatus() == OrderStatus::PartiallyFilled);
    assert(found2->getPrice().value() == 100);

    assert(found3->getOriginalQuantity() == 40);
    assert(found3->getRemainingQuantity() == 40);
    assert(found3->getStatus() == OrderStatus::Original);
    assert(found3->getPrice().value() == 100);

    const std::vector<Trade>& trades = engine.getTrades();

    assert(trades.size() == 2);

    assert(trades[0].getBuyOrderID() == 4);
    assert(trades[0].getSellOrderID() == 1);
    assert(trades[0].getPrice() == 100);
    assert(trades[0].getQuantity() == 20);

    assert(trades[1].getBuyOrderID() == 4);
    assert(trades[1].getSellOrderID() == 2);
    assert(trades[1].getPrice() == 100);
    assert(trades[1].getQuantity() == 15);

    std::cout << "test FIFOWhenMultipleOrdersHaveSamePrice(): PASSED\n";
}

void testIncomingOrderFullyFilledAcrossMultipleLevels() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell1(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 20);
    Order sell2(2, Side::Sell, OrderType::Limit, std::optional<Price>{105}, 30);
    Order sell3(3, Side::Sell, OrderType::Limit, std::optional<Price>{110}, 40);
    Order buy(4, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 70);

    engine.processOrder(sell1);
    engine.processOrder(sell2);
    engine.processOrder(sell3);
    engine.processOrder(buy);

    const Order *found1 = book.findOrder(1);
    const Order *found2 = book.findOrder(2);
    const Order *found3 = book.findOrder(3);
    const Order *found4 = book.findOrder(4);

    assert(found1 == nullptr);
    assert(found2 == nullptr);
    assert(found3 != nullptr);
    assert(found4 == nullptr);

    assert(found3->getOriginalQuantity() == 40);
    assert(found3->getRemainingQuantity() == 20);
    assert(found3->getStatus() == OrderStatus::PartiallyFilled);
    assert(found3->getPrice().value() == 110);

    const std::vector<Trade>& trades = engine.getTrades();

    assert(trades.size() == 3);

    assert(trades[0].getBuyOrderID() == 4);
    assert(trades[0].getSellOrderID() == 1);
    assert(trades[0].getPrice() == 100);
    assert(trades[0].getQuantity() == 20);

    assert(trades[1].getBuyOrderID() == 4);
    assert(trades[1].getSellOrderID() == 2);
    assert(trades[1].getPrice() == 105);
    assert(trades[1].getQuantity() == 30);

    assert(trades[2].getBuyOrderID() == 4);
    assert(trades[2].getSellOrderID() == 3);
    assert(trades[2].getPrice() == 110);
    assert(trades[2].getQuantity() == 20);

    std::cout << "test IncomingOrderFullyFilledAcrossMultipleLevels(): PASSED\n";
}

//   ID:

void testProcessOrderUniqueID() {
    OrderBook book;
    MatchingEngine engine(book);

    Order order(100, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10);

    engine.processOrder(order);

    const Order *found = book.findOrder(order.getID());

    assert(found != nullptr);
    assert(found->getStatus() == OrderStatus::Original);
    assert(found->getID() == 100);
    assert(found->getSide() == Side::Sell);
    assert(found->getType() == OrderType::Limit);
    assert(found->getPrice().value() == 100);
    assert(found->getOriginalQuantity() == 10);
    assert(found->getRemainingQuantity() == 10);

    std::cout << "test ProcessOrderUniqueID(): PASSED\n";
}

void testProcessOrderDuplicateID() {
    OrderBook book;
    MatchingEngine engine(book);

    Order order1(100, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(100, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);

    engine.processOrder(order1);

    bool exceptionThrown = false;

    try {
        engine.processOrder(order2);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(book.findOrder(100)->getSide() == Side::Sell);

    std::cout << "test ProcessOrderDuplicateID(): PASSED\n";
}

void testProcessOrderDuplicateIDAfterMarketOrder() {
    OrderBook book;
    MatchingEngine engine(book);

    Order order1(100, Side::Sell, OrderType::Market, std::nullopt, 10);
    Order order2(100, Side::Buy, OrderType::Market, std::nullopt, 10);

    engine.processOrder(order1);

    assert(book.findOrder(100) == nullptr);

    bool exceptionThrown = false;

    try {
        engine.processOrder(order2);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(book.findOrder(100) == nullptr);

    std::cout << "test ProcessOrderDuplicateIDAfterMarketOrder(): PASSED\n";
}

//   InterruptedOrders:

void testInterruptedOrderIsRegistered() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    MatchingEngineTestAccess::setNextFifoPriority(engine, std::numeric_limits<FifoPriority>::max());

    ProcessOrderResult result = engine.processOrder(buy);

    assert(result.status == ProcessingStatus::Failed);
    assert(MatchingEngineTestAccess::hasInterruptedOrder(engine, 1));
    assert(MatchingEngineTestAccess::getFailedAttempts(engine, 1) == 0);

    std::cout << "test InterruptedOrderIsRegistered(): PASSED\n";
}

void testInterruptedOrderRecovery() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    MatchingEngineTestAccess::setNextFifoPriority(engine, std::numeric_limits<FifoPriority>::max());

    ProcessOrderResult initialResult = engine.processOrder(buy);

    assert(!MatchingEngineTestAccess::getInterruptedOrderPriority(engine, 1).has_value());

    assert(initialResult.status == ProcessingStatus::Failed);
    assert(MatchingEngineTestAccess::hasInterruptedOrder(engine, 1));
    assert(MatchingEngineTestAccess::getFailedAttempts(engine, 1) == 0);

    MatchingEngineTestAccess::setNextFifoPriority(engine, 1);

    ProcessOrderResult recoveryResult = engine.resumeInterruptedOrder(1);

    assert(recoveryResult.status == ProcessingStatus::Completed);
    assert(!MatchingEngineTestAccess::hasInterruptedOrder(engine, 1));
    assert(MatchingEngineTestAccess::getNextFifoPriority(engine) == 2);

    assert(recoveryResult.order.getID() == 1);
    assert(recoveryResult.order.getStatus() == OrderStatus::Original);
    assert(recoveryResult.order.getRemainingQuantity() == 50);

    assert(book.getBestAsk() == nullptr);
    assert(book.getBestBid() != nullptr);

    assert(book.getBestBid()->getID() == 1);
    assert(book.getBestBid()->getStatus() == OrderStatus::Original);
    assert(book.getBestBid()->getRemainingQuantity() == 50);

    assert(engine.getTrades().empty());

    std::cout << "test InterruptedOrderRecovery(): PASSED\n";
}

void testInterruptedOrderRecoveryAfterConfirmedExecution() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 20);
    Order buy(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    // Insert the resting order using a valid FIFO priority.
    ProcessOrderResult sellResult = engine.processOrder(sell);

    assert(sellResult.status == ProcessingStatus::Completed);
    assert(book.getBestAsk() != nullptr);
    assert(book.getBestAsk()->getID() == 1);

    // Force a failure when the incoming order tries to rest its remainder.
    MatchingEngineTestAccess::setNextFifoPriority(
        engine,
        std::numeric_limits<FifoPriority>::max()
    );

    ProcessOrderResult initialResult = engine.processOrder(buy);

    // One execution must be preserved despite the subsequent failure.
    assert(initialResult.status == ProcessingStatus::PartiallyProcessed);
    assert(initialResult.order.getID() == 2);
    assert(initialResult.order.getRemainingQuantity() == 30);
    assert(initialResult.order.getStatus() == OrderStatus::PartiallyFilled);

    assert(initialResult.confirmedTrades.size() == 1);
    assert(initialResult.confirmedTrades[0] == 0);

    assert(engine.getTrades().size() == 1);
    assert(engine.getTrades()[0].getBuyOrderID() == 2);
    assert(engine.getTrades()[0].getSellOrderID() == 1);
    assert(engine.getTrades()[0].getQuantity() == 20);
    assert(engine.getTrades()[0].getPrice() == 100);

    assert(MatchingEngineTestAccess::hasInterruptedOrder(engine, 2));
    assert(!MatchingEngineTestAccess::getInterruptedOrderPriority(engine, 2).has_value());

    assert(book.findOrder(1) == nullptr);
    assert(book.findOrder(2) == nullptr);

    // Restore a valid priority and resume the interrupted order.
    MatchingEngineTestAccess::setNextFifoPriority(engine, 2);

    ProcessOrderResult recoveryResult = engine.resumeInterruptedOrder(2);

    assert(recoveryResult.status == ProcessingStatus::Completed);
    assert(recoveryResult.order.getID() == 2);
    assert(recoveryResult.order.getRemainingQuantity() == 30);
    assert(recoveryResult.order.getStatus() == OrderStatus::PartiallyFilled);

    assert(recoveryResult.confirmedTrades.empty());

    assert(!MatchingEngineTestAccess::hasInterruptedOrder(engine, 2));

    // The previously confirmed trade must not be duplicated.
    assert(engine.getTrades().size() == 1);

    const Order* restingBuy = book.findOrder(2);

    assert(restingBuy != nullptr);
    assert(restingBuy->getRemainingQuantity() == 30);
    assert(restingBuy->getStatus() == OrderStatus::PartiallyFilled);

    assert(book.getBestAsk() == nullptr);
    assert(book.getBestBid() != nullptr);
    assert(book.getBestBid()->getID() == 2);

    // Both orders must retain their trade history.
    auto buyTrades = engine.getTradesForOrder(2);
    auto sellTrades = engine.getTradesForOrder(1);

    assert(buyTrades.has_value());
    assert(sellTrades.has_value());

    assert(buyTrades->size() == 1);
    assert((*buyTrades)[0] == 0);

    assert(sellTrades->size() == 1);
    assert((*sellTrades)[0] == 0);

    std::cout << "test InterruptedOrderRecoveryAfterConfirmedExecution(): PASSED\n";
}

void testInterruptedOrderGetsBlockedAfterThreeFailures() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    MatchingEngineTestAccess::setNextFifoPriority(engine, std::numeric_limits<FifoPriority>::max());

    ProcessOrderResult initialResult = engine.processOrder(buy);

    assert(initialResult.status == ProcessingStatus::Failed);
    assert(MatchingEngineTestAccess::hasInterruptedOrder(engine, 1));
    assert(MatchingEngineTestAccess::getFailedAttempts(engine, 1) == 0);
    assert(!MatchingEngineTestAccess::isInterruptedOrderBlocked(engine, 1));

    ProcessOrderResult firstAttempt = engine.resumeInterruptedOrder(1);

    assert(firstAttempt.status == ProcessingStatus::Failed);
    assert(MatchingEngineTestAccess::getFailedAttempts(engine, 1) == 1);
    assert(!MatchingEngineTestAccess::isInterruptedOrderBlocked(engine, 1));

    ProcessOrderResult secondAttempt = engine.resumeInterruptedOrder(1);

    assert(secondAttempt.status == ProcessingStatus::Failed);
    assert(MatchingEngineTestAccess::getFailedAttempts(engine, 1) == 2);
    assert(!MatchingEngineTestAccess::isInterruptedOrderBlocked(engine, 1));

    ProcessOrderResult thirdAttempt = engine.resumeInterruptedOrder(1);

    assert(thirdAttempt.status == ProcessingStatus::Failed);
    assert(MatchingEngineTestAccess::getFailedAttempts(engine, 1) == 3);
    assert(MatchingEngineTestAccess::isInterruptedOrderBlocked(engine, 1));

    bool exceptionThrown = false;

    try {
        engine.resumeInterruptedOrder(1);
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(MatchingEngineTestAccess::getFailedAttempts(engine, 1) == 3);

    std::cout << "test InterruptedOrderGetsBlockedAfterThreeFailures(): PASSED\n";
}

void testUnblockInterruptedOrder() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    MatchingEngineTestAccess::setNextFifoPriority(engine, std::numeric_limits<FifoPriority>::max());

    engine.processOrder(buy);

    engine.resumeInterruptedOrder(1);
    engine.resumeInterruptedOrder(1);
    engine.resumeInterruptedOrder(1);

    assert(MatchingEngineTestAccess::getFailedAttempts(engine, 1) == 3);
    assert(MatchingEngineTestAccess::isInterruptedOrderBlocked(engine, 1));

    bool unblocked = engine.unblockInterruptedOrder(1);

    assert(unblocked);

    assert(MatchingEngineTestAccess::hasInterruptedOrder(engine, 1));
    assert(MatchingEngineTestAccess::getFailedAttempts(engine, 1) == 0);
    assert(!MatchingEngineTestAccess::isInterruptedOrderBlocked(engine, 1));

    MatchingEngineTestAccess::setNextFifoPriority(engine, 1);

    ProcessOrderResult recoveryResult = engine.resumeInterruptedOrder(1);

    assert(recoveryResult.status == ProcessingStatus::Completed);

    assert(!MatchingEngineTestAccess::hasInterruptedOrder(engine, 1));

    assert(book.getBestBid() != nullptr);
    assert(book.getBestBid()->getID() == 1);
    assert(book.getBestBid()->getRemainingQuantity() == 50);

    std::cout << "test UnblockInterruptedOrder(): PASSED\n";
}

void testUnblockInterruptedOrderInvalidCases() {
    OrderBook book;
    MatchingEngine engine(book);

    assert(!engine.unblockInterruptedOrder(999));

    Order buy(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    MatchingEngineTestAccess::setNextFifoPriority(engine, std::numeric_limits<FifoPriority>::max());

    engine.processOrder(buy);

    assert(MatchingEngineTestAccess::hasInterruptedOrder(engine, 1));
    assert(!MatchingEngineTestAccess::isInterruptedOrderBlocked(engine, 1));
    assert(!engine.unblockInterruptedOrder(1));

    std::cout << "test UnblockInterruptedOrderInvalidCases(): PASSED\n";
}

void testInterruptedOrderPreservesFifoPriority() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy1(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);
    Order buy2(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);
    Order buy3(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 50);

    ProcessOrderResult first = engine.processOrder(buy1);

    assert(first.order.getID() == 1);
    assert(first.status == ProcessingStatus::Completed);
    assert(first.order.getFifoPriority() == 1);

    MatchingEngineTestAccess::setNextFifoPriority(engine, 1);

    ProcessOrderResult second = engine.processOrder(buy2);

    assert(MatchingEngineTestAccess::hasInterruptedOrder(engine, 2));
    assert(!MatchingEngineTestAccess::isInterruptedOrderBlocked(engine, 2));
    assert(second.order.getID() == 2);
    assert(second.status == ProcessingStatus::Failed);
    assert(second.order.getFifoPriority() == 1);
    assert(MatchingEngineTestAccess::getInterruptedOrderPriority(engine, 2).value() == 1);

    book.removeOrder(buy1.getID());

    ProcessOrderResult third = engine.processOrder(buy3);

    assert(third.order.getID() == 3);
    assert(third.status == ProcessingStatus::Completed);
    assert(third.order.getFifoPriority() == 2);

    ProcessOrderResult secondRecovery = engine.resumeInterruptedOrder(buy2.getID());

    assert(!MatchingEngineTestAccess::hasInterruptedOrder(engine, 2));
    assert(secondRecovery.order.getID() == 2);
    assert(secondRecovery.status == ProcessingStatus::Completed);
    assert(secondRecovery.order.getFifoPriority() == 1);

    assert(book.findOrder(3) != nullptr);
    assert(book.findOrder(2) != nullptr);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestBid()->getID() == 2);
    assert(book.getBestBid()->getFifoPriority() == 1);

    std::cout << "test InterruptedOrderPreservesFifoPriority(): PASSED\n";
}

//    Sequence:

void testSequentialOrdersPreserveCumulativeState() {
    OrderBook book;
    MatchingEngine engine(book);

    Order sell1(1, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 50);
    Order sell2(2, Side::Sell, OrderType::Limit, std::optional<Price>{101}, 40);
    Order buy1(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 30);
    Order buy2(4, Side::Buy, OrderType::Limit, std::optional<Price>{101}, 50);

    engine.processOrder(sell1);
    engine.processOrder(sell2);

    ProcessOrderResult first = engine.processOrder(buy1);

    assert(first.status == ProcessingStatus::Completed);
    assert(first.confirmedTrades.size() == 1);

    auto firstTradePtr = engine.getTradeByID(first.confirmedTrades[0]);

    assert(firstTradePtr != nullptr);

    Trade firstTrade = *firstTradePtr;

    assert(firstTrade.getBuyOrderID() == 3);
    assert(firstTrade.getSellOrderID() == 1);
    assert(firstTrade.getPrice() == 100);
    assert(firstTrade.getQuantity() == 30);

    ProcessOrderResult second = engine.processOrder(buy2);

    assert(second.status == ProcessingStatus::Completed);
    assert(second.confirmedTrades.size() == 2);

    auto secondTrade1Ptr = engine.getTradeByID(second.confirmedTrades[0]);
    auto secondTrade2Ptr = engine.getTradeByID(second.confirmedTrades[1]);

    assert(secondTrade1Ptr != nullptr);
    assert(secondTrade2Ptr != nullptr);

    Trade secondTrade1 = *secondTrade1Ptr;
    Trade secondTrade2 = *secondTrade2Ptr;

    assert(secondTrade1.getBuyOrderID() == 4);
    assert(secondTrade1.getSellOrderID() == 1);
    assert(secondTrade1.getPrice() == 100);
    assert(secondTrade1.getQuantity() == 20);

    assert(secondTrade2.getBuyOrderID() == 4);
    assert(secondTrade2.getSellOrderID() == 2);
    assert(secondTrade2.getPrice() == 101);
    assert(secondTrade2.getQuantity() == 30);

    auto trades = engine.getTrades();

    assert(trades.size() == 3);
    assert(first.confirmedTrades[0] == 0);
    assert(trades[0].getBuyOrderID() == firstTrade.getBuyOrderID());
    assert(trades[0].getSellOrderID() == firstTrade.getSellOrderID());
    assert(second.confirmedTrades[0] == 1);
    assert(trades[1].getBuyOrderID() == secondTrade1.getBuyOrderID());
    assert(trades[1].getSellOrderID() == secondTrade1.getSellOrderID());
    assert(second.confirmedTrades[1] == 2);
    assert(trades[2].getBuyOrderID() == secondTrade2.getBuyOrderID());
    assert(trades[2].getSellOrderID() == secondTrade2.getSellOrderID());

    assert(book.getBestAsk() != nullptr);
    assert(book.getBestAsk()->getID() == 2);
    assert(book.getBestAsk()->getRemainingQuantity() == 10);

    auto sell1Trades = engine.getTradesForOrder(1);
    auto sell2Trades = engine.getTradesForOrder(2);
    auto buy1Trades = engine.getTradesForOrder(3);
    auto buy2Trades = engine.getTradesForOrder(4);

    assert(sell1Trades.has_value());
    assert(sell2Trades.has_value());
    assert(buy1Trades.has_value());
    assert(buy2Trades.has_value());

    assert(sell1Trades->size() == 2);
    assert(sell2Trades->size() == 1);
    assert(buy1Trades->size() == 1);
    assert(buy2Trades->size() == 2);

    std::cout << "test SequentialOrdersPreserveCumulativeState(): PASSED\n";
}
