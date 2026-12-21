#include "OrderBook.hpp"

#include <cassert>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <unordered_set>

class OrderTestAccess {
public:
    static void assignFifoPriority(Order& order, FifoPriority priority) {
        order.assignFifoPriority(priority);
    }
};

class OrderBookTestAccess {
public:
    static void assertConsistent(const OrderBook& book) {
        std::unordered_set<OrderID> seenOrders;
        std::size_t totalOrders = 0;

        auto checkSide = [&](const auto& sideBook,
                             const auto& fifoIndex,
                             Side side) {
            for (const auto& [price, orders] : sideBook) {
                assert(!orders.empty());

                auto fifoLevel = fifoIndex.find(price);
                assert(fifoLevel != fifoIndex.end());
                assert(fifoLevel->second.size() == orders.size());

                std::optional<FifoPriority> previousPriority;

                for (auto orderIt = orders.begin(); orderIt != orders.end(); ++orderIt) {
                    const Order& order = *orderIt;

                    assert(order.getSide() == side);
                    assert(order.getType() == OrderType::Limit);
                    assert(order.getPrice().has_value());
                    assert(order.getPrice().value() == price);
                    assert(order.getFifoPriority().has_value());

                    FifoPriority priority = order.getFifoPriority().value();

                    if (previousPriority.has_value())
                        assert(previousPriority.value() < priority);

                    previousPriority = priority;

                    assert(seenOrders.insert(order.getID()).second);

                    auto lookup = book.orderLookup.find(order.getID());
                    assert(lookup != book.orderLookup.end());

                    assert(lookup->second.side == side);
                    assert(lookup->second.price == price);
                    assert(lookup->second.position == orderIt);

                    auto fifoEntry = fifoLevel->second.find(priority);
                    assert(fifoEntry != fifoLevel->second.end());
                    assert(fifoEntry->second == orderIt);

                    totalOrders++;
                }
            }

            // Comprobar que no existan entradas FIFO huérfanas.
            for (const auto& [price, fifoLevel] : fifoIndex) {
                assert(!fifoLevel.empty());

                auto bookLevel = sideBook.find(price);
                assert(bookLevel != sideBook.end());
                assert(bookLevel->second.size() == fifoLevel.size());

                for (const auto& [priority, position] : fifoLevel) {
                    bool found = false;

                    for (auto orderIt = bookLevel->second.begin();
                         orderIt != bookLevel->second.end();
                         ++orderIt) {
                        if (orderIt->getFifoPriority() == priority) {
                            assert(position == orderIt);
                            found = true;
                            break;
                        }
                    }

                    assert(found);
                }
            }
        };

        checkSide(book.buyBook, book.buyFifoIndex, Side::Buy);
        checkSide(book.sellBook, book.sellFifoIndex, Side::Sell);

        assert(totalOrders == book.orderLookup.size());
        assert(seenOrders.size() == book.orderLookup.size());
    }

    static void removeFifoEntry(OrderBook& book, Side side, Price price, FifoPriority priority) {
        auto& fifoIndex = (side == Side::Buy) ? book.buyFifoIndex : book.sellFifoIndex;
        auto level = fifoIndex.find(price);

        if (level == fifoIndex.end())
            return;

        level->second.erase(priority);
    }

    static void removeOrderStrict(OrderBook& book, OrderID id) {
        book.removeOrderStrict(id);
    }
};

