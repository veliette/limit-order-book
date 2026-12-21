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
    if (order.getType() != OrderType::Limit)
        throw std::invalid_argument("Cannot insert a non-Limit Order into an OrderBook.");
    if (!order.getPrice().has_value())
        throw std::invalid_argument("Limit Order without Price.");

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

OrderBook::OrderRemovalPreparation OrderBook::prepareOrderRemoval(OrderID id) {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        throw std::logic_error("Order cannot be found in Order Lookup.");

    const OrderBook::OrderLocation& location = it->second;

    auto *book = (location.side == Side::Buy) ? &buyBook : &sellBook;
    auto *fifoIndex = (location.side == Side::Buy) ? &buyFifoIndex : &sellFifoIndex;

    auto level = book->find(location.price);
    auto fifoLevel = fifoIndex->find(location.price);

    if (fifoLevel == fifoIndex->end())
        throw std::logic_error("Order lookup points to a missing FIFO price level.");
    if (level == book->end())
        throw std::logic_error("Order lookup points to a missing price level.");

    if (!location.position->getFifoPriority().has_value())
        throw std::logic_error("Order is missing its FIFO priority.");

    FifoPriority priority = location.position->getFifoPriority().value();
    auto fifoPosition = fifoLevel->second.find(priority);

    if (fifoPosition == fifoLevel->second.end())
        throw std::logic_error("Order missing from FIFO index.");
    if (fifoPosition->second != location.position)
        throw std::logic_error("FIFO index points to an incorrect order.");
    if (location.position->getID() != id)
        throw std::logic_error("Order lookup points to an incorrect order.");

    return OrderRemovalPreparation{it, level, fifoLevel, fifoPosition};
}

void OrderBook::commitOrderRemoval(const OrderBook::OrderRemovalPreparation& preparation) {
    auto location = preparation.orderIt->second;

    auto *book = (location.side == Side::Buy) ? &buyBook : &sellBook;
    auto *fifoIndex = (location.side == Side::Buy) ? &buyFifoIndex : &sellFifoIndex;

    preparation.bookLevel->second.erase(location.position);
    preparation.fifoLevel->second.erase(preparation.fifoPosition);

    if (preparation.bookLevel->second.empty())
        book->erase(preparation.bookLevel);
    if (preparation.fifoLevel->second.empty())
        fifoIndex->erase(preparation.fifoLevel);

    orderLookup.erase(preparation.orderIt);
}

OrderBook::OrderExecutionPreparation OrderBook::prepareExecution(OrderID id, Quantity quantity) {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        throw std::logic_error("Order cannot be found in Order Lookup.");

    Order& order = *it->second.position;

    if (!order.canExecute(quantity))
        throw std::invalid_argument("Order cannot be executed.");

    std::optional<OrderRemovalPreparation> preparation;

    if (quantity == order.getRemainingQuantity())
        preparation = prepareOrderRemoval(id);

    return OrderExecutionPreparation{&order, quantity, preparation};
}

void OrderBook::commitExecution(const OrderBook::OrderExecutionPreparation& preparation) {
    preparation.order->execute(preparation.quantity);

    if (preparation.order->getStatus() == OrderStatus::Filled)
        commitOrderRemoval(preparation.preparation.value());
}

void OrderBook::removeOrderStrict(OrderID id) {
    OrderRemovalPreparation preparation = prepareOrderRemoval(id);
    commitOrderRemoval(preparation);
}

void OrderBook::insertOrder(const Order& order) {
    if (order.getType() == OrderType::Market || order.getStatus() == OrderStatus::Canceled)
        return;
    if (order.getStatus() == OrderStatus::Filled || order.getRemainingQuantity() <= 0)
        return;

    insertIntoBook(order);
}
    
void OrderBook::removeOrder(OrderID id) {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        return;
    
    OrderRemovalPreparation preparation = prepareOrderRemoval(id);
    commitOrderRemoval(preparation);
}

void OrderBook::executeOrder(OrderID id, Quantity quantity) {
    OrderExecutionPreparation preparation = prepareExecution(id, quantity);
    commitExecution(preparation);
}

void OrderBook::cancelOrder(OrderID id) {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        throw std::logic_error("Order cannot be found in Order Lookup.");

    OrderRemovalPreparation preparation = prepareOrderRemoval(id);

    Order& order = *it->second.position;

    order.cancel();

    commitOrderRemoval(preparation);
}

const Order *OrderBook::findOrder(OrderID id) const {
    auto it = orderLookup.find(id);

    if (it == orderLookup.end())
        return nullptr;

    return &(*it->second.position);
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
