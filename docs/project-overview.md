# Project Overview

## Project Name

Limit Order Book Simulator

## Description

A simplified limit order book and matching engine implemented in C++17.

The project aims to simulate how buy and sell orders interact in a financial market, focusing on order representation, book organization, price-time priority, and order execution.

## Main Objective

Design and implement a limit order book and matching engine capable of managing incoming orders, matching compatible orders, tracking executions, and maintaining an organized order book.

The project emphasizes software architecture, data structures, correctness, testing, and performance-oriented C++ development.

## Learning Objectives

- Understand the basic mechanics of financial markets.
- Learn how limit order books work.
- Implement price-time priority.
- Practice data structures and algorithms in C++.
- Understand order execution and partial fills.
- Analyze the performance of data structures and algorithms.
- Develop software testing, documentation, and engineering skills.

## Initial Scope

The initial version focuses on:

- Buy and sell orders.
- Limit and market order representation.
- Order book organization.
- Price-time priority.
- Order matching.
- Partial and full executions.
- Order cancellation.
- Best bid and best ask tracking.

## Out of Scope

The initial version will not include:

- Real financial transactions.
- Real exchange connectivity.
- External market data APIs.
- Real-money trading.

## Current Development Status

The project has completed its foundational order representation and OrderBook implementation. Development is moving toward the MatchingEngine component.

### Implemented

**Order**
- Order representation using encapsulated fields.
- Limit and market order types.
- Order validation and lifecycle management.
- Partial and full execution state transitions.
- Order cancellation.
- Unit tests.

**OrderBook**
- Separate buy and sell books.
- Price-level organization using `std::map`.
- FIFO order storage using `std::list`.
- Order lookup using `std::unordered_map`.
- Order insertion and lookup.
- Order removal and empty price-level cleanup.
- Best bid and best ask retrieval.
- Partial and full order execution.
- Order cancellation.
- Strict internal removal and invariant validation.
- Unit tests covering insertion, lookup, removal, execution, and cancellation.

### Planned

**MatchingEngine**
- Processing incoming orders.
- Matching compatible buy and sell orders.
- Enforcing price-time priority during matching.
- Handling partial and full executions.
- Managing residual limit order quantities.
- Handling market orders and insufficient liquidity.

**Trade**
- Representing individual executions.
- Recording execution price and quantity.
- Connecting executed trades with their corresponding orders.

**Further Development**
- Performance analysis and benchmarking.
- Additional testing and validation.
- Documentation improvements.

## Architecture and Responsibilities

The project is organized around separate components with distinct responsibilities:

- **Order:** represents an individual order and manages its own state and lifecycle.
- **OrderBook:** stores active limit orders, organizes them by price and time priority, and manages their insertion, lookup, execution, and cancellation.
- **MatchingEngine:** will process incoming orders and coordinate their execution against the available liquidity in the OrderBook.
- **Trade:** will represent the executions resulting from the matching process.

This separation aims to keep the system modular and make each component independently understandable and testable.