// InsertOrder():
void testInsertOrdersSamePriceFIFO();
void testInsertOrdersDifferentPrices();
void testInsertOrdersDifferentSides();
void testInsertMarketOrder();
void testInsertFilledOrder();
void testInsertCanceledOrder();
// FindOrder():
void testFindExistingOrder();
void testFindNonExistingOrder();
// RemoveOrder():
void testRemoveOrderMaintainsFIFO();
void testRemoveOrdersFromBothSides();
void testRemoveNonExistingOrder();
void testRemoveLastOrderAtPriceLevel();
void testRemoveOrderPreparationFailurePreservesOrder();
// Best Bid / Best Ask:
void testGetBestBidAndAsk();
void testGetBestBidAndAskEmptyBook();
// ExecuteOrder():
void testExecuteOrderPartially();
void testExecuteOrderFully();
void testExecuteOrderPreservesOtherOrders();
void testExecuteNonExistingOrder();
void testExecuteOrderInvalidQuantity();
void testExecuteFullOrderPreparationFailurePreservesOrder();
// CancelOrder():
void testCancelOrder();
void testCancelOrderPreservesOtherOrders();
void testCancelNonExistingOrder();
void testCancelOrderPreparationFailurePreservesOrder();
// Fifo Priority:
void testInsertOrderWithoutFifoPriority();
void testInsertDuplicateFifoPriority();
void testInsertOrderWithEarlierFifoPriority();
void testRemoveOrderUpdatesFifoIndex();
void testExecutePartiallyPreservesFifoIndex();
void testRemoveLastOrderCleansFifoLevel();
void testBuyAndSellFifoIndexesAreIndependent();
// Prevalidation:
void testExecuteOrderPrevalidationFailure();
void testExecuteOrderPrevalidationFailurePreservesOtherOrders();


int main() {

    // Test InsertOrder():

    testInsertOrdersSamePriceFIFO();
    testInsertOrdersDifferentPrices();
    testInsertOrdersDifferentSides();
    testInsertMarketOrder();
    testInsertFilledOrder();
    testInsertCanceledOrder();

    // Test FindOrder():

    testFindExistingOrder();
    testFindNonExistingOrder();

    // Test RemoveOrder();

    testRemoveOrderMaintainsFIFO();
    testRemoveOrdersFromBothSides();
    testRemoveNonExistingOrder();
    testRemoveLastOrderAtPriceLevel();
    testRemoveOrderPreparationFailurePreservesOrder();

    // Test Best Bid / Best Ask:

    testGetBestBidAndAsk();
    testGetBestBidAndAskEmptyBook();

    // Test ExecuteOrder():

    testExecuteOrderPartially();
    testExecuteOrderFully();
    testExecuteOrderPreservesOtherOrders();
    testExecuteNonExistingOrder();
    testExecuteOrderInvalidQuantity();
    testExecuteFullOrderPreparationFailurePreservesOrder();

    // Test CancelOrder():

    testCancelOrder();
    testCancelOrderPreservesOtherOrders();
    testCancelNonExistingOrder();
    testCancelOrderPreparationFailurePreservesOrder();

    // Test Fifo Priority:

    testInsertOrderWithoutFifoPriority();
    testInsertDuplicateFifoPriority();
    testInsertOrderWithEarlierFifoPriority();
    testRemoveOrderUpdatesFifoIndex();
    testExecutePartiallyPreservesFifoIndex();
    testRemoveLastOrderCleansFifoLevel();
    testBuyAndSellFifoIndexesAreIndependent();

    // Test Prevalidation:

    testExecuteOrderPrevalidationFailure();
    testExecuteOrderPrevalidationFailurePreservesOtherOrders();

    return 0;
}

// InsertOrder():

void testInsertOrdersSamePriceFIFO() {
    Order order1(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);

    OrderBook book;
    
    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    const Order *result1 = book.findOrder(order1.getID());
    const Order *result2 = book.findOrder(order2.getID());

    assert(result1 != nullptr);
    assert(result2 != nullptr);
    assert(result1->getID() == 1);
    assert(result2->getID() == 2);
    assert(result1->getSide() == Side::Buy);
    assert(result2->getSide() == Side::Buy);
    assert(result1->getType() == OrderType::Limit);
    assert(result2->getType() == OrderType::Limit);
    assert(result1->getPrice().value() == 100);
    assert(result2->getPrice().value() == 100);
    assert(result1->getOriginalQuantity() == 10);
    assert(result2->getOriginalQuantity() == 10);
    assert(result1->getRemainingQuantity() == 10);
    assert(result2->getRemainingQuantity() == 10);
    
    assert(book.getBestBid() != nullptr);
    assert(book.getBestAsk() == nullptr);

    assert(book.getBestBid() == result1);
    assert(book.getBestBid()->getID() == 1);
    assert(book.getBestBid()->getSide() == Side::Buy);
    assert(book.getBestBid()->getType() == OrderType::Limit);
    assert(book.getBestBid()->getPrice().value() == 100);
    assert(book.getBestBid()->getOriginalQuantity() == 10);
    assert(book.getBestBid()->getRemainingQuantity() == 10);

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == result2);
    assert(book.getBestBid()->getID() == 2);
    assert(book.getBestBid()->getSide() == Side::Buy);
    assert(book.getBestBid()->getType() == OrderType::Limit);
    assert(book.getBestBid()->getPrice().value() == 100);
    assert(book.getBestBid()->getOriginalQuantity() == 10);
    assert(book.getBestBid()->getRemainingQuantity() == 10);

    book.removeOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == nullptr);

    std::cout << "test InsertOrdersSamePriceFIFO(): PASSED\n";
}

