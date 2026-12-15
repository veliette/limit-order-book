# Design Decisions

This document records important technical decisions made during the development of the project, including their rationale and the trade-offs considered.

## Decision Log

### Decision 001. Project Language

**Decision:**

Use C++17 for the implementation.

**Reason:**

C++ provides control over memory management and data structures, making it suitable for exploring performance-oriented software and systems engineering.

---

### Decision 002. Integer-Based Price and Quantity Representation

**Decision:**

Represent prices, quantities, and order IDs using integer types (`std::int64_t`) instead of floating-point values.

**Reason:**

Floating-point arithmetic can introduce precision errors when representing decimal values. Integer representation provides predictable arithmetic and comparisons, which are essential for order price comparisons and quantity calculations.

Prices are represented in integer units rather than floating-point monetary values.

---

### Decision 003. Encapsulation of Order State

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

### Decision 004. Separate Buy and Sell Books

**Decision:**

Use two independent `std::map<Price, std::list<Order>>` structures: one for buy orders and another for sell orders.

**Reason:**

Buy and sell orders have different price priorities and should be managed independently.

Separating both sides simplifies best-price retrieval and prevents mixing orders with different trading directions.

---

### Decision 005. Ordered Price Levels

**Decision:**

Use `std::map` to organize orders by price in ascending order.

**Reason:**

An ordered map maintains price levels in sorted order and allows efficient insertion, lookup, and removal of price levels.

With ascending ordering:

- The best bid is the highest buy price, retrieved using `rbegin()`.
- The best ask is the lowest sell price, retrieved using `begin()`.

This avoids searching through every price level to determine the best available price.

---

### Decision 006. FIFO Priority Within Price Levels

**Decision:**

Use `std::list<Order>` to store orders belonging to the same price level.

Order placement within each list is determined by the order's assigned `FifoPriority`. The auxiliary FIFO index identifies the correct insertion position, allowing orders to be inserted according to their original time priority.

**Reason:**

Orders at the same price must preserve time priority: the order with the earliest FIFO priority must remain ahead of later orders, even when an interrupted order is reinserted.

A linked list allows insertion and removal at known positions through iterators without shifting the remaining elements.

FIFO priority is maintained through the explicit priority ordering represented by the auxiliary index, rather than relying exclusively on insertion order.

---

### Decision 007. Order Lookup Index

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

### Decision 008. Encapsulation of OrderBook

**Decision:**

Implement the order book as an `OrderBook` class that owns and manages its internal data structures.

The buy book, sell book, and order lookup index remain private.

External components interact with the book through its public interface.

**Reason:**

The internal data structures must remain consistent with one another.

Allowing external components to modify them directly could create invalid states, such as an order existing in the lookup index but not in its corresponding price level.

Encapsulation ensures that insertion, removal, execution, and cancellation are controlled by the `OrderBook` itself.

---

### Decision 009. Controlled Order Access and Modification

**Decision:**

Methods that retrieve orders, such as `findOrder()`, `getBestBid()`, and `getBestAsk()`, return `const Order*`.

Order modifications are performed through dedicated `OrderBook` methods, such as `executeOrder()` and `cancelOrder()`.

**Reason:**

Returning mutable pointers would allow external components to modify orders without updating the book's internal structures.

Restricting access to read-only pointers protects the consistency of the book and keeps order modification under its responsibility.

---

### Decision 010. Order Removal and Internal Validation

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

### Decision 011. OrderBook Owns Its Stored Orders

**Decision:**

When an order is inserted, `OrderBook` stores a copy of the provided `Order` object.

Subsequent execution and cancellation operations modify the copy stored inside the book.

**Reason:**

The book must manage the lifecycle of its own stored orders without depending on the lifetime or external state of the original objects supplied by callers.

This also means that changes to the original object do not automatically affect the copy stored in the book.

---

### Decision 012. Removing Completed and Canceled Orders

**Decision:**

Automatically remove fully executed and canceled orders from the active OrderBook.

**Reason:**

