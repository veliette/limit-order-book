# Financial Concepts

## Financial Market

A marketplace where participants buy and sell financial assets.

## Trading

The process of buying and selling financial assets.

## Orders

Instructions submitted by market participants specifying what they want to buy or sell and under which conditions.

An order contains information such as its side, type, price, and quantity.

## Order Types

### Limit Order

An order that specifies a maximum buying price or a minimum selling price.

A Buy Limit order can execute at its limit price or lower, while a Sell Limit order can execute at its limit price or higher.

Any unexecuted quantity may remain active in the Order Book.

### Market Order

An order that attempts to execute immediately against the best available prices on the opposite side of the Order Book.

A Market order does not specify a limit price.

If available liquidity is insufficient to execute the entire quantity, the remaining quantity is canceled in the current simulator implementation.

## Order Book

An organized record of active resting buy and sell orders.

Orders are grouped by price level and maintain time priority within each level.

### Bid

A price offered by a buyer.

### Ask

A price requested by a seller.

### Best Bid

The highest available buying price in the Order Book.

### Best Ask

The lowest available selling price in the Order Book.

### Spread

The difference between the best ask and the best bid.

`Spread = Best Ask - Best Bid`

The spread represents the gap between the highest price buyers are currently willing to pay and the lowest price sellers are currently willing to accept.

## Incoming and Resting Orders

### Incoming Order

An order currently being processed by the Matching Engine.

It is compared against compatible resting orders to determine whether an execution is possible.

### Resting Order

An active Limit order already stored in the Order Book, waiting for a compatible incoming order.

Resting orders provide the available liquidity against which incoming orders can execute.

## Order Matching

The process of identifying compatible buy and sell orders.

The Matching Engine compares incoming orders against the best available resting orders on the opposite side of the Order Book.

A match occurs when the incoming order's price conditions are compatible with the resting order's price.

For example:

- A Buy Limit order can match against a Sell order when its limit price is greater than or equal to the resting ask price.
- A Sell Limit order can match against a Buy order when its limit price is less than or equal to the resting bid price.

Market orders attempt to match against the best available prices without applying an incoming limit-price constraint.

## Price-Time Priority

A matching priority rule in which better prices are prioritized first.

Orders with the same price are prioritized by arrival time.

In this simulator:

- Buy orders prioritize the highest price.
- Sell orders prioritize the lowest price.
- Orders at the same price follow FIFO (First In, First Out) priority.

Price priority is maintained through ordered price levels, while FIFO priority is maintained through the insertion order of the lists within each price level.

## Partial Execution

Occurs when only part of an order's requested quantity is executed.

For each individual match, the executed quantity is determined by the smaller remaining quantity between the incoming and resting orders.

`Executed Quantity = min(Incoming Remaining Quantity, Resting Remaining Quantity)`

An order becomes partially filled when some, but not all, of its original quantity has been executed.

Its remaining quantity can participate in subsequent executions.

## Full Execution

Occurs when the entire remaining quantity of an order has been executed.

An order becomes fully filled when its remaining quantity reaches zero.

Fully executed resting orders are removed from the active Order Book.

## Execution Price

The price at which a matched transaction takes place.

In this simulator, executions occur at the resting order's price.

For example, if a resting Sell order has an asking price of 100 and an incoming Buy Limit order has a maximum price of 110, the execution occurs at 100.

## Trade

A record representing an individual executed transaction between a Buy order and a Sell order.

Each Trade records:

- The Buy order ID.
- The Sell order ID.
- The execution price.
- The executed quantity.
- The execution timestamp.

A single incoming order may generate multiple Trades when it matches against several resting orders.

Each successful match generates an independent Trade record.

## Liquidity

The availability of orders that can be executed in the market.

In a Limit Order Book, resting orders provide available liquidity.

Incoming orders consume liquidity when they execute against compatible resting orders.

An order that executes immediately against an existing resting order is commonly described as a liquidity-taking order.

An order that remains in the book and makes liquidity available to subsequent orders is commonly described as a liquidity-providing order.

## Maker and Taker

### Maker

A participant or order that provides liquidity by resting in the Order Book.

### Taker

A participant or order that consumes existing liquidity by executing against resting orders.

In the simulator, these concepts describe the roles of resting and incoming orders during matching.

The resting order provides the available liquidity, while the incoming order takes that liquidity when an execution occurs.
