#pragma once

#include "Order.hpp"
#include "OrderBook.hpp"
#include "Trade.hpp"
#include "TradingTypes.hpp"
#include "ProcessOrderResult.hpp"

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class MatchingEngine {
private:
    friend class MatchingEngineTestAccess;

    struct TradeRecordingPreparation {
        TradeID tradeID;

        std::unordered_map<OrderID, std::vector<TradeID>>::iterator buyIt;
        std::unordered_map<OrderID, std::vector<TradeID>>::iterator sellIt;
    };

    struct ExecutionPreparation {
        OrderBook::OrderExecutionPreparation orderPreparation;
        Trade trade;
        TradeRecordingPreparation tradePreparation;
    };

    std::vector<Trade> trades;
    std::unordered_set<OrderID> knownOrderIDs;
    std::unordered_map<OrderID, std::vector<TradeID>> orderTradeIndex;

    OrderBook& orderBook;
    FifoPriority nextFifoPriority = 1;

    TradeRecordingPreparation prepareTradeRecording(const Trade& trade);
    void commitTradeRecording(const Trade& trade, const TradeRecordingPreparation& preparation);

    ExecutionPreparation prepareExecution(const Order& incomingOrder, OrderID restingOrderID, Price executionPrice, Quantity quantity);
    void commitExecution(Order& incomingOrder, const ExecutionPreparation& preparation);
public:
    MatchingEngine(OrderBook& orderBook)
        : orderBook(orderBook) { }

    MatchingEngine(const MatchingEngine&) = delete;
    MatchingEngine& operator=(const MatchingEngine&) = delete;

    ProcessOrderResult processOrder(const Order& order);

    const std::vector<Trade>& getTrades() const;

    const Trade *getTradeByID(TradeID id) const;

    std::optional<std::vector<TradeID>> getTradesForOrder(OrderID id) const;
};

