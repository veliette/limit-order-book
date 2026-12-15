#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <stdexcept>

using Price = std::int64_t;
using Quantity = std::int64_t;
using OrderID = std::int64_t;
using Timestamp = std::chrono::system_clock::time_point;
using FifoPriority = std::uint64_t;

enum class OrderStatus { 
    Original,
    PartiallyFilled,
    Filled,
    Canceled
};

class OrderTestAccess;

enum class Side {
    Buy,
    Sell
};

enum class OrderType {
    Limit,
    Market
};

struct Order {
private:
    OrderStatus status;
    OrderID id;
    Side side;
    OrderType type;
    std::optional<Price> price;
    Quantity originalQuantity;
    Quantity remainingQuantity;
    Timestamp timestamp;
    std::optional<FifoPriority> fifoPriority;

    void assignFifoPriority(FifoPriority priority) {
        if (fifoPriority.has_value())
            throw std::logic_error("FIFO priority already assigned.");

        fifoPriority = priority;
    }

    friend class MatchingEngine;
    friend class OrderTestAccess;
public:
    Order(OrderID id, Side side, OrderType type, std::optional<Price> price, 
        Quantity originalQuantity)
        : status(OrderStatus::Original),
        id(id), 
        side(side), 
        type(type), 
        price(price), 
        originalQuantity(originalQuantity),
        remainingQuantity(originalQuantity), 
        timestamp(std::chrono::system_clock::now()),
        fifoPriority(std::nullopt)
    {
        if (side != Side::Buy && side != Side::Sell)
            throw std::invalid_argument("Invalid Order Side.");
        if (type != OrderType::Limit && type != OrderType::Market)
            throw std::invalid_argument("Invalid Order Type.");
        if (type == OrderType::Market && price.has_value())
            throw std::invalid_argument("Market Order with Price.");
        if (type == OrderType::Limit && !price.has_value())
            throw std::invalid_argument("Limit Order without Price.");
        if (id <= 0)
            throw std::invalid_argument("Not positive ID.");
        if (price.has_value() && price.value() <= 0)
            throw std::invalid_argument("Not positive Price.");
        if (originalQuantity <= 0)
            throw std::invalid_argument("Not positive Quantity.");
    }

    OrderStatus getStatus() const {
        return status;
    }

    OrderID getID() const {
        return id;
    }

    Side getSide() const {
        return side;
    }

    OrderType getType() const {
        return type;
    }

    std::optional<Price> getPrice() const {
        return price;
    }

    Quantity getOriginalQuantity() const {
        return originalQuantity;
    }

    Quantity getRemainingQuantity() const {
        return remainingQuantity;
    }

    const Timestamp& getTimestamp() const {
        return timestamp;
    }

    std::optional<FifoPriority> getFifoPriority() const {
        return fifoPriority;
    }

    bool canExecute(Quantity quantity) const {
        if (status == OrderStatus::Filled || status == OrderStatus::Canceled)
            return false;
        if (quantity <= 0 || quantity > remainingQuantity)
            return false;

        return true;
    }

    void execute(Quantity quantity) {
        if (status == OrderStatus::Filled || status == OrderStatus::Canceled)
            throw std::logic_error("Cannot execute a terminal order.");
        if (!canExecute(quantity))
            throw std::invalid_argument("Cannot execute this quantity.");
        
        remainingQuantity -= quantity;
        
        if (remainingQuantity == 0)
            status = OrderStatus::Filled;
        else
            status = OrderStatus::PartiallyFilled;
    }

    void cancel() {
        if (status == OrderStatus::Filled || status == OrderStatus::Canceled)
            throw std::logic_error("Cannot cancel a terminal order.");

        status = OrderStatus::Canceled;
    }
};
