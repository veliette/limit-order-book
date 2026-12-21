#include "MatchingEngine.hpp"

#include <algorithm>
#include <chrono>
#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>


MatchingEngine::TradeRecordingPreparation MatchingEngine::prepareTradeRecording(const Trade& trade) {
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

    if (trades.size() == trades.max_size())
        throw std::length_error("Trade history capacity exceeded.");
    if (buyTrades.size() == buyTrades.max_size() || sellTrades.size() == sellTrades.max_size())
        throw std::length_error("Order Trade Index capacity exceeded.");

    trades.reserve(trades.size() + 1);
    buyTrades.reserve(buyTrades.size() + 1);
    sellTrades.reserve(sellTrades.size() + 1);

    return TradeRecordingPreparation{tradeID, buyIt, sellIt};
}

void MatchingEngine::commitTradeRecording(const Trade& trade, const MatchingEngine::TradeRecordingPreparation& preparation) {
    trades.push_back(trade);

    preparation.buyIt->second.push_back(preparation.tradeID);
    preparation.sellIt->second.push_back(preparation.tradeID);
}

MatchingEngine::ExecutionPreparation MatchingEngine::prepareExecution(const Order& incomingOrder, OrderID restingOrderID, Price executionPrice, Quantity quantity) {
    OrderID buyOrderID = (incomingOrder.getSide() == Side::Buy) ? incomingOrder.getID() : restingOrderID;
    OrderID sellOrderID = (incomingOrder.getSide() == Side::Buy) ? restingOrderID : incomingOrder.getID();

    if (!incomingOrder.canExecute(quantity))
        throw std::logic_error("Incoming order cannot execute the requested quantity.");

    auto orderPreparation = orderBook.prepareExecution(restingOrderID, quantity);

    Trade trade(buyOrderID, sellOrderID, executionPrice, quantity, std::chrono::system_clock::now());

    auto tradePreparation = prepareTradeRecording(trade);

    return ExecutionPreparation{std::move(orderPreparation), std::move(trade), std::move(tradePreparation)};
}

void MatchingEngine::commitExecution(Order& incomingOrder, const MatchingEngine::ExecutionPreparation& preparation) {
    orderBook.commitExecution(preparation.orderPreparation);
    incomingOrder.execute(preparation.trade.getQuantity());
    commitTradeRecording(preparation.trade, preparation.tradePreparation);
}

ProcessOrderResult MatchingEngine::processExistingOrder(Order incomingOrder) {
    OrderType type = incomingOrder.getType();
    Side side = incomingOrder.getSide();

    std::vector<TradeID> confirmedTrades;

    try {
        if (type == OrderType::Limit) {
            if (side == Side::Buy) {
                while (orderBook.getBestAsk() != nullptr && incomingOrder.getRemainingQuantity() > 0 &&
                    orderBook.getBestAsk()->getPrice().value() <= incomingOrder.getPrice().value()) {

                    const Order *bestAsk = orderBook.getBestAsk();
                    OrderID restingOrderID = bestAsk->getID();
                    Price executionPrice = bestAsk->getPrice().value();
                    
                    Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestAsk->getRemainingQuantity());

                    auto preparation = prepareExecution(incomingOrder, restingOrderID, executionPrice, quantity);

                    if (confirmedTrades.size() == confirmedTrades.max_size())
                        throw std::length_error("Confirmed Trades capacity exceeded.");

                    confirmedTrades.reserve(confirmedTrades.size() + 1);

                    commitExecution(incomingOrder, preparation);
                    confirmedTrades.push_back(preparation.tradePreparation.tradeID);
                }
            } else {
                while (orderBook.getBestBid() != nullptr && incomingOrder.getRemainingQuantity() > 0 &&
                    orderBook.getBestBid()->getPrice().value() >= incomingOrder.getPrice().value()) {
                    
                    const Order *bestBid = orderBook.getBestBid();
                    OrderID restingOrderID = bestBid->getID();
                    Price executionPrice = bestBid->getPrice().value();
                    
                    Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestBid->getRemainingQuantity());

                    auto preparation = prepareExecution(incomingOrder, restingOrderID, executionPrice, quantity);

                    if (confirmedTrades.size() == confirmedTrades.max_size())
                        throw std::length_error("Confirmed Trades capacity exceeded.");

                    confirmedTrades.reserve(confirmedTrades.size() + 1);

                    commitExecution(incomingOrder, preparation);
                    confirmedTrades.push_back(preparation.tradePreparation.tradeID);
                }
            }

            if (incomingOrder.getRemainingQuantity() > 0) {
                if (!incomingOrder.getFifoPriority().has_value()) {
                    if (nextFifoPriority == std::numeric_limits<FifoPriority>::max())
                        throw std::length_error("Next Fifo Priority capacity exceeded.");

                    incomingOrder.assignFifoPriority(nextFifoPriority);
                    nextFifoPriority++;
                }

                orderBook.insertOrder(incomingOrder);
            }
        } else {
            if (side == Side::Buy) {
                while (orderBook.getBestAsk() != nullptr && incomingOrder.getRemainingQuantity() > 0) {
                    const Order *bestAsk = orderBook.getBestAsk();
                    OrderID restingOrderID = bestAsk->getID();
                    Price executionPrice = bestAsk->getPrice().value();
                    
                    Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestAsk->getRemainingQuantity());

                    auto preparation = prepareExecution(incomingOrder, restingOrderID, executionPrice, quantity);

                    if (confirmedTrades.size() == confirmedTrades.max_size())
                        throw std::length_error("Confirmed Trades capacity exceeded.");
                        
                    confirmedTrades.reserve(confirmedTrades.size() + 1);

                    commitExecution(incomingOrder, preparation);
                    confirmedTrades.push_back(preparation.tradePreparation.tradeID);
                }
            } else {
                while (orderBook.getBestBid() != nullptr && incomingOrder.getRemainingQuantity() > 0) {
                    const Order *bestBid = orderBook.getBestBid();
                    OrderID restingOrderID = bestBid->getID();
                    Price executionPrice = bestBid->getPrice().value();
                    
                    Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestBid->getRemainingQuantity());

                    auto preparation = prepareExecution(incomingOrder, restingOrderID, executionPrice, quantity);

                    if (confirmedTrades.size() == confirmedTrades.max_size())
                        throw std::length_error("Confirmed Trades capacity exceeded.");

                    confirmedTrades.reserve(confirmedTrades.size() + 1);

                    commitExecution(incomingOrder, preparation);
                    confirmedTrades.push_back(preparation.tradePreparation.tradeID);
                }
            }
            
            if (incomingOrder.getRemainingQuantity() > 0)
                incomingOrder.cancel();
        }
    } catch(...) {
        return ProcessOrderResult{std::move(incomingOrder), confirmedTrades.empty() ? ProcessingStatus::Failed : 
            ProcessingStatus::PartiallyProcessed, std::move(confirmedTrades), std::current_exception()};
    }

    return ProcessOrderResult{std::move(incomingOrder), ProcessingStatus::Completed, std::move(confirmedTrades), nullptr};
}

