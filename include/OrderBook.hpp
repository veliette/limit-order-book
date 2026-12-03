#pragma once

#include "Order.hpp"

#include <list>
#include <map>
#include <unordered_map>

struct OrderLocation {
    Side side;
    Price price;
    std::list<Order>::iterator position;
};

void insertOrder(
    std::map<Price, std::list<Order>>& sellBook, 
    std::map<Price, std::list<Order>>& buyBook, 
    std::unordered_map<OrderID, OrderLocation>& orderLookup, 
    const Order& order
);

Order *findOrder(
    const std::unordered_map<OrderID, OrderLocation>& orderLookup, 
    OrderID orderID
);

void removeOrder(
    std::map<Price, std::list<Order>>& sellBook, 
    std::map<Price, std::list<Order>>& buyBook, 
    std::unordered_map<OrderID, OrderLocation>& orderLookup, 
    OrderID id
);