The OrderBook is responsible for maintaining active resting orders.

An order that has been fully executed or canceled should no longer occupy a price level or remain in the active order lookup index.

Removing these orders also allows empty price levels to be cleaned up automatically.

The execution and cancellation operations therefore update both the order state and the book's internal structures.

---

### Decision 013. Separation of Matching Responsibilities

**Decision:**

Implement the matching process in a dedicated `MatchingEngine` class rather than placing matching logic directly inside `OrderBook`.

**Reason:**

The OrderBook and MatchingEngine have different responsibilities.

- `OrderBook` stores and manages resting orders.
- `MatchingEngine` processes incoming orders and coordinates their execution against the available liquidity.

This separation prevents the OrderBook from becoming responsible for the complete trading process and keeps the matching algorithm independent from the underlying storage implementation.

---

### Decision 014. Price-Time Priority During Matching

**Decision:**

Apply price-time priority when matching incoming orders against resting orders.

**Reason:**

The best available price must be matched first.

For incoming Buy orders, the lowest compatible Sell price has priority.

For incoming Sell orders, the highest compatible Buy price has priority.

When multiple resting orders have the same price, FIFO order is determined by their assigned FifoPriority.

The auxiliary ordered FIFO index identifies the correct insertion position in the corresponding std::list<Order>, preserving the original priority even when an order is reinserted.

This combines the price ordering maintained by `std::map` with the time priority maintained by `std::list`.

---

### Decision 015. Execution at the Resting Order's Price

**Decision:**

Execute each match at the price of the resting order rather than the incoming order.

**Reason:**

The resting order was already present in the OrderBook when the incoming order arrived.

Using the resting order's price preserves the price priority established by the existing book and determines a consistent execution price for each Trade.

For example, if a resting Sell order has a price of 100 and an incoming Buy Limit order has a maximum price of 110, the execution occurs at 100.

---

### Decision 016. Incoming Order Isolation

**Decision:**

Process incoming orders using a local copy of the provided `Order` object.

The `processOrder()` method receives the incoming order as a constant reference and creates a local copy for execution.

**Reason:**

The MatchingEngine must be able to update the incoming order's remaining quantity and execution status without modifying the original object supplied by the caller.

This keeps the processing operation independent from the external object's state and lifetime.

It also ensures that the original order remains unchanged after processing.

---

### Decision 017. Handling Residual Incoming Quantities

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

### Decision 018. Separate Trade Representation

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

### Decision 019. MatchingEngine Maintains Trade History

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

### Decision 020. Non-Copyable MatchingEngine

**Decision:**

Disable copy construction and copy assignment for `MatchingEngine`.

**Reason:**

The MatchingEngine maintains a reference to an existing `OrderBook`.

Copying the engine could create ambiguity regarding the relationship between the copied engine, the referenced OrderBook, and the stored Trade history.

Disabling copying makes the ownership and reference relationship explicit and avoids unintended duplication of the engine's state.

---

## Execution History

### Decision 021. Prepare-Before-Commit Strategy

**Status:** Planned.

**Decision:**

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

### Decision 022. Prepare Order-to-Trade Index Entries Before Execution Strategy

**Status:** Planned.

**Decision:**

The `orderTradeIndex` entries for both participating orders must be prepared before executing a trade.

If an order does not have an existing entry, one must be created during preparation.

Both vectors must have enough capacity to store the new `TradeID`.

If preparation fails, newly created empty entries must be cleaned up, and neither order may be modified.

---

### Decision 023. Reserve Trade History Capacity Before Commit Strategy

**Status:** Partially implemented.

**Decision:**

The `trades` vector must reserve sufficient capacity before committing an execution.

The next `TradeID` is calculated using the current vector size:

```cpp
TradeID nextTradeID = trades.size();
```

The Trade is appended only after the execution has been successfully committed.

This prevents unconfirmed Trades from appearing in the execution history and preserves the relationship between a Trade and its vector index.

---

### Decision 024 — Separate Order Execution from Order Removal Strategy

**Status:** Partially implemented.

