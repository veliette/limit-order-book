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

_Work in progress — the core order management, matching, and trade execution components are implemented and covered by independent test suites. An initial OrderBook insertion benchmark has also been implemented. Current development focuses on completing technical documentation, validating the repository as a whole, expanding integration coverage where necessary, and extending performance evaluation._

### Implemented

**Order Representation**

- Order identification, side, type, price, quantity, and timestamp.
- Constructor validation.
- Order state management.
- Partial and complete execution.
- Order cancellation.
- FIFO priority representation and controlled assignment.
- Execution validation through `canExecute()`.
- Exception handling for invalid operations.

**Order Unit Tests**

- 22 tests passing.

**Order Book Implementation**

- Separate Buy and Sell books.
- Price-level organization using `std::map<Price, std::list<Order>>`.
- Auxiliary ordered FIFO indexes.
- Efficient order lookup and removal.
- Stable iterator-based order access.
- FIFO priority preservation.
- Partial and full order execution.
- Exception-aware insertion and removal preparation.

**Order Book Unit Tests**

- 34 tests passing.

**Trade Representation**

- Buy and Sell order identification.
- Execution price and quantity.
- Execution timestamp.
- Constructor validation.

**Trade Tests**

- 5 tests passing.

**Trade Compile-Time Checks**

- No-throw copy and move construction guarantees.
- No-throw copy and move assignment guarantees.
- No-throw construction guarantees for `Trade`.
- No-throw construction guarantees for `TradeID`.
- No-throw construction guarantees for `Order`.

**Matching Engine Implementation**

- Processing of incoming Limit and Market orders.
- Price-time priority matching.
- FIFO execution within price levels.
- Partial and complete executions.
- Execution at the resting order's price.
- Trade generation and chronological storage.
- Unique incoming order ID validation.
- Order-to-trade indexing.
- Retrieval of trades associated with individual orders.
- Preparation and commit execution workflow.
- Handling of exceptional execution paths.

**Matching Engine Unit Tests**

- 41 tests passing.

**Process Order Result**

- Explicit processing status reporting:
  - `Completed`
  - `PartiallyProcessed`
  - `Failed`
- Return of the resulting incoming order state.
- Tracking of confirmed trades.
- Exception reporting through `std::exception_ptr`.
- Preservation and reporting of successfully committed executions when subsequent processing fails.

**Process Order Result Tests**

- 6 tests passing.
- Full execution result validation.
- Partially filled resting limit order validation.
- Canceled market remainder validation.
- Failure before any trade.
- Partial processing after a confirmed trade.

### Performance Benchmarking

An initial insertion benchmark is available for evaluating OrderBook insertion performance.

**OrderBook Insertion Benchmark**

- Inserts 10,000 preconstructed Limit orders.
- Measures insertion time using `std::chrono::steady_clock`.
- Runs 10 independent repetitions, creating a fresh OrderBook for each run.
- Validates inserted orders after the timed section.
- Reports elapsed time, throughput, average, median, minimum and maximum throughput, standard deviation, and coefficient of variation.

The current benchmark uses 10,000 distinct price levels. Results are preliminary and depend on the execution environment.

