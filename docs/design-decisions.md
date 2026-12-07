# Design Decisions

This document records important technical decisions made during the development of the project, including their rationale and the trade-offs considered.

## Decision Log

### Decision 001 — Project Language

**Decision:**

Use C++17 for the implementation.

**Reason:**

C++ provides control over memory management and data structures, making it suitable for exploring performance-oriented software and systems engineering.

---

### Decision 002 — Integer-Based Price and Quantity Representation

**Decision:**

Represent prices, quantities, and order IDs using integer types (`std::int64_t`) instead of floating-point values.

**Reason:**

Floating-point arithmetic can introduce precision errors when representing decimal values. Integer representation provides predictable arithmetic and comparisons, which are essential for order price comparisons and quantity calculations.

Prices are represented in integer units rather than floating-point monetary values.

---

### Decision 003 — Encapsulation of Order State

**Decision:**

Keep the internal state of `Order` private and expose controlled operations through public methods.

**Reason:**

An order must maintain valid state transitions throughout its lifecycle.

Execution and cancellation are handled through dedicated methods, allowing the `Order` class to validate operations and prevent invalid state modifications.

The order status is represented using the following states:

- `Original`
- `PartiallyFilled`
- `Filled`
- `Canceled`

---

### Decision 004 — Separate Buy and Sell Books

**Decision:**

Use two independent `std::map<Price, std::list<Order>>` structures: one for buy orders and another for sell orders.

**Reason:**

Buy and sell orders have different price priorities and should be managed independently.

Separating both sides simplifies best-price retrieval and prevents mixing orders with different trading directions.

---

### Decision 005 — Ordered Price Levels

**Decision:**

Use `std::map` to organize orders by price in ascending order.

**Reason:**

An ordered map maintains price levels in sorted order and allows efficient insertion, lookup, and removal of price levels.

With ascending ordering:

- The best bid is the highest buy price, retrieved using `rbegin()`.
- The best ask is the lowest sell price, retrieved using `begin()`.

This avoids searching through every price level to determine the best available price.

---

### Decision 006 — FIFO Priority Within Price Levels

**Decision:**

Use `std::list<Order>` to store orders belonging to the same price level.

New orders are inserted at the end of the list using `push_back()`, preserving their arrival order.

**Reason:**

Orders at the same price must preserve time priority: the order that arrived first has priority over later orders at that price.

A linked list also allows removal of a known order through its iterator without shifting the remaining elements.

FIFO priority is maintained through the insertion order of the list rather than by comparing order timestamps.

---

### Decision 007 — Order Lookup Index

**Decision:**

Maintain a separate `std::unordered_map<OrderID, OrderLocation>` to locate active orders.

Each `OrderLocation` stores:

- The order side.
- The order price.
- An iterator pointing to the order inside its corresponding price-level list.

**Reason:**

Searching for an order by ID through the entire book would require traversing multiple price levels and their order lists.

The lookup index provides average constant-time ID lookup and allows direct access to the corresponding list node for removal.

This avoids searching through the book when an order needs to be located, executed, or canceled.

---

### Decision 008 — Encapsulation of OrderBook

**Decision:**

Implement the order book as an `OrderBook` class that owns and manages its internal data structures.

The buy book, sell book, and order lookup index remain private.

External components interact with the book through its public interface.

**Reason:**

The internal data structures must remain consistent with one another.

Allowing external components to modify them directly could create invalid states, such as an order existing in the lookup index but not in its corresponding price level.

Encapsulation ensures that insertion, removal, execution, and cancellation are controlled by the `OrderBook` itself.

---

### Decision 009 — Controlled Order Access and Modification

**Decision:**

Methods that retrieve orders, such as `findOrder()`, `getBestBid()`, and `getBestAsk()`, return `const Order*`.

Order modifications are performed through dedicated `OrderBook` methods, such as `executeOrder()` and `cancelOrder()`.

**Reason:**

Returning mutable pointers would allow external components to modify orders without updating the book's internal structures.

Restricting access to read-only pointers protects the consistency of the book and keeps order modification under its responsibility.

---

### Decision 010 — Order Removal and Internal Validation

**Decision:**

Separate public order removal from strict internal removal.

- `removeOrder()` silently returns when the requested ID does not exist.
- `removeOrderStrict()` throws `std::logic_error` when the ID does not exist before delegating to the regular removal operation.

Both operations share the same underlying removal implementation.

**Reason:**

A request to remove a nonexistent order can be treated as a valid no-op when using the public removal interface.

However, internal operations such as execution and cancellation may rely on the assumption that an order has already been located. If that assumption is violated, it indicates an internal logic error that should not be silently ignored.