**Decision:**

Order execution and removal from the OrderBook must be separate operations.

Executing an order updates its remaining quantity and status. Removing an order deletes it from the OrderBook's internal structures.

MatchingEngine coordinates when these operations are committed, while OrderBook remains responsible for managing its internal containers and indexes.

This separation allows the engine to control the transaction without losing control of fully filled orders prematurely.

---

### Decision 025. Joint Execution of Both Participating Orders Strategy

**Status:** Partially implemented.

**Decision:**

A Trade involves two orders: the incoming order and the resting order.

MatchingEngine must coordinate their execution as one logical operation.

Neither order may be left modified if the other cannot complete the same execution.

The incoming order continues to be processed through a local copy, preserving the original input order.

---

### Decision 026. Separate Execution Validation from Modification

**Status:** Partially implemented — Order-level validation and execution methods implemented; transactional coordination pending.

**Decision:**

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

### Decision 027. Validation Rules for canExecute()

**Status:** Implemented.

**Decision:**

`canExecute()` returns `false` when:

- The requested quantity is zero or negative.
- The requested quantity exceeds the remaining quantity.
- The order is already Filled.
- The order is Canceled.

It returns `true` only when the requested execution is valid.

This method must never modify the order.

---

### Decision 028. Calculate Trade Data Once During Preparation Strategy

**Status:** Partially implemented.

**Decision:**

The execution quantity and price must be calculated once during the preparation phase.

The execution quantity is:

```cpp
trade = min(incoming, resting);
```

The execution price follows the resting order's price (maker price).

The candidate Trade stores the calculated values, which must be reused when updating both orders and recording the execution history.

This ensures that the quantities recorded in the Trade match the quantities deducted from the participating orders.

---

### Decision 029. Non-Throwing Commit Phase Strategy

**Status:** Planned.

**Decision:**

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

---

## Execution History — Transaction Safety and Integrity

### Decision 030. Temporary Copies for Transaction Preparation Strategy

**Status:** Planned.

**Decision:**

Temporary copies may be used during preparation to calculate and validate the expected resulting state without modifying the original orders.

The preparation phase calculates the expected remaining quantities and statuses of both participating orders.

The original orders remain unchanged until commit.

Temporary copies are preparation tools only. They must not replace the original orders indiscriminately, since the OrderBook maintains references and iterators associated with its stored orders.

---

### Decision 031. Safe Order Removal During Commit Strategy

**Status:** Partially implemented.

**Decision:**

OrderBook already handles order removal, empty price-level cleanup, and updates to its internal order index.

This functionality must be reviewed and adapted to guarantee safe removal during the transaction commit phase.

The implementation must ensure that:

- All required order information is captured before removal.
- Iterators and pointers are never accessed after becoming invalid.
- The order list, price-level map, and internal order index remain consistent.
- Removal does not require new memory allocations.

Order removal remains the responsibility of OrderBook.

---

### Decision 032. Cleanup of Empty Index Entries Strategy

**Status:** Planned.

**Decision:**

Every entry in `orderTradeIndex` must contain at least one TradeID.

If preparation creates new entries and subsequently fails, those entries must be removed.

Pre-existing entries must never be removed during cleanup.

This preserves the invariant that the index contains only actual execution relationships.

---

### Decision 033. Order Acceptance Semantics

**Status:** Partially implemented — unique OrderID registration implemented; acceptance semantics require verification.

**Decision:**

An order is considered accepted when:

1. It passes the initial validation.
2. Its OrderID is successfully registered in `knownOrderIDs`.

Once accepted, its OrderID remains permanently reserved, even if processing later fails.

Order acceptance does not imply successful execution.

---

### Decision 034. Error Handling and Recovery Policy Strategy

**Status:** Planned.

**Decision:**

Errors are divided into two categories:

**Recoverable errors:**
- The failed preparation is cleaned up.
- No participating order is modified.
- Processing may continue with the next matching attempt, provided the engine's state remains consistent.

