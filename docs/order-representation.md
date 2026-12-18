# Order and Trade Representation

## 1. Purpose

The Limit Order Book Simulator uses two fundamental data structures to represent market activity: `Order` and `Trade`.

An `Order` represents an instruction to buy or sell a financial asset. A `Trade` represents an execution resulting from the interaction between a compatible buy order and sell order.

These classes have distinct responsibilities:

- `Order` stores the information required to identify an order, determine its trading properties, track its quantity, and manage its lifecycle.
- `Trade` records the details of an executed transaction, including the participating orders, execution price, quantity, and timestamp.

Neither class manages the complete matching process or the organization of the Order Book. Those responsibilities belong to the `MatchingEngine` and `OrderBook` components.

## 2. Data Types

The project uses the following type aliases:

```cpp
using Price = std::int64_t;
using Quantity = std::int64_t;
using OrderID = std::int64_t;
using Timestamp = std::chrono::system_clock::time_point;
using FifoPriority = std::uint64_t;
```

### Why use integer types?

Prices and quantities are represented using integers rather than floating-point values.

This avoids floating-point precision issues when comparing prices and calculating quantities.

Prices are represented in integer monetary units rather than floating-point decimal values.

### Timestamp

The timestamp uses `std::chrono::system_clock::time_point`.

It records the time associated with an order or trade and can support historical records and activity analysis.

Timestamp information is separate from the mechanism used to enforce FIFO priority.

## 3. Enumerations

### Side

```cpp
enum class Side {
    Buy,
    Sell
};
```

Defines the direction of an order:

- `Buy`: an instruction to purchase an asset.
- `Sell`: an instruction to sell an asset.

### OrderType

```cpp
enum class OrderType {
    Limit,
    Market
};
```

Defines how an order should be executed:

- `Limit`: specifies a price constraint.
- `Market`: attempts to execute against available liquidity without specifying a limit price.

`Side` and `OrderType` are independent properties. Therefore, all four combinations are valid.

| Side | Order Type | Meaning |
|---|---|---|
| Buy | Limit | Buy at the specified maximum price or lower. |
| Sell | Limit | Sell at the specified minimum price or higher. |
| Buy | Market | Buy against available sell liquidity. |
| Sell | Market | Sell against available buy liquidity. |

### OrderStatus

```cpp
enum class OrderStatus {
    Original,
    PartiallyFilled,
    Filled,
    Canceled
};
```

Represents the current lifecycle state of an order.

| Status | Meaning |
|---|---|
| `Original` | The order has not been executed. |
| `PartiallyFilled` | Some quantity has been executed, but quantity remains. |
| `Filled` | The entire original quantity has been executed. |
| `Canceled` | The order has been canceled and is no longer active. |

## 4. Order Fields

The `Order` class encapsulates its internal fields:

| Field | Type | Purpose |
|---|---|---|
| `id` | `OrderID` | Identifies the order. |
| `side` | `Side` | Determines whether it is a Buy or Sell order. |
| `type` | `OrderType` | Determines whether it is a Limit or Market order. |
| `status` | `OrderStatus` | Tracks the current lifecycle state. |
| `price` | `std::optional<Price>` | Stores the limit price when applicable. |
| `originalQuantity` | `Quantity` | Stores the initial submitted quantity. |
| `remainingQuantity` | `Quantity` | Tracks the quantity that has not been executed. |
| `timestamp` | `Timestamp` | Stores the order's associated time. |
| `fifoPriority` | `std::optional<FifoPriority>` | Stores the order's FIFO priority when it has been assigned. |

The fields are private. External components access order information through public getters and modify its state through controlled operations.

### FIFO Priority

FIFO priority determines the position of an order among orders at the same price level.

Unlike timestamps, FIFO priority is explicitly assigned by the Matching Engine and is independent of the order's creation time.

Once assigned, an order's FIFO priority is preserved while it remains part of the active Order Book. The architecture is designed to preserve this priority if an order is temporarily removed and later reinserted, although interrupted-order recovery and resumption are still pending implementation.

