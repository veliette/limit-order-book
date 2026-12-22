#include "MatchingEngine.hpp"

#include <cassert>
#include <iostream>
#include <exception>
#include <stdexcept>
#include <limits>

class MatchingEngineTestAccess {
public:
    static void setNextFifoPriority(MatchingEngine& engine, FifoPriority priority) {
        engine.nextFifoPriority = priority;
    }
};

void testProcessOrderResultCompletedAfterFullExecution();
void testProcessOrderResultCompletedWithRestingLimitOrder();
void testProcessOrderResultCompletedWithCanceledMarketRemainder();
void testProcessOrderResultFailedBeforeAnyTrade();
void testProcessOrderResultPartiallyProcessedAfterTrade();
void testProcessOrderResultRecoveryAfterConfirmedExecution();

int main() {

    testProcessOrderResultCompletedAfterFullExecution();
    testProcessOrderResultCompletedWithRestingLimitOrder();
    testProcessOrderResultCompletedWithCanceledMarketRemainder();
    testProcessOrderResultFailedBeforeAnyTrade();
    testProcessOrderResultPartiallyProcessedAfterTrade();
    testProcessOrderResultRecoveryAfterConfirmedExecution();

    return 0;
}

void testProcessOrderResultCompletedAfterFullExecution() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy{1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10};
    Order sell{2, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10};

    ProcessOrderResult buyResult = engine.processOrder(buy);
    assert(buyResult.status == ProcessingStatus::Completed);
    
    ProcessOrderResult result = engine.processOrder(sell);

    const Order *found1 = book.findOrder(buy.getID());
    const Order *found2 = book.findOrder(sell.getID());

    assert(found1 == nullptr);
    assert(found2 == nullptr);

    assert(result.order.getID() == sell.getID());
    assert(result.order.getSide() == sell.getSide());
    assert(result.order.getType() == sell.getType());
    assert(result.order.getRemainingQuantity() == 0);
    assert(result.order.getStatus() == OrderStatus::Filled);

    assert(result.status == ProcessingStatus::Completed);
    assert(result.confirmedTrades.size() == 1);
    assert(result.confirmedTrades[0] == 0);

    const Trade* trade = engine.getTradeByID(0);

    assert(trade != nullptr);
    assert(trade->getBuyOrderID() == 1);
    assert(trade->getSellOrderID() == 2);

    assert(result.error == nullptr);

    std::cout << "test ProcessOrderResultCompletedAfterFullExecution(): PASSED\n";
}

void testProcessOrderResultCompletedWithRestingLimitOrder() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy{1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 8};
    Order sell{2, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10};

    ProcessOrderResult buyResult = engine.processOrder(buy);
    assert(buyResult.status == ProcessingStatus::Completed);
    
    ProcessOrderResult result = engine.processOrder(sell);

    const Order *found1 = book.findOrder(buy.getID());
    const Order *found2 = book.findOrder(sell.getID());

    assert(found1 == nullptr);
    assert(found2 != nullptr);

    assert(found2->getID() == sell.getID());
    assert(found2->getPrice() == sell.getPrice());
    assert(found2->getStatus() == OrderStatus::PartiallyFilled);
    assert(found2->getRemainingQuantity() == 2);

    assert(result.order.getID() == sell.getID());
    assert(result.order.getPrice() == sell.getPrice());
    assert(result.order.getStatus() == OrderStatus::PartiallyFilled);
    assert(result.order.getRemainingQuantity() == 2);

    assert(result.status == ProcessingStatus::Completed);
    assert(result.confirmedTrades.size() == 1);
    assert(result.confirmedTrades[0] == 0);

    const Trade* trade = engine.getTradeByID(0);

    assert(trade != nullptr);
    assert(trade->getBuyOrderID() == 1);
    assert(trade->getSellOrderID() == 2);

    assert(result.error == nullptr);

    std::cout << "test ProcessOrderResultCompletedWithRestingLimitOrder(): PASSED\n";
}

void testProcessOrderResultCompletedWithCanceledMarketRemainder() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy{1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 8};
    Order sell{2, Side::Sell, OrderType::Market, std::nullopt, 10};

    ProcessOrderResult buyResult = engine.processOrder(buy);
    assert(buyResult.status == ProcessingStatus::Completed);

    ProcessOrderResult result = engine.processOrder(sell);

    const Order *found1 = book.findOrder(buy.getID());
    const Order *found2 = book.findOrder(sell.getID());

    assert(found1 == nullptr);
    assert(found2 == nullptr);

    assert(result.order.getID() == sell.getID());
    assert(result.order.getPrice() == sell.getPrice());
    assert(result.order.getStatus() == OrderStatus::Canceled);
    assert(result.order.getRemainingQuantity() == 2);

    assert(result.status == ProcessingStatus::Completed);
    assert(result.confirmedTrades.size() == 1);
    assert(result.confirmedTrades[0] == 0);
    
    const Trade* trade = engine.getTradeByID(0);

    assert(trade != nullptr);
    assert(trade->getBuyOrderID() == 1);
    assert(trade->getSellOrderID() == 2);

    assert(result.error == nullptr);

    std::cout << "test ProcessOrderResultCompletedWithCanceledMarketRemainder(): PASSED\n";
}