**Non-recoverable errors:**
- The current `processOrder()` operation is interrupted.
- Any incomplete modifications belonging to the current Trade must be reverted if necessary.
- The exception is propagated.

Previously committed Trades remain valid and are not rolled back.

---

### Decision 035. Recoverable Error Classification Strategy

**Status:** Planned.

**Decision:**

Not every exception is considered recoverable.

A failure may be treated as recoverable only when the engine can establish that the failed operation did not compromise its invariants.

Examples of non-recoverable failures include:

- Memory allocation failures such as `std::bad_alloc`.
- Internal index inconsistencies.
- Violations of established invariants.

The implementation must not catch arbitrary exceptions and continue processing without verifying the resulting state.

---

### Decision 036. Preparation Resource Tracking and Cleanup Strategy

**Status:** Planned.

**Decision:**

Each Trade preparation must track the resources and index entries it creates.

If preparation fails:

- Newly created index entries are removed.
- Pre-existing entries remain untouched.
- Reserved vector capacity does not need to be released.

Reserved capacity changes the internal storage capacity, not the logical contents of the history. It may be reused by subsequent operations.

---

### Decision 037. TradePreparation Structure Strategy

**Status:** Planned.

**Decision:**

A private auxiliary structure named `TradePreparation` will represent the temporary state required for one Trade transaction.

It exists only during the preparation and commit process.

Its purpose is to organize the information needed to validate and execute a Trade without modifying the actual state prematurely.

---

### Decision 038. Transaction Management Ownership Strategy

**Status:** Planned.

**Decision:**

All Trade transaction management belongs to MatchingEngine.

MatchingEngine is responsible for:

- Preparing Trades.
- Validating participating orders.
- Reserving required resources.
- Committing executions.
- Updating execution history and indexes.
- Cleaning up failed preparations.
- Managing transaction errors.

TradePreparation is only an auxiliary structure. It does not introduce a separate transaction-management class.

OrderBook remains responsible for managing its internal order structures.

---

### Decision 039. TradePreparation Data Scope Strategy

**Status:** Planned.

**Decision:**

TradePreparation stores only the information required to prepare, validate, and commit a Trade.

Its data includes:

1. The candidate Trade.
2. Buyer and seller OrderIDs.
3. The execution quantity.
4. Expected remaining quantities for both orders.
5. Expected order statuses after execution.
6. The candidate TradeID.
7. Information about newly created index entries that must be cleaned up if preparation fails.
8. Information required to remove fully executed resting orders.

It must not become a second representation of the participating orders.

---

### Decision 040. TradeID Assignment During Preparation

**Status:** Partially implemented — TradeID generation from trades.size() implemented; preparation-phase assignment pending.

**Decision:**

TradeID is calculated during preparation using:

`trades.size()`

This value is only a candidate ID until the Trade is successfully committed.

If preparation fails, the candidate ID is never used and may be assigned to the next preparation.

This preserves consecutive TradeIDs without requiring an additional counter.

---

### Decision 041. TradeID Stability During Transaction

**Status:** Implemented.

**Decision:**

No other operation may modify `trades` between preparation and commit.

MatchingEngine processes orders sequentially, and the Trade history is modified only when a Trade is recorded.

Therefore, the candidate TradeID remains valid throughout the transaction.

---

### Decision 042. Order-to-Trade Index Registration

**Status:** Implemented.

**Decision:**

Every accepted order receives an entry in `orderTradeIndex`, even if it has not generated any Trades.

- Newly accepted orders initially have an empty execution history.
- Each committed Trade adds its TradeID to the corresponding buyer and seller entries.
- The order's ID remains reserved in `knownOrderIDs`, regardless of whether it generated executions.

This allows the MatchingEngine to distinguish between orders that have no execution history and OrderIDs that were never registered.

---

### Decision 043. Trade History Consistency Invariants Strategy

**Status:** Planned.

**Decision:**

Every committed Trade must satisfy the following invariants:

