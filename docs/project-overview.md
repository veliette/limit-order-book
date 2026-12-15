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
- Architecture designed to preserve FIFO priority across interrupted-order recovery and reinsertion, pending full implementation.
- Auxiliary ordered FIFO indexes for maintaining queue priority within price levels.
- Order insertion, lookup, and removal.
- Best bid and best ask retrieval.
- Price-time priority during order matching.
- Partial and full executions.
- Order cancellation.
- Trade generation and execution records.
- Handling of residual quantities from incoming orders.

## Out of Scope

The project does not currently include:

- Real financial transactions.
- Real exchange connectivity.
- External market data APIs.
- Real-money trading.
- Production-grade exchange infrastructure.

## Current Development Status

The foundational Order, OrderBook, Trade, and MatchingEngine components have been implemented and tested.

Current development is focused on strengthening execution consistency, implementing transactional execution guarantees, and designing reliable interrupted-order recovery while preserving FIFO priority. Further integration testing and performance analysis will follow.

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
- Unit tests covering insertion, lookup, removal, execution, and cancellation.
- Auxiliary ordered FIFO indexes for Buy and Sell price levels.
- FIFO priority lookup using `std::map` and `lower_bound()`.
- Preservation of FIFO priority when orders are removed and reinserted.
- Synchronization between the main order book, FIFO indexes, and order lookup.
- Exception-aware insertion with rollback to preserve internal consistency.
- Unit tests covering FIFO ordering, reinsertion, index updates, and cleanup.
- Pre-removal consistency validation across the primary book, FIFO index, and order lookup.
- Validation tests covering corrupted FIFO index state and preservation of affected and neighboring orders when prevalidation fails.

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
- Unit tests covering matching behavior, execution priority, partial fills, and multiple price levels.
- Trade history storage using `std::vector<Trade>`.
- Trade identification through `TradeID`, based on each Trade's position in the execution history.
- Order-to-Trade indexing through `orderTradeIndex`.
- Retrieval of an order's associated TradeIDs.
- Distinction between unknown OrderIDs and accepted orders with no executions.
- Duplicate OrderID prevention through persistent ID tracking with `knownOrderIDs`.

### Planned

**Further Development**

- Transactional execution preparation and commit.
- Stronger exception-safety guarantees across order execution and Trade history updates.
- Interrupted-order storage, recovery, and resumption.
- Preservation of FIFO priority across interrupted-order recovery and reinsertion.
- FIFO priority sequence overflow protection.
- Extended integration and failure-recovery tests.
- Market depth representation and visualization.
- Multi-order market simulation.
- Performance analysis and benchmarking.
- Further architectural and performance improvements.

## Architecture and Responsibilities

The project is organized around four main components with distinct responsibilities:

- **Order:** represents an individual order and manages its own attributes, execution state, and lifecycle.
- **OrderBook:** stores active resting limit orders, organizes them by side and price level, and manages their insertion, lookup, execution, and cancellation. It also maintains auxiliary ordered FIFO indexes to preserve queue priority and support efficient order reinsertion.
- **MatchingEngine:** processes incoming orders, identifies compatible resting orders, coordinates executions, generates Trade records, and maintains execution history and order-to-trade references.
- **Trade:** represents an individual execution between a buy order and a sell order, recording the corresponding order IDs, execution price, quantity, and timestamp.

The MatchingEngine interacts with the OrderBook to identify and execute compatible orders. Each successful execution generates a Trade, which is stored by the MatchingEngine in insertion order and associated with both participating orders through the order-to-trade index.

Transactional execution guarantees and interrupted-order recovery are still under development.

This separation keeps order representation, book management, matching logic, and execution records modular and independently testable.
