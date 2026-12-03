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

Market orders are processed immediately and never rest in the order book. If available liquidity is insufficient, the unexecuted remainder is canceled.

## 5. Quantity Tracking

Two quantities are maintained:

- `originalQuantity`: the initial requested quantity.
- `remainingQuantity`: the quantity still awaiting execution.

The executed quantity is derived rather than stored:

```cpp
Quantity executedQuantity =
    originalQuantity - remainingQuantity;
```

This avoids storing redundant information that could become inconsistent.

Cancellation does not reverse previous executions or modify `remainingQuantity`.

## 6. Order Lifecycle

An order can transition through the following states:

| Current State | Event | New State |
|---|---|---|
| Original | Partial execution | PartiallyFilled |
| Original | Full execution | Filled |
| Original | Cancellation | Canceled |
| PartiallyFilled | Remaining quantity executed | Filled |
| PartiallyFilled | Cancellation | Canceled |

`Filled` and `Canceled` are terminal states. No further execution or cancellation is allowed after an order reaches either state.

### Execution

The `execute(Quantity quantity)` method:

1. Rejects execution if the order is already Filled or Canceled.
2. Requires a positive execution quantity.
3. Rejects quantities greater than the remaining quantity.
4. Updates `remainingQuantity`.
5. Sets the status to `Filled` if no quantity remains, or `PartiallyFilled` otherwise.

### Cancellation

The `cancel()` method changes the order status to `Canceled`, provided the order is not already Filled or Canceled.

It does not modify the remaining quantity.

## 7. Validation Rules

The constructor enforces the following rules:

| Property | Validation |
|---|---|
| Side | Must be `Buy` or `Sell` |
| Order type | Must be `Limit` or `Market` |
| Limit price | Must be present and positive |
| Market price | Must be `std::nullopt` |
| Original quantity | Must be positive |
| Initial remaining quantity | Must equal original quantity |

Order IDs are assigned externally by a sequential ID allocator. Positivity and uniqueness are therefore responsibilities of the ID allocation mechanism, not the `Order` constructor.

Execution methods enforce additional quantity and lifecycle constraints.

## 8. Exception Handling

The implementation distinguishes between invalid input and invalid operations:

| Exception | Used when |
|---|---|
| `std::invalid_argument` | Constructor receives invalid data or an execution quantity is invalid |
| `std::logic_error` | An operation is attempted in an invalid lifecycle state |

Examples:

- Constructing a Limit order without a price throws `std::invalid_argument`.
- Executing zero or more than the remaining quantity throws `std::invalid_argument`.
- Executing an already Filled order throws `std::logic_error`.
- Canceling an already Canceled order throws `std::logic_error`.

## 9. Design Decisions

- **Encapsulation:** order fields are private; state changes occur through domain methods.
- **Integer-based prices:** avoids floating-point precision problems.
- **Optional price:** represents the absence of a price for Market orders.
- **Derived execution quantity:** avoids redundant state.
- **Explicit lifecycle states:** makes valid and invalid transitions clear.
- **External ID allocation:** separates identity generation from order representation.
- **FIFO priority:** will be determined by insertion order within each price level in the Order Book. Timestamps are retained as order metadata and are not used as the primary FIFO comparison mechanism.

## 10. Scope and Responsibilities

The `Order` component is responsible for:

- Storing order information.
- Enforcing construction constraints.
- Tracking execution progress.
- Managing lifecycle transitions.
- Preventing invalid state changes.

The following responsibilities belong to other components:

- Price-time priority and order storage: `OrderBook`.
- Matching incoming orders: `MatchingEngine`.
- Recording executions: `Trade` representation and trade history.
- Assigning unique IDs: external ID allocator.

This separation keeps the `Order` component independent from the matching and storage mechanisms.