1. It appears exactly once in `trades`.
2. Its TradeID appears in the buyer's execution index.
3. The same TradeID appears in the seller's execution index.
4. Neither index contains duplicate references to that Trade.
5. Both indexes reference the same valid Trade.

These invariants must be verified through automated tests.

---

### Decision 044. Append-Only and Read-Only Trade History

**Status:** Implemented.

**Decision:**

The public interface must not allow existing Trade history to be modified.

The history follows an append-only model:

- Trades cannot be deleted.
- Existing Trades cannot be modified.
- Trades cannot be reordered.
- Execution indexes can only grow.
- Queries provide read-only access to historical information.

This preserves the integrity of the execution record.

---

### Decision 045. Invalid TradeID Query Handling

**Status:** Implemented.

**Decision:**

`getTradeByID()` returns `nullptr` when the requested TradeID is outside the valid range of the Trade history.

An invalid query does not throw an exception or modify the engine's state.

---

### Decision 046. Unknown Order History Query

**Status:** Implemented.

**Decision:**

`getTradesForOrder()` returns `std::nullopt` when the requested OrderID has no entry in `orderTradeIndex`.

This distinguishes between:

- Orders that were never accepted, which return `std::nullopt`.
- Orders that were accepted but generated no executions, which return an empty vector.
- Orders that generated executions, which return a vector containing their TradeIDs.

The query only retrieves execution relationships. It does not inspect `knownOrderIDs`.

---

### Decision 047. Chronological Ordering Clarification Strategy

**Status:** Planned.

**Decision:**

The chronological order of the execution history is defined by Trade commit order, not necessarily by timestamp comparison.

Since Trades are appended to `trades`, and their IDs are appended to each participating order's index, chronological ordering is preserved naturally.

This clarifies the existing chronological-order decisions without introducing a separate ordering mechanism.

---

### Decision 048. Transaction Integrity Testing Strategy

**Status:** Planned.

**Decision:**

The testing plan must include transaction failure and consistency scenarios.

Tests should verify that:

1. Failed index preparation does not leave empty entries.
2. Failed Trade preparation does not modify participating orders.
3. Previously committed Trades remain intact if a later preparation fails.
4. Successful commits update both participating order indexes.
5. Fully executed resting orders are correctly removed from OrderBook.
6. Partially executed resting orders preserve their FIFO position.

Controlled failure simulation, such as fault injection, should be considered for testing exceptional scenarios like allocation failures.

---

## Decision 049. Interrupted Order Preservation Strategy

**Status:** Planned — not implemented.

**Decision:**

If a non-recoverable error occurs while processing an incoming order:

- Previously committed Trades remain valid and are not rolled back.
- The Trade currently being prepared is not committed.
- The incoming order preserves its remaining quantity and execution history.
- The order is not automatically canceled or inserted into the OrderBook.
- The order is preserved in an interrupted state for later inspection and resumption.
- No automatic re-matching takes place after the interruption.

The MatchingEngine must retain enough information to recover the interrupted order even though `processOrder()` uses a local copy of the incoming order.

---

## Decision 050. Interrupted Order Resumption Strategy

**Status:** Planned — not implemented.

**Decision:**

An interrupted order can be resumed from its remaining quantity.

- It keeps its original `OrderID`.
- Its previously committed executions and Trade history remain unchanged.
- It is not registered again in `knownOrderIDs`.
- Resumption continues matching from the remaining quantity.
- Resumption does not create a new order or erase previous execution history.

The order must follow the normal matching rules for its original type and side.

---

## Decision 051. Interrupted Order Recovery Ownership Strategy

**Status:** Planned — not implemented.

**Decision:**

The MatchingEngine is solely responsible for managing interrupted orders and their recovery.

It must provide a controlled way to resume an interrupted order, potentially through an interface such as:

`resumeInterruptedOrder(OrderID id)`

The recovery operation must verify that the requested order exists, is interrupted, and is not already being processed.

No separate recovery manager is required.

---

## Decision 052. Market Order Resumption Semantics Strategy

**Status:** Planned — not implemented.

**Decision:**