This distinction allows the public interface to remain tolerant while preserving stricter validation for internal operations.

---

### Decision 011 — OrderBook Owns Its Stored Orders

**Decision:**

When an order is inserted, `OrderBook` stores a copy of the provided `Order` object.

Subsequent execution and cancellation operations modify the copy stored inside the book.

**Reason:**

The book must manage the lifecycle of its own stored orders without depending on the lifetime or external state of the original objects supplied by callers.

This also means that changes to the original object do not automatically affect the copy stored in the book.

---

### Decision 012 — Removing Completed and Canceled Orders

**Decision:**

Automatically remove fully executed and canceled orders from the active OrderBook.

**Reason:**

The OrderBook is responsible for maintaining active resting orders.

An order that has been fully executed or canceled should no longer occupy a price level or remain in the active order lookup index.

Removing these orders also allows empty price levels to be cleaned up automatically.

The execution and cancellation operations therefore update both the order state and the book's internal structures.

---

### Decision 013 — Separation of Matching Responsibilities

**Decision:**

Implement the matching process in a dedicated `MatchingEngine` class rather than placing matching logic directly inside `OrderBook`.

**Reason:**

The OrderBook and MatchingEngine have different responsibilities.

- `OrderBook` stores and manages resting orders.
- `MatchingEngine` processes incoming orders and coordinates their execution against the available liquidity.

This separation prevents the OrderBook from becoming responsible for the complete trading process and keeps the matching algorithm independent from the underlying storage implementation.

---

### Decision 014 — Price-Time Priority During Matching

**Decision:**

Apply price-time priority when matching incoming orders against resting orders.

**Reason:**

The best available price must be matched first.

For incoming Buy orders, the lowest compatible Sell price has priority.

For incoming Sell orders, the highest compatible Buy price has priority.

When multiple resting orders have the same price, FIFO order is preserved through the insertion order of the corresponding `std::list<Order>`.

This combines the price ordering maintained by `std::map` with the time priority maintained by `std::list`.

---

### Decision 015 — Execution at the Resting Order's Price

**Decision:**

Execute each match at the price of the resting order rather than the incoming order.

**Reason:**

The resting order was already present in the OrderBook when the incoming order arrived.

Using the resting order's price preserves the price priority established by the existing book and determines a consistent execution price for each Trade.

For example, if a resting Sell order has a price of 100 and an incoming Buy Limit order has a maximum price of 110, the execution occurs at 100.

---

### Decision 016 — Incoming Order Isolation

**Decision:**

Process incoming orders using a local copy of the provided `Order` object.

The `processOrder()` method receives the incoming order as a constant reference and creates a local copy for execution.

**Reason:**

The MatchingEngine must be able to update the incoming order's remaining quantity and execution status without modifying the original object supplied by the caller.

This keeps the processing operation independent from the external object's state and lifetime.

It also ensures that the original order remains unchanged after processing.

---

### Decision 017 — Handling Residual Incoming Quantities

**Decision:**

Handle remaining quantities differently depending on the incoming order type.

- A partially executed Limit order is inserted into the OrderBook with its remaining quantity.
- An unfilled or partially filled Market order is not inserted into the OrderBook. Its remaining quantity is canceled.

**Reason:**

A Limit order specifies a price constraint and can remain active in the market when immediate execution is not possible.

A Market order does not specify a limit price and is intended to execute against currently available liquidity.

Placing an unexecuted Market order into the resting book would change its intended execution behavior.

This distinction ensures that each order type follows its corresponding execution rules.

---

### Decision 018 — Separate Trade Representation

**Decision:**

Represent each successful execution using a dedicated `Trade` class.

Each Trade stores:

- The Buy order ID.
- The Sell order ID.
- The execution price.
- The executed quantity.
- The execution timestamp.

**Reason:**

An Order represents an instruction to buy or sell, while a Trade represents an execution that has already occurred.

Keeping these concepts separate avoids mixing order lifecycle information with transaction records.

A single incoming order can match against multiple resting orders. Each individual match therefore generates a separate Trade record.

---

### Decision 019 — MatchingEngine Maintains Trade History

**Decision:**

Store generated Trade records in a `std::vector<Trade>` owned by the MatchingEngine.

Expose the records through a getter that returns a constant reference to the vector.

**Reason:**

The MatchingEngine must retain the executions generated during its lifetime.

A vector provides a straightforward way to append Trade records in chronological order and access them later.

Returning a constant reference avoids copying the entire collection and prevents external components from modifying the stored Trade records through the getter.

