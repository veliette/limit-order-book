# Limit Order Book Simulator

A C++17 project that simulates the core mechanics of a financial Limit Order Book, focusing on order management, price-time priority, order matching, and trade execution.

The goal of this project is to understand and implement the fundamental data structures, algorithms, and architectural principles behind an electronic trading system.

## Project Overview

A Limit Order Book organizes buy and sell orders according to their prices and arrival priority. Incoming orders are processed by a Matching Engine, which identifies compatible resting orders and generates trades whenever an execution is possible.

This simulator currently implements:

- Limit and Market orders.
- Buy and Sell sides.
- Order validation and state management.
- Price-time priority.
- Explicit FIFO priority assignment and preservation.
- Auxiliary ordered FIFO indexes within price levels.
- Order insertion, lookup, and removal.
- Order matching and trade execution.
- Partial and complete order fills.
- Order cancellation.
- Trade generation and chronological storage.
- Execution at the resting order's price.

The system is being developed incrementally, with an emphasis on data structure selection, correctness, modular architecture, testing, and performance-oriented C++ development.

## Current Development Status

<sub>Work in progress — features are implemented incrementally.</sub>

### Implemented

**Order Representation**

- Order identification, side, type, price, quantity, and timestamp.
- Constructor validation.
- Order state management.
- Partial and complete execution.
- Order cancellation.
- Optional FIFO priority representation.
- Exception handling for invalid operations.

**Order Unit Tests**

- Constructor validation.
- Execution and cancellation behavior.
- Invalid quantities and state transitions.

**Order Book Implementation**

- Separate Buy and Sell books.
- Price-level organization using `std::map<Price, std::list<Order>>`.
- FIFO order storage using `std::list<Order>`.
- Auxiliary ordered FIFO indexes for Buy and Sell sides.
- FIFO priority lookup using `std::map` and `lower_bound()`.
- Order lookup using `std::unordered_map<OrderID, OrderLocation>`.
- Preservation of FIFO priority during order removal and reinsertion.
- Synchronization between the main books, FIFO indexes, and order lookup.
- Order insertion and lookup.
- Order removal and automatic empty price-level cleanup.
- Best bid and best ask access.
- Partial and full execution of resting orders.
- Order cancellation.
- Exception-aware insertion with rollback to preserve internal consistency.

**Order Book Unit Tests**

- 29 tests passing.
- Insertion at the same and different price levels.
- Buy and Sell side handling.
- Invalid order rejection.
- Order lookup and removal.
- Empty price-level cleanup.
- FIFO priority ordering and reinsertion.
- FIFO index updates after removal and execution.
- Independent Buy and Sell FIFO indexes.

**Trade Representation**

- Representation of individual executed transactions.
- Buy and Sell order identification.
- Execution price and quantity.
- Execution timestamp.
- Constructor validation.

**Trade Unit Tests**

- Trade construction and validation.
- Verification of trade attributes.
- Rejection of invalid trade data.

**Matching Engine Implementation**

- Processing of incoming Limit and Market orders.
- Matching of compatible Buy and Sell orders.
- Price-time priority.
- FIFO execution within price levels.
- Partial and complete fills.
- Execution at the resting order's price.
- Generation and chronological storage of trades.
- Handling of incoming orders that cannot be fully executed.
- Separation between incoming order processing and resting order management.

**Matching Engine Unit Tests**

- Validation of incoming orders.
- Buy and Sell matching behavior.
- Limit and Market order execution.
- Price priority and FIFO behavior.
- Partial and complete executions.
- Matching across multiple price levels.
- Handling of orders that cannot be matched.

### Planned

**Further Development**

- Extended execution history and order-to-trade references.
- Market depth representation and visualization.
- Simulation of multiple incoming orders.
- Integration testing.
- Benchmarking and performance analysis.
- Further architectural and performance improvements.

## Design Decisions

The project follows these architectural principles:

