#include "MatchingEngine.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <unordered_set>
#include <vector>

void MatchingEngine::recordTrade(const Trade& trade) {
    OrderID buyOrderID = trade.getBuyOrderID();
    OrderID sellOrderID = trade.getSellOrderID();
    TradeID tradeID = trades.size();

    if (buyOrderID == sellOrderID)
        throw std::logic_error("Trade cannot involve the same order twice.");

    auto buyIt = orderTradeIndex.find(buyOrderID);
    auto sellIt = orderTradeIndex.find(sellOrderID);

    if (buyIt == orderTradeIndex.end() || sellIt == orderTradeIndex.end())
        throw std::logic_error("Order missing from Trade Index.");
    
    auto& buyTrades = buyIt->second;
    auto& sellTrades = sellIt->second;


    trades.reserve(trades.size() + 1);
    buyTrades.reserve(buyTrades.size() + 1);
    sellTrades.reserve(sellTrades.size() + 1);

    trades.push_back(trade);
    buyTrades.push_back(tradeID);
    sellTrades.push_back(tradeID);
}

const std::vector<Trade>& MatchingEngine::getTrades() const {
    return trades;
}

void MatchingEngine::processOrder(const Order& order) {
    if (order.getStatus() == OrderStatus::Filled || order.getStatus() == OrderStatus::Canceled)
        throw std::invalid_argument("Invalid Status for Processing.");
    if (order.getRemainingQuantity() <= 0)
        throw std::invalid_argument("Invalid Remaining Quantity for Processing.");

    OrderType type = order.getType();
    Side side = order.getSide();

    Order incomingOrder = order;

    auto [tradeIt, tradeInserted] = orderTradeIndex.try_emplace(incomingOrder.getID());

    if (!tradeInserted)
        throw std::invalid_argument("Duplicated Order ID.");
    
    try {
        auto [idIt, idInserted] = knownOrderIDs.insert(incomingOrder.getID());

        if (!idInserted)
            throw std::invalid_argument("Duplicated Order ID.");
    } catch (...) {
        orderTradeIndex.erase(tradeIt);
        throw;
    }

    if (type == OrderType::Limit) {
        if (side == Side::Buy) {
            while (orderBook.getBestAsk() != nullptr && incomingOrder.getRemainingQuantity() > 0 &&
                orderBook.getBestAsk()->getPrice().value() <= incomingOrder.getPrice().value()) {

                const Order *bestAsk = orderBook.getBestAsk();

                OrderID restingOrderID = bestAsk->getID();
                Price executionPrice = bestAsk->getPrice().value();
                
                Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestAsk->getRemainingQuantity());

                orderBook.executeOrder(restingOrderID, quantity);
                incomingOrder.execute(quantity);

                Trade trade(incomingOrder.getID(), restingOrderID, executionPrice, quantity, std::chrono::system_clock::now());
                recordTrade(trade);
            }
        } else {
            while (orderBook.getBestBid() != nullptr && incomingOrder.getRemainingQuantity() > 0 &&
                orderBook.getBestBid()->getPrice().value() >= incomingOrder.getPrice().value()) {
                
                const Order *bestBid = orderBook.getBestBid();

                OrderID restingOrderID = bestBid->getID();
                Price executionPrice = bestBid->getPrice().value();
                
                Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestBid->getRemainingQuantity());

                orderBook.executeOrder(restingOrderID, quantity);
                incomingOrder.execute(quantity);

                Trade trade(restingOrderID, incomingOrder.getID(), executionPrice, quantity, std::chrono::system_clock::now());
                recordTrade(trade);
            }
        }
        if (incomingOrder.getRemainingQuantity() > 0) {
            incomingOrder.assignFifoPriority(nextFifoPriority);
            nextFifoPriority++;
            orderBook.insertOrder(incomingOrder);
        }
    } else {
        if (side == Side::Buy) {
            while (orderBook.getBestAsk() != nullptr && incomingOrder.getRemainingQuantity() > 0) {
                const Order *bestAsk = orderBook.getBestAsk();
                
                OrderID restingOrderID = bestAsk->getID();
                Price executionPrice = bestAsk->getPrice().value();
                
                Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestAsk->getRemainingQuantity());

                orderBook.executeOrder(restingOrderID, quantity);
                incomingOrder.execute(quantity);

                Trade trade(incomingOrder.getID(), restingOrderID, executionPrice, quantity, std::chrono::system_clock::now());
                recordTrade(trade);
            }
        } else {
            while (orderBook.getBestBid() != nullptr && incomingOrder.getRemainingQuantity() > 0) {
                const Order *bestBid = orderBook.getBestBid();
                
                OrderID restingOrderID = bestBid->getID();
                Price executionPrice = bestBid->getPrice().value();
                
                Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestBid->getRemainingQuantity());

                orderBook.executeOrder(restingOrderID, quantity);
                incomingOrder.execute(quantity);

                Trade trade(restingOrderID, incomingOrder.getID(), executionPrice, quantity, std::chrono::system_clock::now());
                recordTrade(trade);
            }
        }
        if (incomingOrder.getRemainingQuantity() > 0)
            incomingOrder.cancel();
    }
}

const Trade *MatchingEngine::getTradeByID(TradeID id) const {
    if (id >= trades.size())
        throw std::invalid_argument("Invalid Trade Index.");

    return &(trades[id]);
}

std::optional<std::vector<TradeID>> MatchingEngine::getTradesForOrder(OrderID id) const {
    auto it = orderTradeIndex.find(id);

    if (it == orderTradeIndex.end())
        return std::nullopt;

    return it->second;
}
