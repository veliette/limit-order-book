#pragma once

#include "Order.hpp"

#include <stdexcept>

class Trade {
private:
    OrderID buyOrderID;
    OrderID sellOrderID;
    Price price;
    Quantity quantity;
    Timestamp timestamp;
public:
    Trade(OrderID buyOrderID, OrderID sellOrderID, Price price, Quantity quantity, 
        Timestamp timestamp)
        : buyOrderID(buyOrderID),
        sellOrderID(sellOrderID), 
        price(price), 
        quantity(quantity),
        timestamp(timestamp)
    {
        if (buyOrderID <= 0)
            throw std::invalid_argument("Not positive Buy Order ID.");
        if (sellOrderID <= 0)
            throw std::invalid_argument("Not positive Sell Order ID.");
        if (price <= 0)
            throw std::invalid_argument("Not positive Price.");
        if (quantity <= 0)
            throw std::invalid_argument("Not positive Quantity.");
    }

    OrderID getBuyOrderID() const {
        return buyOrderID;
    }

    OrderID getSellOrderID() const {
        return sellOrderID;
    }

    Price getPrice() const {
        return price;
    }

    Quantity getQuantity() const {
        return quantity;
    }

    const Timestamp& getTimestamp() const {
        return timestamp;
    }
};
