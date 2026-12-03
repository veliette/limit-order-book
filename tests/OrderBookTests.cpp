#include "OrderBook.cpp"

#include <iostream>
#include <cassert>

// InsertOrder():
void testInsertOrderSamePrices();
void testInsertOrderDifferentPrices();
void testInsertOrderDifferentSides();
void testInsertOrderInvalidMarketOrder();
void testInsertOrderInvalidFilledOrder();
void testInsertOrderInvalidCanceledOrder();
// FindOrder():
void testFindExistingOrder();
void testFindNonExistingOrder();
void testFindDifferentSides();
// RemoveOrder();
void testRemoveExistingOrder();
void testRemoveOrderFromMultiple();
void testRemoveLastOrderFromMultiple();
void testRemoveOrderFromBothSides();
void testRemoveNonExistingOrder();


int main() {

    // Test InsertOrder():

    testInsertOrderSamePrices();
    testInsertOrderDifferentPrices();
    testInsertOrderDifferentSides();
    testInsertOrderInvalidMarketOrder();
    testInsertOrderInvalidFilledOrder();
    testInsertOrderInvalidCanceledOrder();

    // Test FindOrder():

    testFindExistingOrder();
    testFindNonExistingOrder();
    testFindDifferentSides();

    // Test RemoveOrder();

    testRemoveExistingOrder();
    testRemoveOrderFromMultiple();
    testRemoveLastOrderFromMultiple();
    testRemoveOrderFromBothSides();
    testRemoveNonExistingOrder();

    return 0;
}

// InsertOrder():

void testInsertOrderSamePrices() {
    Order order1(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Price price = order1.getPrice().value();
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order1);
    insertOrder(sellBook, buyBook, orderLookup, order2);

    assert(buyBook.size() == 1);
    assert(sellBook.size() == 0);
    assert(buyBook[price].size() == 2);
    assert(buyBook[price].front().getID() == 1);
    assert(buyBook[price].back().getID() == 2);
    assert(orderLookup.size() == 2);
    assert(orderLookup.find(1) != orderLookup.end());
    assert(orderLookup[1].side == Side::Buy);
    assert(orderLookup[1].price == price);
    assert(orderLookup[1].position->getID() == 1);
    assert(orderLookup.find(2) != orderLookup.end());
    assert(orderLookup[2].side == Side::Buy);
    assert(orderLookup[2].price == price);
    assert(orderLookup[2].position->getID() == 2);

    std::cout << "test InsertOrder() Same Prices: PASSED\n";
}

void testInsertOrderDifferentPrices() { 
    Order order1(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(4, Side::Buy, OrderType::Limit, std::optional<Price>{90}, 10);
    Order order3(5, Side::Buy, OrderType::Limit, std::optional<Price>{110}, 10);
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order1);
    insertOrder(sellBook, buyBook, orderLookup, order2);
    insertOrder(sellBook, buyBook, orderLookup, order3);

    assert(buyBook.size() == 3);
    assert(buyBook[order1.getPrice().value()].size() == 1);
    assert(buyBook[order2.getPrice().value()].size() == 1);
    assert(buyBook[order3.getPrice().value()].size() == 1);
    assert(buyBook.begin()->first == 90);
    assert(buyBook.rbegin()->first == 110);

    auto it = buyBook.begin();
    assert(it->first == 90);
    it = std::next(it);
    assert(it->first == 100);
    it = std::next(it);
    assert(it->first == 110);

    assert(orderLookup.size() == 3);
    assert(orderLookup.find(3) != orderLookup.end());
    assert(orderLookup[3].side == Side::Buy);
    assert(orderLookup[3].price == order1.getPrice().value());
    assert(orderLookup[3].position->getID() == 3);
    assert(orderLookup.find(4) != orderLookup.end());
    assert(orderLookup[4].side == Side::Buy);
    assert(orderLookup[4].price == order2.getPrice().value());
    assert(orderLookup[4].position->getID() == 4);
    assert(orderLookup.find(5) != orderLookup.end());
    assert(orderLookup[5].side == Side::Buy);
    assert(orderLookup[5].price == order3.getPrice().value());
    assert(orderLookup[5].position->getID() == 5);

    std::cout << "test InsertOrder() Different Prices: PASSED\n";
}