The priority is represented using `std::optional<FifoPriority>`, allowing an order to exist before receiving its FIFO priority.

## 5. Limit Price vs. Market Order

A Limit Order specifies a price constraint:

- A Buy Limit order cannot execute above its limit price.
- A Sell Limit order cannot execute below its limit price.

A Market Order does not specify a limit price. It attempts to execute immediately against available liquidity on the opposite side of the Order Book.

### Why use `std::optional<Price>`?

The price field uses `std::optional<Price>` to represent both possibilities explicitly.

| Order Type | Price |
|---|---|
| Limit | Must contain a valid positive price. |
| Market | Must contain `std::nullopt`. |

We rejected artificial values such as `LLONG_MAX` or `LLONG_MIN` to represent the absence of a price.

Using `std::optional<Price>` makes the distinction explicit and prevents special numeric values from being interpreted as actual prices.

## 6. Order Quantity and Execution State

Each order maintains two quantity values:

- `originalQuantity`: the quantity initially submitted.
- `remainingQuantity`: the quantity that has not yet been executed.

The executed quantity can be derived as:

    Executed Quantity = Original Quantity - Remaining Quantity

For example, consider an order submitted with an original quantity of 100 units.

| Event | Original Quantity | Remaining Quantity | Executed Quantity | Status |
|---|---:|---:|---:|---|
| Order created | 100 | 100 | 0 | Original |
| First execution | 100 | 60 | 40 | PartiallyFilled |
| Second execution | 100 | 25 | 75 | PartiallyFilled |
| Final execution | 100 | 0 | 100 | Filled |

The `execute()` operation updates the remaining quantity and changes the order status accordingly.

An order becomes `Filled` when its remaining quantity reaches zero.

A canceled order retains its original and remaining quantities, allowing its executed quantity to be derived. Its individual executions remain recorded in the Trade history maintained by the Matching Engine.

## 7. Order Lifecycle

An order begins in the `Original` state.

Depending on its execution and cancellation, it can transition through the following states:

```text
Original
   |
   | Partial execution
   v
PartiallyFilled
   |
   | Additional execution
   v
Filled

Original ---------> Filled
   |                 Full execution
   |
   | Cancellation
   v
Canceled

PartiallyFilled
   |
   | Cancellation
   v
Canceled
```

`Filled` and `Canceled` are terminal states.

An order cannot be executed after reaching either terminal state.

When an incoming Limit order is not fully executed, its remaining quantity can be inserted into the Order Book as a resting order.

When an incoming Market order cannot be fully executed, its unfilled remaining quantity is canceled rather than inserted into the Order Book.

These behaviors are managed by the MatchingEngine and do not change the terminal-state rules of the Order class.

## 8. Trade Representation

A `Trade` represents an individual execution between a Buy order and a Sell order.

Unlike an `Order`, which represents an instruction to trade, a `Trade` records a transaction that has already been executed by the Matching Engine.

The `Trade` class stores the following fields:

| Field | Type | Purpose |
|---|---|---|
| `buyOrderID` | `OrderID` | Identifies the Buy order involved in the execution. |
| `sellOrderID` | `OrderID` | Identifies the Sell order involved in the execution. |
| `price` | `Price` | Records the execution price. |
| `quantity` | `Quantity` | Records the executed quantity. |
| `timestamp` | `Timestamp` | Records the execution time. |

The class encapsulates these fields and exposes them through public getters.

The Matching Engine stores generated Trades in a `std::vector<Trade>`. Each Trade is identified by a `TradeID`, represented by `std::size_t` and assigned according to its position in the execution history.

### Trade Validation

The `Trade` constructor validates its essential attributes:

- Buy order ID must be positive.
- Sell order ID must be positive.
- Execution price must be positive.
- Execution quantity must be positive.

A Trade cannot represent an execution with invalid identifiers, price, or quantity.

### Execution Price

The simulator executes compatible orders at the resting order's price.

This means that the price recorded in a Trade corresponds to the price of the order that was already present in the Order Book.

### Trade Quantity