void testInsertOrdersDifferentPrices() { 
    Order order1(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(4, Side::Buy, OrderType::Limit, std::optional<Price>{90}, 10);
    Order order3(5, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);
    OrderTestAccess::assignFifoPriority(order3, 3);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order3);
    OrderBookTestAccess::assertConsistent(book);

    const Order *result1 = book.findOrder(order1.getID());
    const Order *result2 = book.findOrder(order2.getID());
    const Order *result3 = book.findOrder(order3.getID());

    assert(result1 != nullptr);
    assert(result2 != nullptr);
    assert(result3 != nullptr);
    assert(result1->getID() == 3);
    assert(result2->getID() == 4);
    assert(result3->getID() == 5);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestAsk() == nullptr);

    assert(book.getBestBid() == result3);
    assert(book.getBestBid()->getID() == 5);
    assert(book.getBestBid()->getPrice().value() == 110);

    book.removeOrder(order3.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == result1);
    assert(book.getBestBid()->getID() == 3);
    assert(book.getBestBid()->getPrice().value() == 100);

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == result2);
    assert(book.getBestBid()->getID() == 4);
    assert(book.getBestBid()->getPrice().value() == 90);

    book.removeOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == nullptr);

    std::cout << "test InsertOrdersDifferentPrices(): PASSED\n";
}

