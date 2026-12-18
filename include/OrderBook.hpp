#pragma once

#include "Order.hpp"

#include <list>
#include <map>
#include <optional>
#include <unordered_map>

struct OrderBook {
private:
    friend class OrderBookTestAccess;
    friend class MatchingEngine;

    struct OrderLocation {
        Side side;
        Price price;
        std::list<Order>::iterator position;
    };

    struct OrderRemovalPreparation {
        std::unordered_map<OrderID, OrderLocation>::iterator orderIt;

        std::map<Price, std::list<Order>>::iterator bookLevel;
        std::map<Price, std::map<FifoPriority, std::list<Order>::iterator>>::iterator fifoLevel;

        std::map<FifoPriority, std::list<Order>::iterator>::iterator fifoPosition;
    };

    struct OrderExecutionPreparation {
        Order *order;
        Quantity quantity;
        std::optional<OrderRemovalPreparation> preparation;
    };
    
    std::map<Price, std::list<Order>> buyBook;
    std::map<Price, std::list<Order>> sellBook;

    std::map<Price, std::map<FifoPriority, std::list<Order>::iterator>> buyFifoIndex;
    std::map<Price, std::map<FifoPriority, std::list<Order>::iterator>> sellFifoIndex;

    std::unordered_map<OrderID, OrderLocation> orderLookup;
    
    void insertIntoBook(const Order& order);
    
    OrderRemovalPreparation prepareOrderRemoval(OrderID id);
    void commitOrderRemoval(const OrderRemovalPreparation& preparation);

    OrderExecutionPreparation prepareExecution(OrderID id, Quantity quantity);
    void commitExecution(const OrderExecutionPreparation& preparation);

    void removeOrderStrict(OrderID id);
public:
    void insertOrder(const Order& order);
    void removeOrder(OrderID id);
    void executeOrder(OrderID id, Quantity quantity);
    void cancelOrder(OrderID id);

    const Order *findOrder(OrderID id) const;
    const Order *getBestBid() const;
    const Order *getBestAsk() const;
};