An interrupted Market Order retains its original order type when resumed.

- It attempts to match against currently available compatible liquidity.
- It does not become a Limit Order.
- It is not inserted into the OrderBook.
- If processing completes normally and liquidity is insufficient, its remaining quantity is canceled.
- If another non-recoverable error occurs, it remains interrupted with its remaining quantity preserved.

Cancellation due to insufficient liquidity only occurs after a normal completion of the matching process, not merely because a technical interruption occurred.

---

## Decision 053. Limit Order Resumption Semantics Strategy

**Status:** Planned — not implemented.

**Decision:**

An interrupted Limit Order retains its original order type, side, limit price, and remaining quantity.

When resumed:

- It attempts to match against compatible available liquidity.
- If processing completes normally with remaining quantity, it is inserted into the appropriate side of the OrderBook.
- If another non-recoverable error occurs, it remains interrupted and is not inserted into the OrderBook.
- Its previous executions and Trade history remain unchanged.

---

## Decision 054. FIFO Priority Preservation During Resumption Strategy

**Status:** Planned — not implemented.

**Decision:**

An interrupted Limit Order preserves its original FIFO priority.

- Resuming an order does not assign it a new priority.
- If the order is reinserted into the OrderBook, it must recover its original position relative to orders at the same price.
- Orders arriving while it is interrupted must still be accepted and processed normally.
- An interrupted order must never block the MatchingEngine from processing other incoming orders.
- Reinsertion must use the preserved priority rather than blindly appending the order to the end of the price level.

The system must preserve enough priority information to reconstruct the order's original FIFO position.

---

## Decision 055. Repeated Interruption and Engine Availability Strategy

**Status:** Planned — not implemented.

**Decision:**

If an interrupted order encounters another non-recoverable error during resumption:

- It returns to the interrupted state.
- Its remaining quantity, execution history, `OrderID`, and original FIFO priority remain preserved.
- It is not canceled or automatically inserted into the OrderBook.
- It may be resumed again later.
- The MatchingEngine continues accepting and processing independent incoming orders while the order remains interrupted.
- Recovery of one order must not block the processing of unrelated orders.

The MatchingEngine must support repeated recovery attempts without losing the consistency of previously committed Trades or the order's preserved state.

---

## Decision 056. Interrupted Order Preservation Under Resource Exhaustion Strategy

**Status:** Planned — not implemented.

**Decision:**

- The MatchingEngine must preserve interrupted orders after non-recoverable errors whenever sufficient resources are available.
- `std::bad_alloc` is an explicit exception to this preservation guarantee.
- If memory allocation fails, the engine must not attempt additional dynamic allocations solely to preserve the interrupted order.
- The exception must propagate.
- The system does not guarantee interrupted-order recovery after memory exhaustion.

---

## Decision 057. Interrupted Order Storage Structure Strategy

**Status:** Planned — not implemented.

**Decision:**

The MatchingEngine maintains an `interruptedOrders` container:

`std::unordered_map<OrderID, InterruptedOrder> interruptedOrders;`

The auxiliary structure is:

```cpp
struct InterruptedOrder {
    Order order;
};
```

- `Order` retains all information belonging to the order, including its remaining quantity, type, side, price, ID, timestamp, and optional FIFO priority.
- `OrderID` provides direct lookup.
- MatchingEngine owns the storage and recovery process.
- No separate recovery structure duplicates information already maintained by `Order`.

---

## Decision 058. Interrupted Order Removal After Resumption Strategy

**Status:** Planned — not implemented.

**Decision:**

An order is removed from `interruptedOrders` only after its resumption completes normally.

- A Limit Order with remaining quantity is inserted into the appropriate OrderBook level and then removed from interrupted storage.
- A fully executed Limit Order is removed from interrupted storage.
- A fully executed Market Order is removed from interrupted storage.
- A Market Order with remaining quantity is canceled and removed from interrupted storage.
- If another non-recoverable error occurs, other than the explicit memory-exhaustion exception, the order remains interrupted.
- The transfer of a Limit Order from interrupted storage to the OrderBook must not leave the order lost if insertion fails.