void testInsertOrdersDifferentSides() {
    Order order1(6, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(7, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    const Order *result1 = book.findOrder(order1.getID());
    const Order *result2 = book.findOrder(order2.getID());

    assert(result1 != nullptr);
    assert(result2 != nullptr);

    assert(result1->getID() == 6);
    assert(result2->getID() == 7);
    assert(result1->getSide() == Side::Buy);
    assert(result2->getSide() == Side::Sell);
    
    assert(book.getBestBid() != nullptr);
    assert(book.getBestAsk() != nullptr);

    assert(book.getBestBid() == result1);
    assert(book.getBestBid()->getID() == 6);
    assert(book.getBestBid()->getSide() == Side::Buy);
    assert(book.getBestBid()->getType() == OrderType::Limit);
    assert(book.getBestBid()->getPrice().value() == 100);
    assert(book.getBestBid()->getOriginalQuantity() == 10);
    assert(book.getBestBid()->getRemainingQuantity() == 10);

    assert(book.getBestAsk() == result2);
    assert(book.getBestAsk()->getID() == 7);
    assert(book.getBestAsk()->getSide() == Side::Sell);
    assert(book.getBestAsk()->getType() == OrderType::Limit);
    assert(book.getBestAsk()->getPrice().value() == 100);
    assert(book.getBestAsk()->getOriginalQuantity() == 10);
    assert(book.getBestAsk()->getRemainingQuantity() == 10);

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    book.removeOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test InsertOrdersDifferentSides(): PASSED\n";
}

void testInsertMarketOrder() {
    Order order(8, Side::Buy, OrderType::Market, std::nullopt, 10);
    OrderBook book;

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    const Order *result = book.findOrder(order.getID());

    assert(result == nullptr);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test InsertMarketOrder(): PASSED\n";
}

void testInsertFilledOrder() {
    Order order(9, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    OrderBook book;

    order.execute(10);

    assert(order.getStatus() == OrderStatus::Filled);

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    assert(order.getStatus() == OrderStatus::Filled);
    assert(order.getRemainingQuantity() == 0);

    const Order *result = book.findOrder(order.getID());

    assert(result == nullptr);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test InsertFilledOrder(): PASSED\n";
}

void testInsertCanceledOrder() {
    Order order(10, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    OrderBook book;

    order.cancel();

    assert(order.getStatus() == OrderStatus::Canceled);

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    const Order *result = book.findOrder(order.getID());

    assert(result == nullptr);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    assert(order.getStatus() == OrderStatus::Canceled);
    assert(order.getRemainingQuantity() == 10);


    std::cout << "test InsertCanceledOrder(): PASSED\n";
}

// FindOrder():

void testFindExistingOrder() {
    Order order(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    OrderTestAccess::assignFifoPriority(order, 1);
    OrderBook book;

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    const Order *found = book.findOrder(order.getID());

    assert(found != nullptr);
    assert(found->getStatus() == OrderStatus::Original);
    assert(found->getID() == 1);
    assert(found->getSide() == Side::Buy);
    assert(found->getType() == OrderType::Limit);
    assert(found->getPrice().value() == 100);
    assert(found->getOriginalQuantity() == 10);
    assert(found->getRemainingQuantity() == 10);

    assert(found == book.getBestBid());

    std::cout << "test FindExistingOrder(): PASSED\n";
}

void testFindNonExistingOrder() {
    OrderBook book;

    assert(book.findOrder(999) == nullptr);
    assert(book.getBestBid() == nullptr);

    std::cout << "test FindNonExistingOrder(): PASSED\n";
}

// RemoveOrder():

void testRemoveOrderMaintainsFIFO() {
    Order order1(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order3(4, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);
    OrderTestAccess::assignFifoPriority(order3, 3);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order3);
    OrderBookTestAccess::assertConsistent(book);

    const Order *result1 = book.findOrder(order1.getID());
    const Order *result2 = book.findOrder(order2.getID());
    const Order *result3 = book.findOrder(order3.getID());

    assert(result1 != nullptr);
    assert(result2 != nullptr);
    assert(result3 != nullptr);
    assert(result1->getID() == 2);
    assert(result2->getID() == 3);
    assert(result3->getID() == 4);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestAsk() == nullptr);

    assert(book.getBestBid() == result1);
    assert(book.getBestBid()->getID() == 2);
    assert(book.getBestBid()->getPrice().value() == 100);

    book.removeOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    result2 = book.findOrder(order2.getID());

    assert(result1 != nullptr);
    assert(result2 == nullptr);
    assert(result3 != nullptr);

    assert(book.getBestBid() == result1);
    assert(book.getBestBid()->getID() == 2);
    assert(book.getBestBid()->getPrice().value() == 100);

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    result1 = book.findOrder(order1.getID());

    assert(result1 == nullptr);
    assert(result3 != nullptr);

    assert(book.getBestBid() == result3);
    assert(book.getBestBid()->getID() == 4);
    assert(book.getBestBid()->getPrice().value() == 100);

    book.removeOrder(order3.getID());
    OrderBookTestAccess::assertConsistent(book);

    result3 = book.findOrder(order3.getID());

    assert(result3 == nullptr);

    assert(book.getBestBid() == nullptr);

    std::cout << "test RemoveOrderMaintainsFIFO(): PASSED\n";
}

void testRemoveOrdersFromBothSides() {
    Order order1(8, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(9, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);
    
    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    book.removeOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.findOrder(order1.getID()) == nullptr);
    assert(book.findOrder(order2.getID()) == nullptr);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test RemoveOrdersFromBothSides(): PASSED\n";
}

void testRemoveNonExistingOrder() {
    OrderBook book;

    book.removeOrder(999);
    OrderBookTestAccess::assertConsistent(book);

    assert(book.findOrder(999) == nullptr);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test RemoveNonExistingOrder(): PASSED\n";
}

void testRemoveLastOrderAtPriceLevel() {
    Order order1(10, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(11, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order3(12, Side::Buy, OrderType::Limit, std::optional<Price>{90}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);
    OrderTestAccess::assignFifoPriority(order3, 3);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order3);
    OrderBookTestAccess::assertConsistent(book);

    const Order *result1 = book.findOrder(order1.getID());
    const Order *result2 = book.findOrder(order2.getID());
    const Order *result3 = book.findOrder(order3.getID());

    assert(result1 != nullptr);
    assert(result2 != nullptr);
    assert(result3 != nullptr);
    assert(result1->getID() == 10);
    assert(result2->getID() == 11);
    assert(result3->getID() == 12);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestAsk() == nullptr);

    assert(book.getBestBid() == result1);
    assert(book.getBestBid()->getID() == 10);
    assert(book.getBestBid()->getPrice().value() == 100);

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    result1 = book.findOrder(order1.getID());

    assert(result1 == nullptr);
    assert(result2 != nullptr);
    assert(result3 != nullptr);

    assert(book.getBestBid() == result2);
    assert(book.getBestBid()->getID() == 11);
    assert(book.getBestBid()->getPrice().value() == 100);

    book.removeOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    result2 = book.findOrder(order2.getID());

    assert(result2 == nullptr);
    assert(result3 != nullptr);

    assert(book.getBestBid() == result3);
    assert(book.getBestBid()->getID() == 12);
    assert(book.getBestBid()->getPrice().value() == 90);

    assert(book.findOrder(order1.getID()) == nullptr);
    assert(book.findOrder(order2.getID()) == nullptr);
    assert(book.findOrder(order3.getID()) != nullptr);

    std::cout << "test RemoveLastOrderAtPriceLevel(): PASSED\n";
}

void testRemoveOrderPreparationFailurePreservesOrder() {
    Order order(109, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    OrderTestAccess::assignFifoPriority(order, 1);

    OrderBook book;
    book.insertOrder(order);

    OrderBookTestAccess::removeFifoEntry(
        book, Side::Buy, 100, 1
    );

    bool exceptionThrown = false;

    try {
        OrderBookTestAccess::removeOrderStrict(book, order.getID());
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    const Order* found = book.findOrder(order.getID());

    assert(found != nullptr);
    assert(found->getStatus() == OrderStatus::Original);
    assert(found->getRemainingQuantity() == 10);
    assert(found->getFifoPriority().value() == 1);

    assert(book.getBestBid() == found);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test RemoveOrderPreparationFailurePreservesOrder(): PASSED\n";
}

// Best Bid / Best Ask:

void testGetBestBidAndAsk() {
    Order order1(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(2, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 10);
    Order order3(3, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 10);
    Order order4(4, Side::Sell, OrderType::Limit, std::optional<Price>{120}, 10);
    Order order5(5, Side::Sell, OrderType::Limit, std::optional<Price>{90}, 10);
    Order order6(6, Side::Sell, OrderType::Limit, std::optional<Price>{90}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);
    OrderTestAccess::assignFifoPriority(order3, 3);
    OrderTestAccess::assignFifoPriority(order4, 4);
    OrderTestAccess::assignFifoPriority(order5, 5);
    OrderTestAccess::assignFifoPriority(order6, 6);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order3);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order4);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order5);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order6);
    OrderBookTestAccess::assertConsistent(book);

    const Order *result2 = book.findOrder(order2.getID());
    const Order *result5 = book.findOrder(order5.getID());

    assert(result2 != nullptr);
    assert(result5 != nullptr);

    assert(book.getBestBid() == result2);
    assert(book.getBestBid()->getID() == 2);
    assert(book.getBestBid()->getSide() == Side::Buy);
    assert(book.getBestBid()->getPrice().value() == 110);

    assert(book.getBestAsk() == result5);
    assert(book.getBestAsk()->getID() == 5);
    assert(book.getBestAsk()->getSide() == Side::Sell);
    assert(book.getBestAsk()->getPrice().value() == 90);
    
    std::cout << "test GetBestBidAndAsk(): PASSED\n";
}

void testGetBestBidAndAskEmptyBook() {
    OrderBook book;

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);
    
    std::cout << "test GetBestBidAndAskEmptyBook(): PASSED\n";
}

// ExecuteOrder():

void testExecuteOrderPartially() {
    Order order(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    OrderTestAccess::assignFifoPriority(order, 1);
    OrderBook book;

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    book.executeOrder(order.getID(), 4);
    OrderBookTestAccess::assertConsistent(book);

    const Order *found = book.findOrder(order.getID());

    assert(found != nullptr);
    assert(found->getStatus() == OrderStatus::PartiallyFilled);
    assert(found->getID() == 1);
    assert(found->getSide() == Side::Buy);
    assert(found->getType() == OrderType::Limit);
    assert(found->getPrice().value() == 100);
    assert(found->getOriginalQuantity() == 10);
    assert(found->getRemainingQuantity() == 6);

    assert(book.getBestBid() == found);
    assert(book.getBestAsk() == nullptr);

    assert(book.getBestBid()->getID() == 1);
    assert(book.getBestBid()->getStatus() == OrderStatus::PartiallyFilled);

    std::cout << "test ExecuteOrderPartially(): PASSED\n";
}

void testExecuteOrderFully() {
    Order order(2, Side::Sell, OrderType::Limit, std::optional<Price>{110}, 10);
    OrderTestAccess::assignFifoPriority(order, 1);
    OrderBook book;

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    book.executeOrder(order.getID(), 10);
    OrderBookTestAccess::assertConsistent(book);

    const Order *found = book.findOrder(order.getID());

    assert(found == nullptr);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test ExecuteOrderFully(): PASSED\n";
}

void testExecuteOrderPreservesOtherOrders() {
    Order order1(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(4, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 8);
    Order order3(5, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 6);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);
    OrderTestAccess::assignFifoPriority(order3, 3);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order3);
    OrderBookTestAccess::assertConsistent(book);

    book.executeOrder(order2.getID(), 4);
    OrderBookTestAccess::assertConsistent(book);

    const Order *found1 = book.findOrder(order1.getID());
    const Order *found2 = book.findOrder(order2.getID());
    const Order *found3 = book.findOrder(order3.getID());

    assert(found1 != nullptr);
    assert(found2 != nullptr);
    assert(found3 != nullptr);

    assert(found1->getRemainingQuantity() == 10);
    assert(found1->getStatus() == OrderStatus::Original);
    assert(found2->getRemainingQuantity() == 4);
    assert(found2->getStatus() == OrderStatus::PartiallyFilled);
    assert(found3->getRemainingQuantity() == 6);
    assert(found3->getStatus() == OrderStatus::Original);

    assert(book.getBestBid() == found1);
    assert(book.getBestAsk() == nullptr);

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == found2);

    book.removeOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == found3);

    book.removeOrder(order3.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == nullptr);

    std::cout << "test ExecuteOrderPreservesOtherOrders(): PASSED\n";
}

