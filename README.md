# Limit Order Book Simulator

A C++17 project that simulates the core mechanics of a financial Limit Order Book, focusing on order management, price-time priority, and trade execution.

The goal of this project is to understand and implement the fundamental data structures and algorithms behind an electronic trading system.

## Project Overview

A Limit Order Book organizes buy and sell orders according to their prices and arrival priority.

This simulator aims to implement:

- Limit and Market orders.
- Buy and Sell sides.
- Price-time priority.
- Order matching and trade execution.
- Partial fills and order cancellation.
- Best bid and ask tracking.
- Order book depth.
- Trade history and execution records.

The system is being developed incrementally, with an emphasis on data structure selection, correctness, testing, and performance.

## Current Development Status

<sub>Work in progress — features are implemented incrementally.</sub>

### Implemented

- **Order representation**
  - Order identification, side, type, price, quantity, and timestamp.
  - Constructor validation.
  - Order state management.
  - Partial and complete execution.
  - Order cancellation.
  - Exception handling for invalid operations.

- **Order unit tests**
  - 17 tests passing.
  - Constructor validation.
  - Execution and cancellation behavior.
  - Invalid quantities and state transitions.

### Planned

- Order Book implementation.
- Price levels and price-time priority.
- Efficient order lookup and cancellation.
- Matching Engine.
- Trade records and execution history.
- Best bid/ask and market depth.
- Simulation, benchmarking, and performance analysis.

## Design Decisions

Some of the current architectural decisions include:

- C++17 as the project standard.
- Integer-based price and quantity representations.
- `std::optional<Price>` to distinguish Limit and Market orders.
- `std::map` and `std::list` as the planned Order Book data structures.
- Separate order management and matching responsibilities.
- Incremental implementation supported by unit tests.

## Project Structure

```text
limit-order-book/
├── docs/
│   └── design-decisions.md
│   └── financial-concepts.md
│   └── order-representation.md
│   └── project-overview.md
├── include/
│   └── Order.hpp
│   └── OrderBook.hpp
├── src/
│   └── OrderBook.cpp
├── tests/
│   └── OrderTests.cpp
│   └── OrderBookTests.cpp
├── .gitignore
├── LICENSE
└── README.md
```

The structure will evolve as additional components are implemented.

## Documentation

- [Project Overview](docs/project-overview.md)
- [Financial Concepts](docs/financial-concepts.md)
- [Design Decisions](docs/design-decisions.md)
- [Order Representation](docs/order-representation.md)

## Building and Testing

### Requirements

- C++17-compatible compiler.
- GCC or another compatible C++ compiler.

### Compile the Order tests

From the project root:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude tests/OrderTests.cpp -o OrderTests
```

### Run the tests

On Windows PowerShell:

```powershell
.\OrderTests.exe
```

On Linux/macOS:

```bash
./OrderTests
```

The current test suite uses C++ `assert` to verify expected behavior. No external testing framework is required.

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