void testProcessOrderResultFailedBeforeAnyTrade() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy{1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 8};
    Order sell{2, Side::Sell, OrderType::Limit, std::optional<Price>{110}, 10};

    ProcessOrderResult buyResult = engine.processOrder(buy);
    assert(buyResult.status == ProcessingStatus::Completed);

    MatchingEngineTestAccess::setNextFifoPriority(engine, std::numeric_limits<FifoPriority>::max());

    ProcessOrderResult result = engine.processOrder(sell);

    assert(result.status == ProcessingStatus::Failed);
    assert(result.confirmedTrades.empty());
    assert(result.error != nullptr);
    
    bool expectedException = false;

    try {
        std::rethrow_exception(result.error);
    } catch (const std::length_error&) {
        expectedException = true;
    }

    assert(expectedException);

    assert(result.order.getID() == sell.getID());
    assert(result.order.getRemainingQuantity() == 10);

    assert(book.findOrder(buy.getID()) != nullptr);
    assert(book.findOrder(sell.getID()) == nullptr);

    assert(engine.getTrades().empty());

    Order duplicate{2, Side::Buy, OrderType::Limit, std::optional<Price>{90}, 5};

    bool duplicateRejected = false;

    try {
        engine.processOrder(duplicate);
    } catch (const std::invalid_argument&) {
        duplicateRejected = true;
    }

    assert(duplicateRejected);

    auto tradesForSell = engine.getTradesForOrder(sell.getID());

    assert(tradesForSell.has_value());
    assert(tradesForSell->empty());

    std::cout << "test ProcessOrderResultFailedBeforeAnyTrade(): PASSED\n";
}

void testProcessOrderResultPartiallyProcessedAfterTrade() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy{1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 8};
    Order sell{2, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10};

    ProcessOrderResult buyResult = engine.processOrder(buy);
    assert(buyResult.status == ProcessingStatus::Completed);

    MatchingEngineTestAccess::setNextFifoPriority(engine, std::numeric_limits<FifoPriority>::max());

    ProcessOrderResult result = engine.processOrder(sell);

    assert(result.status == ProcessingStatus::PartiallyProcessed);
    assert(result.confirmedTrades.size() == 1);
    assert(result.error != nullptr);
    
    bool expectedException = false;

    try {
        std::rethrow_exception(result.error);
    } catch (const std::length_error&) {
        expectedException = true;
    }

    assert(expectedException);

    assert(result.order.getID() == sell.getID());
    assert(result.order.getStatus() == OrderStatus::PartiallyFilled);
    assert(result.order.getRemainingQuantity() == 2);

    assert(engine.getTradeByID(result.confirmedTrades[0]) != nullptr);

    assert(book.findOrder(buy.getID()) == nullptr);
    assert(book.findOrder(sell.getID()) == nullptr);

    assert(engine.getTrades().size() == 1);

    auto tradesForBuy = engine.getTradesForOrder(buy.getID());
    auto tradesForSell = engine.getTradesForOrder(sell.getID());

    assert(tradesForBuy.has_value());
    assert(tradesForSell.has_value());

    assert(tradesForBuy->size() == 1);
    assert(tradesForSell->size() == 1);

    Order duplicate{2, Side::Buy, OrderType::Limit, std::optional<Price>{90}, 5};

    bool duplicateRejected = false;

    try {
        engine.processOrder(duplicate);
    } catch (const std::invalid_argument&) {
        duplicateRejected = true;
    }

    assert(duplicateRejected);

    std::cout << "test ProcessOrderResultPartiallyProcessedAfterTrade(): PASSED\n";
}


void testProcessOrderResultRecoveryAfterConfirmedExecution() {
    OrderBook book;
    MatchingEngine engine(book);

    Order buy{1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 8};
    Order sell{2, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10};

    ProcessOrderResult buyResult = engine.processOrder(buy);
    assert(buyResult.status == ProcessingStatus::Completed);

    MatchingEngineTestAccess::setNextFifoPriority(
        engine, std::numeric_limits<FifoPriority>::max()
    );

    ProcessOrderResult result = engine.processOrder(sell);

    assert(result.status == ProcessingStatus::PartiallyProcessed);
    assert(result.confirmedTrades.size() == 1);
    assert(result.confirmedTrades[0] == 0);
    assert(result.error != nullptr);

    bool expectedException = false;

    try {
        std::rethrow_exception(result.error);
    } catch (const std::length_error&) {
        expectedException = true;
    }

    assert(expectedException);

    assert(result.order.getID() == 2);
    assert(result.order.getStatus() == OrderStatus::PartiallyFilled);
    assert(result.order.getRemainingQuantity() == 2);

    MatchingEngineTestAccess::setNextFifoPriority(engine, 2);

    ProcessOrderResult recoveryResult = engine.resumeInterruptedOrder(sell.getID());

    assert(recoveryResult.status == ProcessingStatus::Completed);
    assert(recoveryResult.confirmedTrades.empty());
    assert(recoveryResult.error == nullptr);

    assert(recoveryResult.order.getID() == 2);
    assert(recoveryResult.order.getStatus() == OrderStatus::PartiallyFilled);
    assert(recoveryResult.order.getRemainingQuantity() == 2);

    assert(book.getBestAsk() != nullptr);
    assert(book.getBestAsk()->getID() == 2);
    assert(book.getBestAsk()->getStatus() == OrderStatus::PartiallyFilled);
    assert(book.getBestAsk()->getRemainingQuantity() == 2);

    std::cout << "test ProcessOrderResultRecoveryAfterConfirmedExecution(): PASSED\n";
}

