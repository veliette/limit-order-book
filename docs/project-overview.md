# Project Overview

## Project Name

Limit Order Book Simulator

## Description

A simplified Limit Order Book and Matching Engine implemented in C++17.

The project simulates how buy and sell orders interact in a financial market, focusing on order representation, order book organization, price-time priority, order matching, and trade execution.

It models the core mechanics of an electronic trading system through modular components and standard C++ data structures.

## Main Objective

Design and implement a Limit Order Book and Matching Engine capable of managing incoming orders, matching compatible orders, recording executions, and maintaining an organized order book.

The project emphasizes software architecture, data structure selection, correctness, testing, and performance-oriented C++ development.

## Learning Objectives

- Understand the basic mechanics of financial markets.
- Learn how Limit Order Books work.
- Implement price-time priority.
- Practice data structures and algorithms in C++.
- Understand order execution, partial fills, and trade generation.
- Analyze the performance of data structures and algorithms.
- Develop software testing, documentation, and engineering skills.

## Project Scope

The simulator currently focuses on:

- Buy and Sell order representation.
- Limit and Market order types.
- Order validation and lifecycle management.
- Order Book organization by price level.
- Explicit FIFO priority assignment and preservation during normal Order Book operations.
- Auxiliary ordered FIFO indexes for maintaining queue priority within price levels.
- Order insertion, lookup, and removal.
- Best bid and best ask retrieval.
- Price-time priority during order matching.
- Partial and full executions.
- Order cancellation.
- Trade generation and execution records.
- Handling of residual quantities from incoming orders.
- Per-execution preparation and commit.
- Reporting completed, partially processed, and failed incoming orders.
- Interrupted-order storage, recovery, and resumption.

## Out of Scope

The project does not currently include:

- Real financial transactions.
- Real exchange connectivity.
- External market data APIs.
- Real-money trading.
- Production-grade exchange infrastructure.

## Current Development Status

The foundational Order, OrderBook, Trade, and MatchingEngine components have been implemented. The project also includes execution preparation and commit mechanisms, trade history indexing, FIFO priority management, structured processing results, and interrupted-order recovery.

Current development is focused on completing technical documentation, validating consistency across the repository, and expanding integration and failure-recovery testing. An initial OrderBook insertion benchmark has also been implemented to measure insertion throughput under a workload with 10,000 distinct price levels. Further performance analysis, including additional workload distributions and warm-up iterations, remains pending.

Market depth representation and multi-order market simulation also remain future development goals.

### Implemented

**Order**

- Order representation using encapsulated fields.
- Limit and Market order types.
- Buy and Sell sides.
- Constructor validation.
- Order lifecycle management.
- Partial and full execution state transitions.
- Order cancellation.
- Unit tests covering construction, validation, execution, and cancellation.

**OrderBook**

- Separate buy and sell books.
- Price-level organization using `std::map<Price, std::list<Order>>`.
- FIFO order storage using `std::list<Order>`.
- Order lookup using `std::unordered_map<OrderID, OrderLocation>`.
- Order insertion and lookup.
- Order removal and automatic empty price-level cleanup.
- Best bid and best ask retrieval.
- Partial and full execution of resting orders.
- Order cancellation.
- Internal order removal and location management.
- Auxiliary ordered FIFO indexes for Buy and Sell price levels.
- FIFO priority lookup using `std::map` and `lower_bound()`.
- Preservation of FIFO priority when orders are removed and reinserted.
- Synchronization between the main order book, FIFO indexes, and order lookup.
- Exception-aware insertion with rollback to preserve internal consistency.
- Pre-removal consistency validation across the primary book, FIFO index, and order lookup.
- FIFO ordering, reinsertion, index update, cleanup, and consistency validation tests.

**Trade**

- Representation of individual executed transactions.
- Buy and Sell order identification.
- Execution price and quantity.
- Execution timestamp.
- Constructor validation.
- Unit tests covering trade construction and attribute validation.

**MatchingEngine**

