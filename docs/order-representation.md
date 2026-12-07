# Order Representation

## 1. Purpose

An `Order` represents an instruction to buy or sell a financial asset.

In the Limit Order Book Simulator, each order contains the information required to identify it, determine its trading properties, track its quantity, and manage its lifecycle.

The `Order` class represents the current state of an individual order. It does not manage order matching, book organization, or trade history.

These responsibilities belong to other components.

## 2. Data Types

The project uses the following type aliases:

```cpp
using Price = std::int64_t;
using Quantity = std::int64_t;
using OrderID = std::int64_t;
using Timestamp = std::chrono::system_clock::time_point;
```

### Why use integer types?

Prices and quantities are represented using integers rather than floating-point values.

This avoids floating-point precision issues when comparing prices and calculating quantities.

Prices are represented in integer monetary units rather than floating-point decimal values.

### Timestamp

The timestamp uses `std::chrono::system_clock::time_point`.

It records the time associated with the order and can support historical records and activity analysis.

Timestamp information is separate from the mechanism used to enforce FIFO priority.

## 3. Enumerations

### Side

```cpp
enum class Side {
    Buy,
    Sell
};
```

Defines the direction of the order:

- `Buy`: an instruction to purchase an asset.
- `Sell`: an instruction to sell an asset.

### OrderType

```cpp
enum class OrderType {
    Limit,
    Market
};
```

Defines how the order should be executed:

- `Limit`: specifies a price constraint.
- `Market`: attempts to execute against available liquidity without specifying a limit price.

`Side` and `OrderType` are independent properties. Therefore, all four combinations are valid.

|Side|Order Type|Meaning|
|---|---|---|
|Buy|Limit|Buy at the specified maximum price or lower.|
|Sell|Limit|Sell at the specified minimum price or higher.|
|Buy|Market|Buy against available sell liquidity.|
|Sell|Market|Sell against available buy liquidity.|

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

|Status|Meaning|
|---|---|
|`Original`|The order has not been executed.|
|`PartiallyFilled`|Some quantity has been executed, but quantity remains.|
|`Filled`|The entire original quantity has been executed.|
|`Canceled`|The order has been canceled and is no longer active.|

## 4. Order Fields

The `Order` class encapsulates its internal fields:

|Field|Type|Purpose|
|---|---|---|
|`id`|`OrderID`|Identifies the order.|
|`side`|`Side`|Determines whether it is a Buy or Sell order.|
|`type`|`OrderType`|Determines whether it is a Limit or Market order.|
|`status`|`OrderStatus`|Tracks the current lifecycle state.|
|`price`|`std::optional<Price>`|Stores the limit price when applicable.|
|`originalQuantity`|`Quantity`|Stores the initial submitted quantity.|
|`remainingQuantity`|`Quantity`|Tracks the quantity that has not been executed.|
|`timestamp`|`Timestamp`|Stores the order's associated time.|

The fields are private. External components access order information through public getters and modify its state through controlled operations.

## 5. Limit Price vs. Market Order

A Limit Order specifies a price constraint:

- A Buy Limit order cannot execute above its limit price.
- A Sell Limit order cannot execute below its limit price.

A Market Order does not specify a limit price. It attempts to execute immediately against available liquidity on the opposite side of the Order Book.

### Why use `std::optional<Price>`?

The price field uses `std::optional<Price>` to represent both possibilities explicitly.

|Order Type|Price|
|---|---|
|Limit|Must contain a valid positive price.|
|Market|Must contain `std::nullopt`.|

We rejected artificial values such as `LLONG_MAX` or `LLONG_MIN` to represent
