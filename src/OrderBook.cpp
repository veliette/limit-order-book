#include "OrderBook.hpp"

#include <cassert>
#include <iterator>

void insertIntoBook(std::map<Price, std::list<Order>>& book, std::unordered_map<OrderID, OrderLocation>& 
    orderLookup, const Order& order) {

    Price price = order.getPrice().value();
    auto level = book.try_emplace(price).first;
    level->second.push_back(order);

    auto pos = std::prev(level->second.end());
    OrderLocation& location = orderLookup[order.getID()];

    location.side = order.getSide();
    location.price = price;
    location.position = pos;
}

void insertOrder(std::map<Price, std::list<Order>>& sellBook, std::map<Price, std::list<Order>>& buyBook, 
    std::unordered_map<OrderID, OrderLocation>& orderLookup, const Order& order) {

    if (order.getType() == OrderType::Market || order.getStatus() == OrderStatus::Canceled)
        return;
    if (order.getStatus() == OrderStatus::Filled || order.getRemainingQuantity() <= 0)
        return;

    if (order.getSide() == Side::Buy)
        insertIntoBook(buyBook, orderLookup, order);
    else if (order.getSide() == Side::Sell)
        insertIntoBook(sellBook, orderLookup, order);
}

Order *findOrder(const std::unordered_map<OrderID, OrderLocation>& orderLookup, OrderID id) {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end()) {
        return nullptr;
    }

    return &(*it->second.position);
}

void removeOrder(std::map<Price, std::list<Order>>& sellBook, std::map<Price, std::list<Order>>& buyBook, 
    std::unordered_map<OrderID, OrderLocation>& orderLookup, OrderID id) {

    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        return;

    const OrderLocation& location = it->second;

    std::map<Price, std::list<Order>>* book = nullptr;

    if (location.side == Side::Buy)
        book = &buyBook;
    else
        book = &sellBook;

    auto level = book->find(location.price);
    
    assert(level != book->end());

    level->second.erase(location.position);

    if (level->second.empty())
        book->erase(location.price);

    orderLookup.erase(it);
}