**Compilation**

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude benchmarks/OrderBookInsertionBenchmark.cpp src/OrderBook.cpp -o OrderBookBenchmark.exe
```

**Execution (Windows PowerShell)**

```powershell
.\OrderBookBenchmark.exe
```

Further work includes warm-up iterations, automated comparison of different price-level distributions, and expanded performance analysis.

### Remaining Work

- Broader integration testing across components.
- Deterministic fault-injection testing for exceptional allocation and insertion paths.
- Market depth representation and visualization.
- Multi-order market simulation.
- Expanded performance analysis across different price-level distributions.
- Benchmark warm-up iterations and improved measurement methodology.
- Final documentation review and project cleanup.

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

### 1. Order
Represents an individual order submitted to the matching engine.

It stores order information such as ID, side, type, price, quantity, timestamp, status, and FIFO priority. It also manages order execution and cancellation.

### 2. OrderBook
Maintains active limit orders, organized by side and price.

- Uses `std::map` to maintain price ordering.
- Uses `std::list` to preserve FIFO priority within each price level.
- Maintains auxiliary indexes for efficient order lookup and removal.
- Tracks the location of active orders through an order lookup index.

### 3. Trade
Represents an executed transaction between a buy order and a sell order.

Each trade records the participating order IDs, execution price, executed quantity, and timestamp.

### 4. MatchingEngine
Coordinates order processing and trade execution.

It is responsible for:

- Matching incoming orders against resting orders.
- Applying price-time priority.
- Recording executed trades in chronological order.
- Maintaining an order-to-trade index.
- Assigning FIFO priorities to resting limit orders.
- Reporting processing outcomes through `ProcessOrderResult`.

### 5. ProcessOrderResult
Represents the outcome of processing an incoming order.

It reports:

- The resulting state of the order.
- The processing status: `Completed`, `PartiallyProcessed`, or `Failed`.
- The trades successfully confirmed during processing.
- Any exception encountered.

Previously committed trades remain recorded if a later processing step fails. Therefore, a partially processed order is explicitly reported rather than treated as an entirely rolled-back operation.

## Project Structure

```text
limit-order-book/
├── benchmarks/
│   └── OrderBookInsertionBenchmark.cpp
├── docs/
│   ├── design-decisions.md
│   ├── financial-concepts.md
│   ├── order-representation.md
│   ├── testing-log.md
│   └── project-overview.md
├── include/
│   ├── Order.hpp
│   ├── OrderBook.hpp
│   ├── ProcessOrderResult.hpp
│   ├── TradingTypes.hpp
│   ├── Trade.hpp
│   └── MatchingEngine.hpp
├── src/
│   ├── OrderBook.cpp
│   └── MatchingEngine.cpp
├── tests/
│   ├── MatchingEngineTests.cpp
│   ├── OrderTests.cpp
│   ├── OrderBookTests.cpp
│   ├── ProcessOrderResultTests.cpp
│   ├── TradeTests.cpp
│   └── TradeTraitsTests.cpp
├── .gitignore
├── LICENSE
└── README.md
```

## Documentation

- [Project Overview](docs/project-overview.md)
- [Financial Concepts](docs/financial-concepts.md)
- [Design Decisions](docs/design-decisions.md)
- [Order Representation](docs/order-representation.md)
- [Testing Log](docs/testing-log.md)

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
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/OrderTests.cpp -o OrderTests.exe
```

**2. Order Book Tests**

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/OrderBookTests.cpp src/OrderBook.cpp -o OrderBookTests.exe
```

**3. Process Order Result Tests**

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/ProcessOrderResultTests.cpp src/MatchingEngine.cpp src/OrderBook.cpp -o ProcessOrderResultTests.exe
```

**4. Trade Tests**

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/TradeTests.cpp -o TradeTests.exe
```

**5. Trade Traits Tests**

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/TradeTraitsTests.cpp -o TradeTraitsTests.exe
```

**6. Matching Engine Tests**

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/MatchingEngineTests.cpp src/MatchingEngine.cpp src/OrderBook.cpp -o MatchingEngineTests.exe
```

### Running the Tests

On Windows PowerShell:

```powershell
.\OrderTests.exe
.\OrderBookTests.exe
.\ProcessOrderResultTests.exe
.\TradeTests.exe
.\TradeTraitsTests.exe
.\MatchingEngineTests.exe
```

On Linux/macOS, compile the executables without the `.exe` extension and run:

```bash
./OrderTests
./OrderBookTests
./ProcessOrderResultTests
./TradeTests
./TradeTraitsTests
./MatchingEngineTests
```

Each test suite validates a separate component of the system. The test suites use C++ `assert` for runtime validation and `static_assert` for compile-time type property checks.

## Development Approach

The project follows an incremental, test-driven development approach:

1. **Conceptual Foundations:** Understanding financial markets, order types, and order execution mechanics.
2. **System Design:** Selecting data structures, defining component responsibilities, and documenting architectural decisions.
3. **Component Implementation:** Developing the Order, OrderBook, Trade, and MatchingEngine components.
4. **Unit Testing:** Validating individual components, edge cases, data structure invariants, and exceptional conditions.
5. **Integration and Consistency:** Testing interactions between components, execution workflows, and cumulative system state.
6. **Documentation and Evaluation:** Maintaining technical documentation, identifying remaining limitations, and evaluating performance.

Development prioritizes correctness, data consistency, modularity, and reliable execution before performance optimization.

## License

This project is licensed under the MIT License.

See the [LICENSE](LICENSE) file for details.
