#include "OrderBook.hpp"

#include <cassert>
#include <iterator>

void OrderBook::insertIntoBook(const Order& order) {
    std::map<Price, std::list<Order>> *book = nullptr;
    std::map<Price, std::map<FifoPriority, std::list<Order>::iterator>> *fifoIndex = nullptr;

    if (order.getSide() == Side::Buy) {
        book = &buyBook;
        fifoIndex = &buyFifoIndex;
    } else {
        book = &sellBook;
        fifoIndex = &sellFifoIndex;
    }

    if (orderLookup.find(order.getID()) != orderLookup.end())
        throw std::invalid_argument("Invalid Order ID.");
    if (!order.getFifoPriority().has_value())
        throw std::invalid_argument("Order without FIFO priority.");

    Price price = order.getPrice().value();
    FifoPriority priority = order.getFifoPriority().value();

    auto fifoLevel = fifoIndex->find(price);

    if (fifoLevel != fifoIndex->end() && fifoLevel->second.find(priority) != fifoLevel->second.end())
        throw std::invalid_argument("Duplicate FIFO priority.");

    auto [level, levelCreated] = book->try_emplace(price);
    
    decltype(fifoIndex->begin()) fifoNewLevel;
    bool fifoLevelCreated = false;

    try {
        auto result = fifoIndex->try_emplace(price);
        fifoNewLevel = result.first;
        fifoLevelCreated = result.second;
    } catch (...) {
        if (levelCreated)
            book->erase(level);

        throw;
    }

    std::list<Order>::iterator pos;
    auto next = fifoNewLevel->second.lower_bound(priority);

    try {
        pos = level->second.insert(next == fifoNewLevel->second.end() ? level->second.end() : next->second, order);
    } catch (...) {
        if (fifoLevelCreated)
            fifoIndex->erase(fifoNewLevel);
        if (levelCreated)
            book->erase(level);

        throw;
    }

    bool fifoInserted = false;

    try {
        auto result = fifoNewLevel->second.emplace(priority, pos);
        fifoInserted = result.second;

        if (!fifoInserted)
            throw std::invalid_argument("Duplicate FIFO priority.");
    } catch (...) {
        if (fifoInserted)
            fifoNewLevel->second.erase(priority);
        if (fifoLevelCreated)
            fifoIndex->erase(fifoNewLevel);

        level->second.erase(pos);

        if (level->second.empty())
            book->erase(level);

        throw;
    }

    bool orderLookupInserted = false;

    try {
        auto result = orderLookup.emplace(order.getID(), OrderLocation{order.getSide(), price, pos});
        orderLookupInserted = result.second;
    } catch (...) { 
        if (fifoInserted)
            fifoNewLevel->second.erase(priority);
        if (fifoLevelCreated)
            fifoIndex->erase(fifoNewLevel);
        
        level->second.erase(pos);

        if (level->second.empty())
            book->erase(level);

        throw;
    }

    if (!orderLookupInserted) {
        if (fifoInserted)
            fifoNewLevel->second.erase(priority);
        if (fifoLevelCreated)
            fifoIndex->erase(fifoNewLevel);

        level->second.erase(pos);

        if (level->second.empty())
            book->erase(level);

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

    if (it == orderLookup.end())
        return nullptr;

    return &(*it->second.position);
}

void OrderBook::validateOrderRemoval(OrderID id) const {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        throw std::logic_error("Order does not exist in Look Up.");

    const OrderLocation& location = it->second;
    const auto *book = (location.side == Side::Buy) ? &buyBook : &sellBook;
    const auto *fifoIndex = (location.side == Side::Buy) ? &buyFifoIndex : &sellFifoIndex;

    auto bookIt = book->find(location.price);
    auto fifoIndexIt = fifoIndex->find(location.price);

    if (bookIt == book->end())
        throw std::logic_error("Order does not exist in Book.");
    if (fifoIndexIt == fifoIndex->end())
        throw std::logic_error("Order FIFO Index does not exist.");

    auto fifoPosition = fifoIndexIt->second.find(location.position->getFifoPriority().value());

    if (fifoPosition == fifoIndexIt->second.end())
        throw std::logic_error("Order missing from FIFO index.");
    if (fifoPosition->second != location.position)
        throw std::logic_error("FIFO index points to an incorrect order.");
    if (location.position->getID() != id)
        throw std::logic_error("Order lookup points to an incorrect order.");
}

void OrderBook::removeOrder(OrderID id) {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        return;
    
    validateOrderRemoval(id);

    const OrderBook::OrderLocation& location = it->second;
    std::map<Price, std::list<Order>> *book = nullptr;
    std::map<Price, std::map<FifoPriority, std::list<Order>::iterator>> *fifoIndex = nullptr;
    FifoPriority priority = location.position->getFifoPriority().value();

    if (location.side == Side::Buy) {
        book = &buyBook;
        fifoIndex = &buyFifoIndex;
    } else {
        book = &sellBook;
        fifoIndex = &sellFifoIndex;
    }

    auto level = book->find(location.price);
    auto fifoLevel = fifoIndex->find(location.price);

    if (fifoLevel == fifoIndex->end())
        throw std::logic_error("Order lookup points to a missing FIFO price level.");

    auto fifoPosition = fifoLevel->second.find(priority);

    if (level == book->end())
        throw std::logic_error("Order lookup points to a missing price level.");
    if (fifoPosition == fifoLevel->second.end())
        throw std::logic_error("Order missing from FIFO index.");
    if (fifoPosition->second != location.position)
        throw std::logic_error("FIFO index points to an incorrect order.");
    if (location.position->getID() != id)
        throw std::logic_error("Order lookup points to an incorrect order.");

    level->second.erase(location.position);
    fifoLevel->second.erase(fifoPosition);

    if (level->second.empty())
        book->erase(level);
    if (fifoLevel->second.empty())
        fifoIndex->erase(fifoLevel);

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

    if (!order.canExecute(quantity))
        throw std::invalid_argument("Order cannot be executed.");
    if (quantity == order.getRemainingQuantity())
        validateOrderRemoval(id);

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