The executed quantity for each matching operation is determined by:

    Executed Quantity = min(Incoming Remaining Quantity, Resting Remaining Quantity)

This ensures that neither order is executed beyond its remaining quantity.

## 9. Relationship Between Orders and Trades

A single incoming order can interact with multiple resting orders.

Consequently, one order may generate multiple Trade records during its execution.

For example, consider a Buy order with a quantity of 100 units matching against three resting Sell orders:

| Sell Order | Price | Available Quantity | Executed Quantity |
|---|---:|---:|---:|
| Order 1 | 100 | 30 | 30 |
| Order 2 | 105 | 40 | 40 |
| Order 3 | 110 | 50 | 30 |

The incoming Buy order generates three Trades:

| Trade | Buy Order ID | Sell Order ID | Execution Price | Quantity |
|---|---:|---:|---:|---:|
| Trade 1 | 10 | 1 | 100 | 30 |
| Trade 2 | 10 | 2 | 105 | 40 |
| Trade 3 | 10 | 3 | 110 | 30 |

The Buy order is fully executed, while the third Sell order retains 20 units.

Each Trade records one individual execution and identifies both participating orders.

### Order vs. Trade

| Aspect | Order | Trade |
|---|---|---|
| Represents | An instruction to buy or sell. | An executed transaction. |
| Lifecycle | Can be Original, PartiallyFilled, Filled, or Canceled. | Represents an execution that has already occurred. |
| Quantity | Tracks original and remaining quantities. | Stores the executed quantity. |
| Price | May contain a limit price or no price for Market orders. | Always contains an execution price. |
| Participants | Represents one submitted order. | Identifies one Buy order and one Sell order. |
| Responsibility | Order state and lifecycle. | Execution record. |

### Order-to-Trade Index

The Matching Engine maintains an auxiliary index that associates each accepted OrderID with the TradeIDs generated by that order.

This allows the system to retrieve an order's execution history without scanning the entire Trade collection.

The query distinguishes between:

- An unknown OrderID, which returns `std::nullopt`.
- An accepted order with no executions, which returns an empty vector.
- An accepted order with executions, which returns the corresponding TradeIDs.

### Processing Results

The Matching Engine reports the outcome of processing an incoming order through the `ProcessOrderResult` structure.

It contains:

| Field | Type | Purpose |
|---|---|---|
| `order` | `Order` | Stores the resulting state of the processed order. |
| `status` | `ProcessingStatus` | Indicates whether processing completed, partially completed, or failed. |
| `confirmedTrades` | `std::vector<TradeID>` | Stores the identifiers of executions confirmed during processing. |
| `error` | `std::exception_ptr` | Stores the captured exception when processing fails. |

The processing status can have three values:

| Status | Meaning |
|---|---|
| `Completed` | The incoming order was processed successfully. |
| `PartiallyProcessed` | At least one execution was confirmed, but a later processing step failed. |
| `Failed` | Processing failed before any execution was confirmed. |

A partially processed order retains the executions that were already committed. These executions are not rolled back when a subsequent step fails.

The returned Order reflects the state reached during processing. This allows the caller to inspect the remaining quantity and the confirmed executions.

`ProcessOrderResult` reports processing progress; it does not implement persistent interrupted-order storage or automatic resumption.

## 10. Component Responsibilities

The representation of orders and trades is separated from the mechanisms that manage and execute them.

- **Order:** maintains the attributes, lifecycle, and assigned FIFO priority of an individual order.
- **OrderBook:** stores and manages resting orders, including their price-level organization and auxiliary FIFO indexes used to preserve queue priority.
- **MatchingEngine:** processes incoming orders, coordinates matching, updates resting orders, and generates Trade records.
- **Trade:** stores the details of each completed execution.
- **ProcessOrderResult:** reports the outcome of incoming order processing, including the resulting Order, confirmed TradeIDs, processing status, and captured exception.

The Matching Engine maintains generated Trades in insertion order during its lifetime. Each Trade receives a TradeID based on its position in this execution history.

This separation allows order representation, book management, matching logic, execution records, and processing outcomes to evolve independently.