void testInsertOrderDifferentSides() {
    Order order1(6, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(7, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10);
    Price price1 = order1.getPrice().value();
    Price price2 = order2.getPrice().value();
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order1);
    insertOrder(sellBook, buyBook, orderLookup, order2);

    assert(buyBook.size() == 1);
    assert(buyBook.find(price1) != buyBook.end());
    assert(buyBook[price1].size() == 1);
    assert(buyBook.begin()->second.front().getID() == 6);

    assert(sellBook.size() == 1);
    assert(sellBook.find(price2) != sellBook.end());
    assert(sellBook[price2].size() == 1);
    assert(sellBook.begin()->second.front().getID() == 7);

    assert(orderLookup.size() == 2);
    assert(orderLookup.find(6) != orderLookup.end());
    assert(orderLookup[6].position->getSide() == Side::Buy);
    assert(orderLookup[6].position->getID() == 6);
    assert(orderLookup.find(7) != orderLookup.end());
    assert(orderLookup[7].position->getSide() == Side::Sell);
    assert(orderLookup[7].position->getID() == 7);

    std::cout << "test InsertOrder() Different Sides: PASSED\n";
}

void testInsertOrderInvalidMarketOrder() {
    Order order(8, Side::Buy, OrderType::Market, std::nullopt, 10);
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order);

    assert(buyBook.size() == 0);
    assert(sellBook.size() == 0);

    assert(orderLookup.size() == 0);
    assert(orderLookup.find(8) == orderLookup.end());

    std::cout << "test InsertOrder() Invalid Market Order: PASSED\n";
}