- Processing of incoming Limit and Market orders.
- Matching of compatible Buy and Sell orders.
- Price-time priority.
- FIFO execution within price levels.
- Partial and full executions.
- Execution at the resting order's price.
- Handling of incoming orders that cannot be fully executed.
- Management of residual Limit order quantities.
- Cancellation of unfilled Market order quantities.
- Generation and insertion-order storage of Trade records.
- Trade history storage using `std::vector<Trade>`.
- Trade identification through `TradeID`, based on each Trade's position in the execution history.
- Order-to-Trade indexing through `orderTradeIndex`.
- Retrieval of an order's associated TradeIDs.
- Distinction between unknown OrderIDs and accepted orders with no executions.
- Duplicate OrderID prevention through persistent ID tracking with `knownOrderIDs`.
- Execution preparation and commit mechanisms.
- FIFO priority sequence overflow protection.
- Unit tests covering matching behavior, execution priority, partial fills, multiple price levels, and failure scenarios.
- Interrupted-order registration and storage.
- Resumption of interrupted order processing.
- Preservation of execution history and FIFO priority during recovery.
- Failed recovery attempt tracking and blocked-order management.
- Manual recovery unblocking.

**ProcessOrderResult**

- Structured reporting of incoming order processing outcomes.
- `ProcessingStatus` values: `Completed`, `PartiallyProcessed`, and `Failed`.
- Storage of the resulting order state.
- Tracking of confirmed executions through `std::vector<TradeID>`.
- Error reporting through `std::exception_ptr`.
- Preservation and reporting of executions already committed when a later processing step fails.
- Tests covering successful processing, resting Limit orders, canceled Market remainders, failure before execution, and partial processing after a confirmed execution.

**Performance Benchmarking**

- Initial OrderBook insertion benchmark.
- Measurement of insertion time using `std::chrono::steady_clock`.
- Throughput calculation in orders per second.
- Ten independent repetitions using a fresh OrderBook for each run.
- Statistical reporting including average, median, minimum, maximum, standard deviation, and coefficient of variation.
- Post-measurement validation of inserted orders.
- Benchmark workload consisting of 10,000 preconstructed Buy Limit orders.
- Evaluation of a workload with 10,000 distinct price levels.

### Planned

**Further Development**

- Extended integration and failure-recovery testing.
- Market depth representation and visualization.
- Multi-order market simulation.
- Expanded performance analysis across different price-level distributions.
- Benchmark warm-up iterations and improved measurement methodology.
- Further architectural refinements and performance optimization.

## Architecture and Responsibilities

The project is organized around four main components and a structured processing result:

- **Order:** represents an individual order and manages its own attributes, execution state, and lifecycle.
- **OrderBook:** stores active resting limit orders, organizes them by side and price level, and manages their insertion, lookup, execution, and cancellation. It also maintains auxiliary ordered FIFO indexes to preserve queue priority and support efficient order reinsertion.
- **MatchingEngine:** processes incoming orders, identifies compatible resting orders, coordinates executions, generates Trade records, and maintains execution history and order-to-trade references.
- **Trade:** represents an individual execution between a buy order and a sell order, recording the corresponding order IDs, execution price, quantity, and timestamp.
- **ProcessOrderResult:** represents the outcome of processing an incoming order, including its resulting state, confirmed executions, processing status, and any captured exception.

The MatchingEngine interacts with the OrderBook to identify and execute compatible orders. Each successful execution generates a Trade, which is stored by the MatchingEngine in insertion order and associated with both participating orders through the order-to-trade index.

Execution preparation and commit are implemented at the individual execution level. However, the processing of an entire incoming order is not fully atomic: if a later step fails after one or more executions have been committed, those executions remain recorded. `ProcessOrderResult` reports this partial progress.

This separation keeps order representation, book management, matching logic, execution records, and processing outcomes modular and independently testable. Interrupted-order recovery is handled by the MatchingEngine while preserving previously committed executions and FIFO priority.