- C++17 as the project standard.
- Integer-based price and quantity representations to avoid floating-point precision issues.
- `std::optional<Price>` to distinguish Limit and Market orders.
- Encapsulation of order attributes, with public getters and controlled state modifications.
- `std::map<Price, std::list<Order>>` to organize orders by price level.
- `std::list<Order>` to maintain stable iterators for stored orders.
- Explicit FIFO priority assignment, independent of timestamps.
- Auxiliary ordered FIFO indexes using `std::map<Price, std::map<FifoPriority, std::list<Order>::iterator>>`.
- `std::unordered_map<OrderID, OrderLocation>` to enable efficient order lookup and direct removal.
- Stable list iterators to locate and remove orders without searching through entire price levels.
- Preservation of FIFO priority during order reinsertion.
- Exception-aware insertion and rollback to maintain internal consistency.
- Separation of order management, matching, and trade representation responsibilities.
- Price-time priority when matching compatible orders.
- Execution at the resting order's price.
- Incremental implementation supported by independent unit test suites.

Further details are available in [Design Decisions](docs/design-decisions.md).

## Architecture

The project is organized around four main components:

- **Order:** Represents an individual buy or sell order and manages its attributes, execution state, lifecycle, and assigned FIFO priority.
- **OrderBook:** Stores and manages resting orders, organizes them by side and price level, and maintains auxiliary FIFO indexes to preserve queue priority.
- **MatchingEngine:** Processes incoming orders, identifies compatible resting orders, coordinates executions, and generates Trade records.
- **Trade:** Represents an executed transaction between a buy order and a sell order.

The Matching Engine interacts with the Order Book to execute compatible orders and stores the resulting Trade records.

This separation keeps order representation, book management, matching logic, and execution records modular and independently testable.

## Project Structure

```text
limit-order-book/
├── docs/
│   ├── design-decisions.md
│   ├── financial-concepts.md
│   ├── order-representation.md
│   └── project-overview.md
├── include/
│   ├── Order.hpp
│   ├── OrderBook.hpp
│   ├── Trade.hpp
│   └── MatchingEngine.hpp
├── src/
│   ├── OrderBook.cpp
│   └── MatchingEngine.cpp
├── tests/
│   ├── OrderTests.cpp
│   ├── OrderBookTests.cpp
│   ├── TradeTests.cpp
│   └── MatchingEngineTests.cpp
├── .gitignore
├── LICENSE
└── README.md
```

## Documentation

- [Project Overview](docs/project-overview.md)
- [Financial Concepts](docs/financial-concepts.md)
- [Design Decisions](docs/design-decisions.md)
- [Order Representation](docs/order-representation.md)

## Building and Testing

### Requirements

- C++17-compatible compiler.
- GCC or another compatible C++ compiler.
- Standard C++ library.

No external testing framework is required.

### Compilation

The project currently uses independent test executables. Each test suite should be compiled and executed separately.

Run the following commands from the project root directory.

**1. Order Tests**

```bash
g++ -std=c++17 OrderTests.cpp -o OrderTests.exe
```

**2. Order Book Tests**

```bash
g++ -std=c++17 OrderBookTests.cpp OrderBook.cpp -o OrderBookTests.exe
```

**3. Trade Tests**

```bash
g++ -std=c++17 TradeTests.cpp -o TradeTests.exe
```

**4. Matching Engine Tests**

```bash
g++ -std=c++17 MatchingEngineTests.cpp MatchingEngine.cpp OrderBook.cpp -o MatchingEngineTests.exe
```

### Running the Tests

On Windows PowerShell:

```powershell
.\OrderTests.exe
.\OrderBookTests.exe
.\TradeTests.exe
.\MatchingEngineTests.exe
```

On Linux/macOS, compile the executables without the `.exe` extension and run:

```bash
./OrderTests
./OrderBookTests
./TradeTests
./MatchingEngineTests
```

Each test suite validates a separate component of the system. The tests use C++ `assert` to verify expected behavior.

## Development Approach

The project is developed in incremental stages:

1. Financial and order-management concepts.
2. System design and data structure selection.
3. Component implementation.
4. Unit testing and validation.
5. Integration and performance experiments.

Design decisions and implementation progress are documented throughout development.

## License

This project is licensed under the MIT License.

See the [LICENSE](LICENSE) file for details.
