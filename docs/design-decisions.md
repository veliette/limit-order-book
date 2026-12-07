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

**