---

## Decision 059. Global FIFO Priority Sequence

**Status:** Partially Implemented — FIFO sequence implemented; overflow protection pending.

**Decision:**

The MatchingEngine uses one global FIFO priority sequence rather than independent counters for each price level.

- FIFO priorities are globally unique.
- Priority values are assigned in increasing order.
- The global sequence is used to compare the relative arrival order of resting orders.
- Price priority remains the primary matching rule.
- FIFO priority determines order within the same price level.
- The sequence does not imply that OrderIDs must be ordered or sequential.

Priority assignment occurs upon an order's first insertion into the OrderBook, as clarified by Decision 62.

---

## Decision 060. FIFO Priority Stored in Order

**Status:** Partially Implemented — FIFO priority storage and assignment implemented; interruption and resumption preservation pending.

**Decision:**

- `Order` stores its FIFO priority as an optional property.
- `OrderID` and `FifoPriority` are independent properties with different purposes.
- MatchingEngine is responsible for assigning FIFO priority.
- An order without a FIFO priority has not yet rested in the OrderBook.
- Once assigned, the priority remains unchanged throughout the order's lifecycle.
- Partial execution, interruption, and resumption do not generate a new priority.
- The priority is preserved when an order is copied or moved.

A dedicated type is used:

`using FifoPriority = std::uint64_t;`

---

## Decision 061. FIFO Priority Exhaustion

**Status:** Planned — not implemented.

**Decision:**

The global FIFO priority sequence must never overflow or reuse an existing priority.

- The system must detect when no further valid priority can be assigned.
- No priority value may be reused.
- Existing orders retain their assigned priorities.
- Priority exhaustion must not corrupt the OrderBook or its indexes.
- The precise rejection behavior must be consistent with Decision 62: priority is required when an order first enters the OrderBook, not merely when it is initially accepted by MatchingEngine.

The behavior when an order has already produced committed executions but cannot receive a priority for its remaining quantity must be explicitly defined before implementation.

---

## Decision 062. FIFO Priority Assignment Upon First Book Entry

**Status:** Partially Implemented — first book-entry assignment implemented; interrupted-order preservation pending.

**Decision:**

- An order receives FIFO priority when it first enters the OrderBook.
- An order that is fully executed without resting in the book never receives FIFO priority.
- An order that partially executes before resting receives its priority when its remaining quantity is first inserted.
- If an order already belonged to the OrderBook before being interrupted, it preserves its original priority.
- Resuming an order with an existing priority does not assign a new one.
- FIFO priority determines relative position only within the same price level.

---

## Decision 063. Optional FIFO Priority in Order

**Status:** Partially Implemented — optional FIFO priority implemented; interruption and resumption preservation pending.

**Decision:**

`Order` stores:

`std::optional<FifoPriority> fifoPriority;`

- A newly created order starts with `std::nullopt`.
- The first successful insertion into the OrderBook assigns a valid priority.
- An order that never rests in the book retains `std::nullopt`.
- Once assigned, the priority is preserved through partial execution, interruption, and resumption.
- InterruptedOrder does not store a duplicate priority field because the priority is already part of Order.

---

## Decision 064. Efficient FIFO Reinsertion Using an Auxiliary Ordered Index

**Status:** Implemented — auxiliary ordered FIFO index selected and implemented.

**Decision:**

The OrderBook must support reinserting interrupted orders according to their original FIFO priority.

- Reinsertion should avoid linear traversal of a price-level list whenever possible.
- The existing `std::list` and `orderLookup` architecture should be preserved if feasible.
- An auxiliary FIFO index may be introduced if it provides efficient position lookup.
- The auxiliary FIFO index must remain consistent with `buyBook`, `sellBook`, and `orderLookup`.
- The complexity, memory overhead, and maintenance cost of any additional structure must be evaluated before implementation.

---

## Decision 065. Auxiliary Ordered FIFO Index per Price Level

**Status:** Implemented.

**Decision:**