ProcessOrderResult MatchingEngine::processOrder(const Order& order) {
    if (order.getStatus() == OrderStatus::Filled || order.getStatus() == OrderStatus::Canceled)
        throw std::invalid_argument("Invalid Status for Processing.");
    if (order.getRemainingQuantity() <= 0)
        throw std::invalid_argument("Invalid Remaining Quantity for Processing.");

    OrderType type = order.getType();
    Side side = order.getSide();

    if (side != Side::Buy && side != Side::Sell)
        throw std::invalid_argument("Invalid Order Side.");
    if (type != OrderType::Limit && type != OrderType::Market)
        throw std::invalid_argument("Invalid Order Type.");

    Order incomingOrder = order;

    auto [tradeIt, tradeInserted] = orderTradeIndex.try_emplace(incomingOrder.getID());

    if (!tradeInserted)
        throw std::invalid_argument("Duplicated Order ID.");
    
    try {
        auto idInserted = knownOrderIDs.insert(incomingOrder.getID()).second;

        if (!idInserted)
            throw std::invalid_argument("Duplicated Order ID.");
    } catch (...) {
        orderTradeIndex.erase(tradeIt);
        throw;
    }

    InterruptedOrder interrupted{incomingOrder, 0, nullptr, false};

    std::unordered_map<OrderID, InterruptedOrder>::iterator interruptedIt;
    bool interruptedInserted;

    try {
        auto resultInsertion = interruptedOrders.try_emplace(incomingOrder.getID(), std::move(interrupted));

        interruptedIt = resultInsertion.first;
        interruptedInserted = resultInsertion.second;
    } catch (...) {
        orderTradeIndex.erase(tradeIt);
        throw;
    }

    if (!interruptedInserted) {
        orderTradeIndex.erase(tradeIt);
        throw std::invalid_argument("Duplicated Interrupted Order ID.");
    }

    ProcessOrderResult result = processExistingOrder(incomingOrder);

    if (result.error) {
        interruptedIt->second.order = result.order;
        interruptedIt->second.lastError = result.error;
    } else {
        interruptedOrders.erase(interruptedIt);
    }

    return result;
}

ProcessOrderResult MatchingEngine::resumeInterruptedOrder(OrderID id) {
    auto it = interruptedOrders.find(id);

    if (it == interruptedOrders.end())
        throw std::invalid_argument("Order is not interrupted.");
    if (it->second.blocked)
        throw std::logic_error("Interrupted order is blocked.");

    Order incomingOrder = it->second.order;
    ProcessOrderResult result = processExistingOrder(incomingOrder);

    if (result.error) {
        it->second.order = result.order;
        it->second.lastError = result.error;
        it->second.failedAttempts++;

        if (it->second.failedAttempts >= 3)
            it->second.blocked = true;
    } else {
        interruptedOrders.erase(it);
    }

    return result;
}

bool MatchingEngine::unblockInterruptedOrder(OrderID id) {
    auto it = interruptedOrders.find(id);

    if (it == interruptedOrders.end())
        return false;
    if (!it->second.blocked)
        return false;

    it->second.failedAttempts = 0;
    it->second.blocked = false;

    return true;
}

std::optional<std::vector<TradeID>> MatchingEngine::getTradesForOrder(OrderID id) const {
    auto it = orderTradeIndex.find(id);

    if (it == orderTradeIndex.end())
        return std::nullopt;

    return it->second;
}

const std::vector<Trade>& MatchingEngine::getTrades() const {
    return trades;
}

const Trade *MatchingEngine::getTradeByID(TradeID id) const {
    if (id >= trades.size())
        throw std::invalid_argument("Invalid Trade Index.");

    return &(trades[id]);
}

