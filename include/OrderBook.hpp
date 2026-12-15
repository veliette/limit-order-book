#pragma once

#include "Order.hpp"

#include <list>
#include <map>
#include <unordered_map>

struct OrderBook {
private:
    friend class OrderBookTestAccess;

    struct OrderLocation {
        Side side;
        Price price;
        std::list<Order>::iterator position;
    };
    
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;

    std::map<Price, std::map<FifoPriority, std::list<Order>::iterator>> buyFifoIndex;
    std::map<Price, std::map<FifoPriority, std::list<Order>::iterator>> sellFifoIndex;

    std::unordered_map<OrderID, OrderLocation> orderLookup;
    
    void insertIntoBook(const Order& order);
    void removeOrderStrict(OrderID id);
    void validateOrderRemoval(OrderID id) const;
public:
    void insertOrder(const Order& order);
    const Order *findOrder(OrderID id) const;
    void removeOrder(OrderID id);
    const Order *getBestBid() const;
    const Order *getBestAsk() const;
    void executeOrder(OrderID id, Quantity quantity);
    void cancelOrder(OrderID id);
};