This implementation maintains execution records in memory for the lifetime of the MatchingEngine instance.

Extended historical storage and persistent trade records are outside the current implementation scope.

---

### Decision 020 — Non-Copyable MatchingEngine

**Decision:**

Disable copy construction and copy assignment for `MatchingEngine`.

**Reason:**

The MatchingEngine maintains a reference to an existing `OrderBook`.

Copying the engine could create ambiguity regarding the relationship between the copied engine, the referenced OrderBook, and the stored Trade history.

Disabling copying makes the ownership and reference relationship explicit and avoids unintended duplication of the engine's state.

---

## Execution History

### Decision 021 — Prepare-Before-Commit Strategy

Each trade execution must follow a preparation phase before modifying the state of the system.

The preparation phase includes:
- Identifying the participating orders.
- Calculating the execution price and quantity.
- Constructing the candidate Trade.
- Preparing the required history entries.
- Reserving the necessary memory.
- Preparing the removal of orders that may become fully filled.

Only after preparation succeeds can the execution be committed.

This approach minimizes the possibility of failures after modifying the state of the orders.

---

### Decision 022 — Prepare Order-to-Trade Index Entries Before Execution

The `orderTradeIndex` entries for both participating orders must be prepared before executing a trade.

If an order does not have an existing entry, one must be created during preparation.

Both vectors must have enough capacity to store the new `TradeID`.

If preparation fails, newly created empty entries must be cleaned up, and neither order may be modified.

---

### Decision 023 — Reserve Trade History Capacity Before Commit

The `trades` vector must reserve sufficient capacity before committing an execution.

The next `TradeID` is calculated using the current vector size:

```cpp
TradeID nextTradeID = trades.size();
```

The Trade is appended only after the execution has been successfully committed.

This prevents unconfirmed Trades from appearing in the execution history and preserves the relationship between a Trade and its vector index.

---

### Decision 024 — Separate Order Execution from Order Removal

Order execution and removal from the OrderBook must be separate operations.

Executing an order updates its remaining quantity and status. Removing an order deletes it from the OrderBook's internal structures.

MatchingEngine coordinates when these operations are committed, while OrderBook remains responsible for managing its internal containers and indexes.

This separation allows the engine to control the transaction without losing control of fully filled orders prematurely.

---

### Decision 025 — Joint Execution of Both Participating Orders

A Trade involves two orders: the incoming order and the resting order.

MatchingEngine must coordinate their execution as one logical operation.

Neither order may be left modified if the other cannot complete the same execution.

The incoming order continues to be processed through a local copy, preserving the original input order.

---

### Decision 026 — Separate Execution Validation from Modification

The Order class must provide two distinct operations:

```cpp
bool canExecute(Quantity quantity) const;

void execute(Quantity quantity);
```

- `canExecute()` validates whether an execution is possible without modifying the order.
- `execute()` performs the actual quantity and status updates.

MatchingEngine must validate both participating orders before committing either modification.

The `execute()` method must retain its own validation to preserve Order invariants independently of its caller.

---

### Decision 027 — Validation Rules for canExecute()

`canExecute()` returns `false` when:

- The requested quantity is zero or negative.
- The requested quantity exceeds the remaining quantity.
- The order is already Filled.
- The order is Canceled.

It returns `true` only when the requested execution is valid.

This method must never modify the order.

### Decision 028 — Calculate Trade Data Once During Preparation

The execution quantity and price must be calculated once during the preparation phase.

The execution quantity is:

```cpp
trade = min(incoming, resting);
```

The execution price follows the resting order's price (maker price).

The candidate Trade stores the calculated values, which must be reused when updating both orders and recording the execution history.

This ensures that the quantities recorded in the Trade match the quantities deducted from the participating orders.

---

### Decision 29 — Non-Throwing Commit Phase

The transaction must perform all potentially throwing preparation operations before modifying the participating orders.

The preparation phase includes:
- Constructing the candidate Trade.
- Preparing the order-to-trade index entries.
- Reserving sufficient capacity in the required containers.
- Validating both participating orders.
- Preparing any required OrderBook removal operations.

Once preparation succeeds, the commit phase should consist exclusively of operations that are guaranteed not to throw under the established invariants.

These operations include:
- Updating the remaining quantities and statuses of both orders.
- Appending the Trade to the execution history.
- Appending its TradeID to both order history vectors.
- Removing fully filled orders from the OrderBook.

If an operation cannot provide the required exception guarantee, its implementation must be redesigned or provided with an appropriate rollback mechanism.

This approach minimizes the need for rollback by preventing failures after the transaction begins modifying the system state.
