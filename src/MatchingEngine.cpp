#include "MatchingEngine.hpp"

#include <algorithm>
#include <vector>
#include <chrono>
#include <stdexcept>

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

    if (type == OrderType::Limit) {
        if (side == Side::Buy) {
            Order incomingOrder = order;

            while (orderBook.getBestAsk() != nullptr && incomingOrder.getRemainingQuantity() > 0 &&
                orderBook.getBestAsk()->getPrice().value() <= order.getPrice().value()) {

                const Order *bestAsk = orderBook.getBestAsk();

                OrderID restingOrderID = bestAsk->getID();
                Price executionPrice = bestAsk->getPrice().value();
                
                Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestAsk->getRemainingQuantity());

                orderBook.executeOrder(restingOrderID, quantity);
                incomingOrder.execute(quantity);

                Trade trade(order.getID(), restingOrderID, executionPrice, quantity, std::chrono::system_clock::now());

                trades.push_back(trade);
            }

            if (incomingOrder.getRemainingQuantity() > 0)
                orderBook.insertOrder(incomingOrder);
        } else {
            Order incomingOrder = order;

            while (orderBook.getBestBid() != nullptr && incomingOrder.getRemainingQuantity() > 0 &&
                orderBook.getBestBid()->getPrice().value() >= order.getPrice().value()) {
                
                const Order *bestBid = orderBook.getBestBid();

                OrderID restingOrderID = bestBid->getID();
                Price executionPrice = bestBid->getPrice().value();
                
                Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestBid->getRemainingQuantity());

                orderBook.executeOrder(restingOrderID, quantity);
                incomingOrder.execute(quantity);

                Trade trade(restingOrderID, order.getID(), executionPrice, quantity, std::chrono::system_clock::now());

                trades.push_back(trade);
            }

            if (incomingOrder.getRemainingQuantity() > 0)
                orderBook.insertOrder(incomingOrder);
        }
    } else {
        if (side == Side::Buy) {
            Order incomingOrder = order;

            while (orderBook.getBestAsk() != nullptr && incomingOrder.getRemainingQuantity() > 0) {
                const Order *bestAsk = orderBook.getBestAsk();
                
                OrderID restingOrderID = bestAsk->getID();
                Price executionPrice = bestAsk->getPrice().value();
                
                Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestAsk->getRemainingQuantity());

                orderBook.executeOrder(restingOrderID, quantity);
                incomingOrder.execute(quantity);

                Trade trade(order.getID(), restingOrderID, executionPrice, quantity, std::chrono::system_clock::now());

                trades.push_back(trade);
            }

            if (incomingOrder.getRemainingQuantity() > 0)
                incomingOrder.cancel();
        } else {
            Order incomingOrder = order;

            while (orderBook.getBestBid() != nullptr && incomingOrder.getRemainingQuantity() > 0) {
                const Order *bestBid = orderBook.getBestBid();
                
                OrderID restingOrderID = bestBid->getID();
                Price executionPrice = bestBid->getPrice().value();
                
                Quantity quantity = std::min(incomingOrder.getRemainingQuantity(), bestBid->getRemainingQuantity());

                orderBook.executeOrder(restingOrderID, quantity);
                incomingOrder.execute(quantity);

                Trade trade(restingOrderID, order.getID(), executionPrice, quantity, std::chrono::system_clock::now());

                trades.push_back(trade);
            }

            if (incomingOrder.getRemainingQuantity() > 0)
                incomingOrder.cancel();
        }
    }
}