void testExecuteNonExistingOrder() {
    OrderBook book;

    bool exceptionThrown = false;

    try {
        book.executeOrder(999, 4);
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    assert(book.findOrder(999) == nullptr);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test ExecuteNonExistingOrder(): PASSED\n";
}

void testExecuteOrderInvalidQuantity() {
    Order order(6, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    OrderTestAccess::assignFifoPriority(order, 1);
    OrderBook book;

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    bool exceptionThrown = false;

    try {
        book.executeOrder(order.getID(), 11);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestAsk() == nullptr);

    const Order *found = book.findOrder(order.getID());

    assert(found != nullptr);
    assert(found == book.getBestBid());
    assert(found->getStatus() == OrderStatus::Original);
    assert(found->getSide() == Side::Buy);
    assert(found->getType() == OrderType::Limit);
    assert(found->getOriginalQuantity() == 10);
    assert(found->getRemainingQuantity() == 10);

    std::cout << "test ExecuteOrderInvalidQuantity(): PASSED\n";
}

void testExecuteFullOrderPreparationFailurePreservesOrder() {
    Order order(110, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    OrderTestAccess::assignFifoPriority(order, 1);

    OrderBook book;

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    OrderBookTestAccess::removeFifoEntry(book, Side::Buy, 100, 1);

    bool exceptionThrown = false;

    try {
        book.executeOrder(order.getID(), 10);
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    const Order* found = book.findOrder(order.getID());

    assert(found != nullptr);
    assert(found->getStatus() == OrderStatus::Original);
    assert(found->getRemainingQuantity() == 10);
    assert(found->getFifoPriority().value() == 1);

    assert(book.getBestBid() == found);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test ExecuteFullOrderPreparationFailurePreservesOrder(): PASSED\n";
}

// CancelOrder():

void testCancelOrder() {
    Order order(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    OrderTestAccess::assignFifoPriority(order, 1);
    OrderBook book;

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    book.cancelOrder(order.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.findOrder(order.getID()) == nullptr);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test CancelOrder(): PASSED\n";
}

void testCancelOrderPreservesOtherOrders() {
    Order order1(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 8);
    Order order3(4, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 6);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);
    OrderTestAccess::assignFifoPriority(order3, 3);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order3);
    OrderBookTestAccess::assertConsistent(book);

    book.cancelOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    const Order *found1 = book.findOrder(order1.getID());
    const Order *found2 = book.findOrder(order2.getID());
    const Order *found3 = book.findOrder(order3.getID());

    assert(found1 != nullptr);
    assert(found2 == nullptr);
    assert(found3 != nullptr);

    assert(found1->getOriginalQuantity() == 10);
    assert(found1->getRemainingQuantity() == 10);
    assert(found3->getOriginalQuantity() == 6);
    assert(found3->getRemainingQuantity() == 6);

    assert(book.getBestBid() == found1);
    assert(book.getBestAsk() == nullptr);

    book.cancelOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    found1 = book.findOrder(order1.getID());

    assert(found1 == nullptr);
    assert(found3 != nullptr);

    assert(book.getBestBid() == found3);

    std::cout << "test CancelOrderPreservesOtherOrders(): PASSED\n";
}

void testCancelNonExistingOrder() {
    OrderBook book;

    bool exceptionThrown = false;

    try {
        book.cancelOrder(999);
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    assert(book.findOrder(999) == nullptr);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test CancelNonExistingOrder(): PASSED\n";
}

void testCancelOrderPreparationFailurePreservesOrder() {
    Order order(5, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    OrderTestAccess::assignFifoPriority(order, 1);

    OrderBook book;

    book.insertOrder(order);
    OrderBookTestAccess::assertConsistent(book);

    const Order* originalOrder = book.findOrder(order.getID());

    assert(originalOrder != nullptr);
    assert(originalOrder->getStatus() == OrderStatus::Original);

    OrderBookTestAccess::removeFifoEntry(book, Side::Buy, 100, 1);

    bool exceptionThrown = false;

    try {
        book.cancelOrder(order.getID());
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    const Order* found = book.findOrder(order.getID());

    assert(found != nullptr);
    assert(found->getStatus() == OrderStatus::Original);
    assert(found->getRemainingQuantity() == 10);

    assert(book.getBestBid() == found);
    assert(book.getBestAsk() == nullptr);

    std::cout << "test CancelOrderPreparationFailurePreservesOrder(): PASSED\n";
}

// Fifo Priority:

void testInsertOrderWithoutFifoPriority() {
    Order order(100, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderBook book;

    bool exceptionThrown = false;

    try {
        book.insertOrder(order);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
    assert(book.findOrder(order.getID()) == nullptr);
    assert(book.getBestBid() == nullptr);

    std::cout << "test InsertOrderWithoutFifoPriority(): PASSED\n";
}

void testInsertDuplicateFifoPriority() {
    Order order1(101, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(102, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 1);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    bool exceptionThrown = false;

    try {
        book.insertOrder(order2);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    assert(book.findOrder(order1.getID()) != nullptr);
    assert(book.findOrder(order2.getID()) == nullptr);
    assert(book.getBestBid()->getID() == order1.getID());

    const Order* preserved = book.findOrder(order1.getID());

    assert(preserved != nullptr);
    assert(preserved->getStatus() == OrderStatus::Original);
    assert(preserved->getRemainingQuantity() == 10);
    assert(preserved->getFifoPriority().value() == 1);
    assert(book.getBestBid() == preserved);

    std::cout << "test InsertDuplicateFifoPriority(): PASSED\n";
}

void testInsertOrderWithEarlierFifoPriority() {
    Order order1(103, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(104, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(order1, 20);
    OrderTestAccess::assignFifoPriority(order2, 10);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestBid()->getID() == order2.getID());

    book.removeOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestBid()->getID() == order1.getID());

    std::cout << "test InsertOrderWithEarlierFifoPriority(): PASSED\n";
}

void testRemoveOrderUpdatesFifoIndex() {
    Order order1(105, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(106, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order3(107, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order4(108, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);
    OrderTestAccess::assignFifoPriority(order3, 3);
    OrderTestAccess::assignFifoPriority(order4, 2);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order3);
    OrderBookTestAccess::assertConsistent(book);

    book.removeOrder(order2.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.findOrder(order2.getID()) == nullptr);

    book.insertOrder(order4);
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid()->getID() == order1.getID());

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid()->getID() == order4.getID());

    book.removeOrder(order4.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid()->getID() == order3.getID());

    std::cout << "test RemoveOrderUpdatesFifoIndex(): PASSED\n";
}

void testExecutePartiallyPreservesFifoIndex() {
    Order order1(109, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(110, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 2);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    book.executeOrder(order1.getID(), 4);
    OrderBookTestAccess::assertConsistent(book);

    const Order* result = book.findOrder(order1.getID());

    assert(result != nullptr);
    assert(result->getRemainingQuantity() == 6);
    assert(book.getBestBid()->getID() == order1.getID());

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid()->getID() == order2.getID());

    std::cout << "test ExecutePartiallyPreservesFifoIndex(): PASSED\n";
}

void testRemoveLastOrderCleansFifoLevel() {
    Order order1(111, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(112, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(order1, 1);
    OrderTestAccess::assignFifoPriority(order2, 1);

    OrderBook book;

    book.insertOrder(order1);
    OrderBookTestAccess::assertConsistent(book);

    book.removeOrder(order1.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == nullptr);
    assert(book.findOrder(order1.getID()) == nullptr);

    book.insertOrder(order2);
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestBid()->getID() == order2.getID());

    std::cout << "test RemoveLastOrderCleansFifoLevel(): PASSED\n";
}

void testBuyAndSellFifoIndexesAreIndependent() {
    Order buyOrder(113, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order sellOrder(114, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10);

    OrderTestAccess::assignFifoPriority(buyOrder, 1);
    OrderTestAccess::assignFifoPriority(sellOrder, 1);

    OrderBook book;

    book.insertOrder(buyOrder);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(sellOrder);
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() != nullptr);
    assert(book.getBestAsk() != nullptr);

    assert(book.getBestBid()->getID() == buyOrder.getID());
    assert(book.getBestAsk()->getID() == sellOrder.getID());

    book.removeOrder(buyOrder.getID());
    OrderBookTestAccess::assertConsistent(book);

    assert(book.getBestBid() == nullptr);
    assert(book.getBestAsk() != nullptr);
    assert(book.getBestAsk()->getID() == sellOrder.getID());

    std::cout << "test BuyAndSellFifoIndexesAreIndependent(): PASSED\n";
}

// Prevalidation:

void testExecuteOrderPrevalidationFailure() {
    OrderBook book;

    Order order(200, Side::Buy, OrderType::Limit, Price{100}, 10);
    OrderTestAccess::assignFifoPriority(order, 1);

    book.insertOrder(order);
    OrderBookTestAccess::removeFifoEntry(book, Side::Buy, 100, 1);

    bool exceptionThrown = false;

    try {
        book.executeOrder(200, 10);
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    const Order* found = book.findOrder(200);

    assert(found != nullptr);
    assert(found->getRemainingQuantity() == 10);
    assert(found->getStatus() == OrderStatus::Original);

    std::cout << "test ExecuteOrderPrevalidationFailure(): PASSED\n";
}

void testExecuteOrderPrevalidationFailurePreservesOtherOrders() {
    OrderBook book;

    Order first(200, Side::Buy, OrderType::Limit, Price{100}, 10);
    Order second(201, Side::Buy, OrderType::Limit, Price{100}, 15);

    OrderTestAccess::assignFifoPriority(first, 1);
    OrderTestAccess::assignFifoPriority(second, 2);

    book.insertOrder(first);
    OrderBookTestAccess::assertConsistent(book);

    book.insertOrder(second);
    OrderBookTestAccess::assertConsistent(book);

    OrderBookTestAccess::removeFifoEntry(book, Side::Buy, 100, 1);

    bool exceptionThrown = false;

    try {
        book.executeOrder(200, 10);
    } catch (const std::logic_error&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    const Order* foundFirst = book.findOrder(200);
    const Order* foundSecond = book.findOrder(201);

    assert(foundFirst != nullptr);
    assert(foundFirst->getRemainingQuantity() == 10);
    assert(foundFirst->getStatus() == OrderStatus::Original);

    assert(foundSecond != nullptr);
    assert(foundSecond->getRemainingQuantity() == 15);
    assert(foundSecond->getStatus() == OrderStatus::Original);

    std::cout << "test ExecuteOrderPrevalidationFailurePreservesOtherOrders(): PASSED\n";
}