void testInsertOrderInvalidFilledOrder() {
    Order order(9, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Price price = order.getPrice().value();
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    order.execute(10);

    insertOrder(sellBook, buyBook, orderLookup, order);

    assert(buyBook.size() == 0);
    assert(buyBook.find(price) == buyBook.end());
    assert(sellBook.size() == 0);
    assert(sellBook.find(price) == sellBook.end());

    assert(orderLookup.size() == 0);
    assert(orderLookup.find(9) == orderLookup.end());

    std::cout << "test InsertOrder() Invalid Filled Order: PASSED\n";
}

void testInsertOrderInvalidCanceledOrder() {
    Order order(10, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Price price = order.getPrice().value();
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    order.cancel();

    insertOrder(sellBook, buyBook, orderLookup, order);

    assert(buyBook.size() == 0);
    assert(buyBook.find(price) == buyBook.end());
    assert(sellBook.size() == 0);
    assert(sellBook.find(price) == sellBook.end());

    assert(orderLookup.size() == 0);
    assert(orderLookup.find(10) == orderLookup.end());

    std::cout << "test InsertOrder() Invalid Canceled Order: PASSED\n";
}

// FindOrder():

void testFindExistingOrder() {
    Order order(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order);

    Order *foundOrder = findOrder(orderLookup, order.getID());

    assert(foundOrder != nullptr);
    assert(foundOrder->getStatus() == OrderStatus::Original);
    assert(foundOrder->getID() == 1);
    assert(foundOrder->getSide() == Side::Buy);
    assert(foundOrder->getPrice().value() == 100);
    assert(foundOrder->getOriginalQuantity() == 10);
    assert(foundOrder == &(*orderLookup[1].position));

    std::cout << "test Find() Existing Order: PASSED\n";
}

void testFindNonExistingOrder() {
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    Order *foundOrder = findOrder(orderLookup, 999);

    assert(foundOrder == nullptr);

    std::cout << "test Find() Non Existing Order: PASSED\n";
}

void testFindDifferentSides() {
    Order order1(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(3, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10);
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order1);
    insertOrder(sellBook, buyBook, orderLookup, order2);

    Order *foundOrder1 = findOrder(orderLookup, 2);
    Order *foundOrder2 = findOrder(orderLookup, 3);

    assert(foundOrder1 != nullptr);
    assert(foundOrder1 == &(*orderLookup[2].position));
    assert(foundOrder1->getID() == 2);
    assert(foundOrder1->getID() == buyBook[100].front().getID());
    
    assert(foundOrder2 != nullptr);
    assert(foundOrder2 == &(*orderLookup[3].position));
    assert(foundOrder2->getID() == 3);
    assert(foundOrder2->getID() == sellBook[100].front().getID());

    std::cout << "test Find() Different Sides: PASSED\n";
}

// RemoveOrder();

void testRemoveExistingOrder() {
    Order order(1, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order);

    removeOrder(sellBook, buyBook, orderLookup, order.getID());

    assert(buyBook.size() == 0);
    assert(orderLookup.size() == 0);

    assert(orderLookup.find(1) == orderLookup.end());

    std::cout << "test Remove() Existing Order: PASSED\n";
}

void testRemoveOrderFromMultiple() {
    Order order1(2, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(3, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order3(4, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order1);
    insertOrder(sellBook, buyBook, orderLookup, order2);
    insertOrder(sellBook, buyBook, orderLookup, order3);

    removeOrder(sellBook, buyBook, orderLookup, order2.getID());

    assert(buyBook.size() == 1);
    assert(buyBook[100].size() == 2);
    assert(buyBook[100].front().getID() == 2);
    assert(buyBook[100].back().getID() == 4);

    assert(orderLookup.size() == 2);
    assert(orderLookup.find(2) != orderLookup.end());
    assert(orderLookup.find(3) == orderLookup.end());
    assert(orderLookup.find(4) != orderLookup.end());

    std::cout << "test Remove() Order From Multiple: PASSED\n";
}

void testRemoveLastOrderFromMultiple() {
    Order order1(5, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(6, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order3(7, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order1);
    insertOrder(sellBook, buyBook, orderLookup, order2);
    insertOrder(sellBook, buyBook, orderLookup, order3);

    removeOrder(sellBook, buyBook, orderLookup, order3.getID());

    assert(buyBook.size() == 1);
    assert(buyBook[100].size() == 2);
    assert(buyBook[100].front().getID() == 5);
    assert(buyBook[100].back().getID() == 6);

    assert(orderLookup.size() == 2);
    assert(orderLookup.find(5) != orderLookup.end());
    assert(orderLookup.find(6) != orderLookup.end());
    assert(orderLookup.find(7) == orderLookup.end());

    std::cout << "test Remove() Last Order From Multiple: PASSED\n";
}

void testRemoveOrderFromBothSides() {
    Order order1(8, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    Order order2(9, Side::Sell, OrderType::Limit, std::optional<Price>{100}, 10);
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    insertOrder(sellBook, buyBook, orderLookup, order1);
    insertOrder(sellBook, buyBook, orderLookup, order2);

    removeOrder(sellBook, buyBook, orderLookup, order1.getID());
    removeOrder(sellBook, buyBook, orderLookup, order2.getID());

    assert(buyBook.size() == 0);
    assert(buyBook.find(100) == buyBook.end());

    assert(sellBook.size() == 0);
    assert(sellBook.find(100) == sellBook.end());

    assert(orderLookup.size() == 0);
    assert(orderLookup.find(8) == orderLookup.end());
    assert(orderLookup.find(9) == orderLookup.end());

    std::cout << "test Remove() Order From Both Sides: PASSED\n";
}

void testRemoveNonExistingOrder() {
    Order order(10, Side::Buy, OrderType::Limit, std::optional<Price>{100}, 10);
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;
    std::unordered_map<OrderID, OrderLocation> orderLookup;

    removeOrder(sellBook, buyBook, orderLookup, order.getID());

    assert(buyBook.size() == 0);
    assert(buyBook.find(100) == buyBook.end());

    assert(orderLookup.size() == 0);
    assert(orderLookup.find(10) == orderLookup.end());

    std::cout << "test Remove() Non Existing Order: PASSED\n";
}

