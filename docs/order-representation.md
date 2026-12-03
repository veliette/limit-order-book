# Order Representation — Structure, Fields & Validation

## 1. Overview

An `Order` represents an instruction to buy or sell a specific quantity of an asset.

It stores the information required by the Limit Order Book and Matching Engine to process orders, track their execution progress, and manage their lifecycle.

The `Order` structure is responsible for maintaining its own state and enforcing basic validity rules. It does not handle order matching, book insertion, or trade generation.

## 2. Data Types and Enumerations

The implementation uses fixed-width integer types for prices, quantities, and identifiers.

```cpp
using Price = std::int64_t;
using Quantity = std::int64_t;
using OrderID = std::int64_t;
using Timestamp = std::chrono::system_clock::time_point;
```

Prices are represented using integer units rather than floating-point values to avoid precision issues during price comparisons.

The following enumerations define the order's properties:

```cpp
enum class Side {
    Buy,
    Sell
};

enum class OrderType {
    Limit,
    Market
};

enum class OrderStatus {
    Original,
    PartiallyFilled,
    Filled,
    Canceled
};
```

`Side` and `OrderType` represent independent properties. An order can be either a Buy or Sell, regardless of whether it is a Limit or Market order.

## 3. Order Fields

Each order contains the following information:

| Field | Type | Description |
|---|---|---|
| `id` | `OrderID` | Unique identifier assigned to the order |
| `side` | `Side` | Buy or Sell |
| `type` | `OrderType` | Limit or Market |
| `price` | `std::optional<Price>` | Limit price, or `std::nullopt` for Market orders |
| `originalQuantity` | `Quantity` | Initial quantity requested |
| `remainingQuantity` | `Quantity` | Quantity that has not yet been executed |
| `timestamp` | `Timestamp` | Time at which the order was created |
| `status` | `OrderStatus` | Current lifecycle state |

All fields are private. Public getters provide read access, while domain methods control changes to the order's execution state.

## 4. Limit and Market Orders

The `price` field uses `std::optional<Price>` to distinguish between Limit and Market orders.

- **Limit Order:** requires a positive price. It can execute only at its limit price or better.
- **Market Order:** has no price (`std::nullopt`) and executes against available liquidity at the best available prices.

Market orders are processed immediately and never rest in the order book. If available liquidity is insufficient, the