The OrderBook will preserve its existing primary structures:

- `std::map<Price, std::list<Order>>` for buy orders.
- `std::map<Price, std::list<Order>>` for sell orders.
- `orderLookup` for average O(1) order lookup by `OrderID`.

An auxiliary ordered FIFO index is maintained for each side and price level.

The index will contain every order currently resting in the corresponding price level, ordered by its `FifoPriority`.

The index will not contain interrupted orders while they are outside the OrderBook. Their FIFO priority remains stored in the `Order` object.

The ordered index will support efficient FIFO reinsertion using `lower_bound()`, avoiding a linear traversal of the corresponding order list.

The index is auxiliary: price priority remains managed by the existing price maps, while FIFO priority is managed within each price level.

The implementation maintains two independent indexes:

- `buyFifoIndex`
- `sellFifoIndex`

Each index is structured as:

`std::map<Price, std::map<FifoPriority, std::list<Order>::iterator>>`

The inner map associates each FIFO priority with an iterator pointing to the corresponding order in the primary price-level list.

---

## Decision 066. FIFO Index Does Not Assign Priorities

**Status:** Implemented.

**Decision:**

The auxiliary FIFO index is responsible only for maintaining the order of existing FIFO priorities.

It does not generate or assign priorities.

A new FIFO priority is assigned when an order first enters the OrderBook, according to Decisions 62 and 63.

---

## Decision 067. FIFO Index Membership

**Status:** Partially Implemented — active OrderBook membership implemented; interrupted-order membership transitions pending.

**Decision:**

An order must have an entry in its price-level FIFO index if and only if it is currently resting in the corresponding OrderBook price level.

Therefore:

- Insertion into the OrderBook adds the order to the list, FIFO index, and `orderLookup`.
- Partial execution preserves the order's position and index entry.
- Full execution removes the order from all relevant structures.
- Cancellation removes the order from all relevant structures.
- Interruption removes the order from the active OrderBook structures, while preserving its priority in the interrupted order storage.
- Reinsertion restores the order to its original FIFO position using its preserved priority.

---

## Decision 068. FIFO Reinsertion Lookup

**Status:** Implemented.

**Decision:**

To reinsert an order into a price level, the FIFO index will use `lower_bound()` with the order's preserved `FifoPriority`.

If a successor exists, the order will be inserted into the list immediately before that successor.

If no successor exists, the order will be appended to the end of the list.

The list insertion itself uses the obtained iterator and does not require a linear traversal.

The expected lookup complexity is O(log n), where n is the number of resting orders at that price level.

---

## Decision 069. FIFO Priority Uniqueness Validation

**Status:** Implemented.

**Decision:**

The OrderBook must enforce FIFO priority uniqueness within each price level.

MatchingEngine is responsible for generating globally unique FIFO priorities. OrderBook independently protects its own structural invariant by rejecting duplicate FIFO priorities within the same price level.

This validation is not intended to duplicate MatchingEngine's priority-generation responsibility. It protects the consistency of the OrderBook's auxiliary FIFO index.

An insertion with a duplicate FIFO priority at the same price level must be rejected without modifying any OrderBook structure.

---

### Decision 070. Synchronized FIFO Index Insertion and Rollback

**Status:** Implemented.

**Decision:**

OrderBook insertion must update the primary price-level list, the auxiliary FIFO index, and `orderLookup` as one logically consistent operation.

The insertion process follows this sequence:

1. Validate the OrderID and FIFO priority.
2. Obtain or create the corresponding price levels.
3. Use `lower_bound()` to determine the correct FIFO insertion position.
4. Insert the order into the primary list.
5. Register its iterator in the auxiliary FIFO index.
6. Register its location in `orderLookup`.

If any operation fails, previously completed changes must be rolled back without removing pre-existing entries.

**Reason:**

The three structures represent different aspects of the same active order. An incomplete insertion could leave inconsistent references or an order that cannot be located correctly.

Controlled rollback preserves the consistency of the OrderBook even when insertion fails.

---
