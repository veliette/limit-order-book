#pragma once

#include "Order.hpp"
#include "OrderBook.hpp"
#include "Trade.hpp"

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using TradeID = std::size_t;

class MatchingEngine {
private:
    std::vector<Trade> trades;
    std::unordered_set<OrderID> knownOrderIDs;
    std::unordered_map<OrderID, std::vector<TradeID>> orderTradeIndex;

    OrderBook& orderBook;
    FifoPriority nextFifoPriority = 1;

    void recordTrade(const Trade& trade);
public:
    MatchingEngine(OrderBook& orderBook)
        : orderBook(orderBook) { }

    MatchingEngine(const MatchingEngine&) = delete;
    MatchingEngine& operator=(const MatchingEngine&) = delete;

    void processOrder(const Order& order);

    const std::vector<Trade>& getTrades() const;

    const Trade *getTradeByID(TradeID id) const;

    std::optional<std::vector<TradeID>> getTradesForOrder(OrderID id) const;
};

