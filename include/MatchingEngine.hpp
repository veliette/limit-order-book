#pragma once

#include "Order.hpp"
#include "OrderBook.hpp"
#include "Trade.hpp"

#include <vector>

class MatchingEngine {
private:
    std::vector<Trade> trades;
    OrderBook& orderBook;
public:
    MatchingEngine(OrderBook& orderBook)
        : orderBook(orderBook) { }

    const std::vector<Trade>& getTrades() const;

    MatchingEngine(const MatchingEngine&) = delete;
    MatchingEngine& operator=(const MatchingEngine&) = delete;

    void processOrder(const Order& order);
};

