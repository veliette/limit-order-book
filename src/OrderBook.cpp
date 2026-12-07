#include "OrderBook.hpp"

#include <cassert>
#include <iterator>

void OrderBook::insertIntoBook(const Order& order) {
    std::map<Price, std::list<Order>> *book = nullptr;

    if (order.getSide() == Side::Buy)
        book = &buyBook;
    else
        book = &sellBook;

    if (orderLookup.find(order.getID()) != orderLookup.end())
        throw std::invalid_argument("Invalid Order ID.");

    Price price = order.getPrice().value();
    auto [level, levelCreated] = book->try_emplace(price);

    try {
        level->second.push_back(order);
    } catch (...) {
        if (levelCreated)
            book->erase(price);

        throw;
    }
    
    auto pos = std::prev(level->second.end());

    bool result;

    try {
        result = orderLookup.emplace(order.getID(), OrderLocation{order.getSide(), price, pos}).second;
    } catch (...) { 
        level->second.erase(pos);

        if (level->second.empty())
            book->erase(price);

        throw;
    }

    if (!result) {
        level->second.erase(pos);

        if (level->second.empty())
            book->erase(price);

        throw std::invalid_argument("Failed to register Order in orderLookup.");
    }
}

void OrderBook::insertOrder(const Order& order) {
    if (order.getType() == OrderType::Market || order.getStatus() == OrderStatus::Canceled)
        return;
    if (order.getStatus() == OrderStatus::Filled || order.getRemainingQuantity() <= 0)
        return;

    insertIntoBook(order);
}

const Order *OrderBook::findOrder(OrderID id) const {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end()) {
        return nullptr;
    }

    return &(*it->second.position);
}

void OrderBook::removeOrder(OrderID id) {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        return;

    const OrderBook::OrderLocation& location = it->second;
    std::map<Price, std::list<Order>> *book = nullptr;

    if (location.side == Side::Buy)
        book = &buyBook;
    else
        book = &sellBook;

    auto level = book->find(location.price);

    if (level == book->end())
        throw std::logic_error("Order lookup points to a missing price level.");

    level->second.erase(location.position);

    if (level->second.empty())
        book->erase(location.price);

    orderLookup.erase(it);
}

void OrderBook::removeOrderStrict(OrderID id) {
    if (orderLookup.find(id) == orderLookup.end())
        throw std::logic_error("Cannot remove a non-existing order.");

    removeOrder(id);
}

const Order *OrderBook::getBestBid() const {
    if (buyBook.empty())
        return nullptr;

    return &buyBook.rbegin()->second.front();
}

const Order *OrderBook::getBestAsk() const {
    if (sellBook.empty())
        return nullptr;

    return &sellBook.begin()->second.front();
}

void OrderBook::executeOrder(OrderID id, Quantity quantity) {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        throw std::logic_error("Order cannot be found in Order Lookup.");

    Order& order = *it->second.position;

    order.execute(quantity);

    if (order.getStatus() == OrderStatus::Filled)
        removeOrderStrict(id);
}

void OrderBook::cancelOrder(OrderID id) {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        throw std::logic_error("Order cannot be found in Order Lookup.");

    Order& order = *it->second.position;

    order.cancel();

    removeOrderStrict(id);
}
