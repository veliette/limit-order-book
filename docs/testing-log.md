# Testing Log

## 1. Purpose

This document records the tests implemented for the Limit Order Book Simulator, their expected behavior, and their verification status.

It provides a detailed record of component-level testing, execution behavior, data consistency, and failure handling.

## 2. Testing Environment

| Property | Configuration |
|---|---|
| Programming Language | C++ |
| C++ Standard | C++17 |
| Compiler | GCC (`g++`) |
| Compilation Flags | `-Wall -Wextra -pedantic` |
| Test Framework | Custom C++ test programs |

Tests are compiled and executed locally.

## 3. Test Results Summary

| Test Suite | Test Cases | Confirmed Passed | Verification Status |
|---|---:|---:|---|
| OrderTests | 22 | 22 | PASSED |
| OrderBookTests | 34 | 34 | PASSED |
| TradeTests | 5 | 5 | PASSED |
| MatchingEngineTests | 41 | 41 | PASSED |
| ProcessOrderResultTests | 6 | 6 | PASSED |
| TradeTraitsTests | 6 compile-time assertions | Compile-time validation | Implemented |

**Confirmed runtime results: 108 passed, 0 failed.**

## 4. Component Test Coverage

### 4.1 OrderTests

**Test cases:** 22  
**Confirmed result:** 22 PASSED

Compilation command:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic OrderTests.cpp -o OrderTests.exe
```

Execution command:

```powershell
./OrderTests.exe
```

#### Order Construction

| Test | What It Validates | Result |
|---|---|---|
| `testOrderConstruction` | Valid Order construction. | PASSED |
| `testInvalidLimitOrderConstruction` | Rejection of invalid Limit order construction. | PASSED |
| `testInvalidMarketOrderConstruction` | Rejection of invalid Market order construction. | PASSED |
| `testInvalidZeroPriceConstruction` | Rejection of a zero price. | PASSED |
| `testInvalidNegativePriceConstruction` | Rejection of a negative price. | PASSED |
| `testInvalidZeroQuantityConstruction` | Rejection of a zero quantity. | PASSED |
| `testInvalidNegativeQuantityConstruction` | Rejection of a negative quantity. | PASSED |

#### Execute()

| Test | What It Validates | Result |
|---|---|---|
| `testPartiallyFilledExecute` | Partial execution and remaining quantity updates. | PASSED |
| `testFilledExecute` | Full execution and transition to Filled status. | PASSED |
| `testExecuteInvalidFilledOrder` | Rejection of execution on an already Filled order. | PASSED |
| `testExecuteInvalidZeroQuantity` | Rejection of a zero execution quantity. | PASSED |
| `testExecuteInvalidNegativeQuantity` | Rejection of a negative execution quantity. | PASSED |
| `testExecuteInvalidExceedingQuantity` | Rejection of execution exceeding the remaining quantity. | PASSED |

#### CanExecute()

| Test | What It Validates | Result |
|---|---|---|
| `testCanExecuteValidQuantity` | Acceptance of a valid execution quantity. | PASSED |
| `testCanExecuteInvalidQuantity` | Rejection of an invalid execution quantity. | PASSED |
| `testCanExecuteTerminalOrder` | Rejection of execution eligibility for a terminal order. | PASSED |

#### Cancel()

| Test | What It Validates | Result |
|---|---|---|
| `testCancelOriginalOrder` | Cancellation of an Original order. | PASSED |
| `testCancelPartiallyFilledOrder` | Cancellation of a PartiallyFilled order. | PASSED |
| `testCancelInvalidFilledOrder` | Rejection of cancellation of a Filled order. | PASSED |
| `testCancelInvalidCanceledOrder` | Rejection of repeated cancellation. | PASSED |

#### Order ID Validation

| Test | What It Validates | Result |
|---|---|---|
| `testConstructorInvalidZeroID` | Rejection of a zero OrderID. | PASSED |
| `testConstructorInvalidNegativeID` | Rejection of a negative OrderID. | PASSED |

### 4.2 OrderBookTests

**Test cases:** 34
**Confirmed result:** 34 PASSED

Compilation command:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic OrderBookTests.cpp OrderBook.cpp -o OrderBookTests.exe
```

Execution command:

```powershell
./OrderBookTests.exe
```

#### InsertOrder()

| Test | What It Validates | Result |
|---|---|---|
| `testInsertOrdersSamePriceFIFO` | FIFO ordering for orders at the same price level. | PASSED |
| `testInsertOrdersDifferentPrices` | Organization of orders at different price levels. | PASSED |
| `testInsertOrdersDifferentSides` | Independent organization of Buy and Sell orders. | PASSED |
| `testInsertMarketOrder` | Handling of Market orders during insertion. | PASSED |
| `testInsertFilledOrder` | Handling of Filled orders during insertion. | PASSED |
| `testInsertCanceledOrder` | Handling of Canceled orders during insertion. | PASSED |

#### FindOrder()

| Test | What It Validates | Result |
|---|---|---|
| `testFindExistingOrder` | Retrieval of an existing order. | PASSED |
| `testFindNonExistingOrder` | Handling of a non-existing OrderID. | PASSED |

#### RemoveOrder()

| Test | What It Validates | Result |
|---|---|---|
| `testRemoveOrderMaintainsFIFO` | Preservation of the relative FIFO order of remaining orders. | PASSED |
| `testRemoveOrdersFromBothSides` | Removal of orders from both Buy and Sell books. | PASSED |
| `testRemoveNonExistingOrder` | Handling of removal requests for non-existing orders. | PASSED |
| `testRemoveLastOrderAtPriceLevel` | Cleanup of an empty price level after removal. | PASSED |
| `testRemoveOrderPreparationFailurePreservesOrder` | Preservation of an order when removal prevalidation fails. | PASSED |

#### Best Bid / Best Ask

| Test | What It Validates | Result |
|---|---|---|
| `testGetBestBidAndAsk` | Retrieval of the best available Buy and Sell prices. | PASSED |
| `testGetBestBidAndAskEmptyBook` | Handling of best-price queries on an empty OrderBook. | PASSED |

#### ExecuteOrder()

| Test | What It Validates | Result |
|---|---|---|
| `testExecuteOrderPartially` | Partial execution of a resting order. | PASSED |
| `testExecuteOrderFully` | Full execution of a resting order. | PASSED |
| `testExecuteOrderPreservesOtherOrders` | Preservation of unrelated orders after execution. | PASSED |
| `testExecuteNonExistingOrder` | Handling of execution requests for non-existing orders. | PASSED |
| `testExecuteOrderInvalidQuantity` | Rejection of an invalid execution quantity. | PASSED |
| `testExecuteFullOrderPreparationFailurePreservesOrder` | Preservation of an order when full-execution preparation fails. | PASSED |

#### CancelOrder()

| Test | What It Validates | Result |
|---|---|---|
| `testCancelOrder` | Cancellation of an existing resting order. | PASSED |
| `testCancelOrderPreservesOtherOrders` | Preservation of unrelated orders after cancellation. | PASSED |
| `testCancelNonExistingOrder` | Handling of cancellation requests for non-existing orders. | PASSED |
| `testCancelOrderPreparationFailurePreservesOrder` | Preservation of an order when cancellation preparation fails. | PASSED |

#### FIFO Priority

| Test | What It Validates | Result |
|---|---|---|
| `testInsertOrderWithoutFifoPriority` | Rejection of insertion without an assigned FIFO priority. | PASSED |
| `testInsertDuplicateFifoPriority` | Rejection of duplicate FIFO priority within a price level. | PASSED |
| `testInsertOrderWithEarlierFifoPriority` | Correct placement of an order with an earlier FIFO priority. | PASSED |
| `testRemoveOrderUpdatesFifoIndex` | Synchronization of the FIFO index after order removal. | PASSED |
| `testExecutePartiallyPreservesFifoIndex` | Preservation of FIFO index consistency after partial execution. | PASSED |
| `testRemoveLastOrderCleansFifoLevel` | Cleanup of an empty FIFO price-level index. | PASSED |
| `testBuyAndSellFifoIndexesAreIndependent` | Independent FIFO indexes for Buy and Sell orders. | PASSED |

#### Prevalidation

| Test | What It Validates | Result |
|---|---|---|
| `testExecuteOrderPrevalidationFailure` | Detection of inconsistent internal state before execution. | PASSED |
| `testExecuteOrderPrevalidationFailurePreservesOtherOrders` | Preservation of affected and neighboring orders when prevalidation fails. | PASSED |

#### Structural Invariant Verification

The `OrderBookTestAccess::assertConsistent()` helper was added to verify internal data-structure consistency.

It checks:

- Correspondence between `buyBook` / `sellBook` and their respective FIFO indexes.
- Correct `orderLookup` entries for every stored order.
- Iterator consistency between the order lists, `orderLookup`, and FIFO indexes.
- Strictly increasing FIFO priorities within each price level.
- Absence of empty price levels, empty FIFO levels, and orphaned index entries.

The invariant checker is invoked after valid state-changing operations throughout the OrderBook test suite.

**Verification result:** All 34 OrderBookTests passed with structural invariant checks enabled.

### 4.3 TradeTests

**Test cases:** 5  
**Execution status:** 5 PASSED

Compilation command:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic TradeTests.cpp -o TradeTests.exe
```

Execution command:

```powershell
./TradeTests.exe
```

| Test | What It Validates | Result |
|---|---|---|
| `testTradeConstruction` | Valid Trade construction. | PASSED |
| `testTradeInvalidBuyOrderID` | Rejection of an invalid Buy OrderID. | PASSED |
| `testTradeInvalidSellOrderID` | Rejection of an invalid Sell OrderID. | PASSED |
| `testTradeInvalidPrice` | Rejection of an invalid execution price. | PASSED |
| `testTradeInvalidQuantity` | Rejection of an invalid execution quantity. | PASSED |

These tests cover Trade construction and attribute validation. All five test cases have been successfully compiled and executed.

### 4.4 MatchingEngineTests

**Test cases:** 41  
**Confirmed result:** 41 PASSED

Compilation command:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic MatchingEngineTests.cpp MatchingEngine.cpp OrderBook.cpp -o MatchingEngineTests.exe
```

Execution command:

```powershell
./MatchingEngineTests.exe
```

#### Execute()

| Test | What It Validates | Result |
|---|---|---|
| `testMultiplePartialExecutions` | Multiple partial executions against an order. | PASSED |
| `testFinalExecutionAfterPartialExecutions` | Completion of an order after previous partial executions. | PASSED |
| `testExecuteZeroQuantity` | Rejection of a zero execution quantity. | PASSED |
| `testExecuteExceedingRemainingQuantity` | Rejection of execution exceeding the remaining quantity. | PASSED |

#### ProcessOrder() — Basic Matching

| Test | What It Validates | Result |
|---|---|---|
| `testBuyLimitMatchesSellLimit` | Matching of compatible Buy Limit and Sell Limit orders. | PASSED |
| `testSellLimitMatchesBuyLimit` | Matching of compatible Sell Limit and Buy Limit orders. | PASSED |
| `testBuyMarketMatchesSellLimit` | Matching of a Buy Market order against a Sell Limit order. | PASSED |
| `testSellMarketMatchesBuyLimit` | Matching of a Sell Market order against a Buy Limit order. | PASSED |

#### ProcessOrder() — Price and Quantity

| Test | What It Validates | Result |
|---|---|---|
| `testPartialExecution` | Partial execution of an incoming order. | PASSED |
| `testIncomingOrderMatchesMultipleRestingOrders` | Matching one incoming order against multiple resting orders. | PASSED |
| `testRemainingLimitOrderRestsInOrderBook` | Insertion of an unexecuted Limit order remainder into the OrderBook. | PASSED |
| `testMarketOrderRemainderIsCanceled` | Cancellation of an unexecuted Market order remainder. | PASSED |
| `testMarketOrderWithoutLiquidityIsCanceled` | Cancellation of a Market order without liquidity. | PASSED |

#### ProcessOrder() — Trade Correctness

| Test | What It Validates | Result |
|---|---|---|
| `testTradePriceUsesRestingOrderPrice` | Execution at the resting order's price. | PASSED |
| `testTradeIDsAreCorrect` | Correct assignment of TradeIDs. | PASSED |
| `testMultipleTradesAreStoredInOrder` | Preservation of execution order in Trade history. | PASSED |
| `testGetTradesForOrderWithMultipleTrades` | Retrieval of all TradeIDs associated with an order involved in multiple trades. | PASSED |
| `testGetTradesForOrderWithoutTrades` | Retrieval of an empty TradeID vector for an existing order with no executions. | PASSED |
| `testGetTradesForNonexistentOrder` | Return of `std::nullopt` when querying an OrderID absent from the trade index. | PASSED |

#### ProcessOrder() — Invalid Orders

| Test | What It Validates | Result |
|---|---|---|
| `testFilledOrderCannotBeProcessed` | Rejection of an already Filled incoming order. | PASSED |
| `testCanceledOrderCannotBeProcessed` | Rejection of an already Canceled incoming order. | PASSED |
| `testZeroRemainingQuantityCannotBeProcessed` | Rejection of an order with no remaining quantity. | PASSED |

#### ProcessOrder() — OrderBook Behavior

| Test | What It Validates | Result |
|---|---|---|
| `testFullyFilledRestingOrderIsRemoved` | Removal of a fully executed resting order. | PASSED |
| `testPartiallyFilledRestingOrderRemainsInBook` | Retention of a partially executed resting order. | PASSED |

#### ProcessOrder() — Edge Cases

| Test | What It Validates | Result |
|---|---|---|
| `testNoMatchWhenBuyLimitBelowBestAsk` | Prevention of matching when a Buy Limit price is below the best Ask. | PASSED |
| `testNoMatchWhenSellLimitAboveBestBid` | Prevention of matching when a Sell Limit price is above the best Bid. | PASSED |
| `testBuyLimitMatchesBestAskFirst` | Price priority when matching a Buy Limit order. | PASSED |
| `testSellLimitMatchesBestBidFirst` | Price priority when matching a Sell Limit order. | PASSED |
| `testFIFOWhenMultipleOrdersHaveSamePrice` | FIFO execution among resting orders at the same price. | PASSED |
| `testIncomingOrderFullyFilledAcrossMultipleLevels` | Full execution across multiple price levels. | PASSED |

#### ProcessOrder() — Order ID Management

| Test | What It Validates | Result |
|---|---|---|
| `testProcessOrderUniqueID` | Successful processing with a unique OrderID. | PASSED |
| `testProcessOrderDuplicateID` | Rejection of a duplicate OrderID. | PASSED |
| `testProcessOrderDuplicateIDAfterMarketOrder` | Prevention of OrderID reuse after processing a Market order. | PASSED |

#### ProcessOrder() — Interrupted Order Management

| Test | What It Validates | Result |
|---|---|---|
| `testInterruptedOrderIsRegistered` | Registration of an order when its processing is interrupted. | PASSED |
| `testInterruptedOrderRecovery` | Successful recovery and resumption of an interrupted order. | PASSED |
| `testInterruptedOrderRecoveryAfterConfirmedExecution` | Successful recovery and resumption of an interrupted and executed order.  | PASSED |
| `testInterruptedOrderGetsBlockedAfterThreeFailures` | Blocking an interrupted order after three consecutive failed recovery attempts. | PASSED |
| `testUnblockInterruptedOrder` | Manual unblocking of an interrupted order and resetting its failed-attempt counter. | PASSED |
| `testUnblockInterruptedOrderInvalidCases` | Rejection of invalid manual unblock operations. | PASSED |
| `testInterruptedOrderPreservesFifoPriority` | An interrupted order Preserves their FIFO priority. | PASSED |

#### ProcessOrder() — Sequential Order

| Test | What It Validates | Result |
|---|---|---|
| `testSequentialOrdersPreserveCumulativeState` | Preservation of cumulative order book state and trade history across sequential order processing. | PASSED |

### 4.5 ProcessOrderResultTests

**Test cases:** 6  
**Confirmed result:** 6 PASSED

Compilation command:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic ProcessOrderResultTests.cpp MatchingEngine.cpp OrderBook.cpp -o ProcessOrderResultTests.exe
```

Execution command:

```powershell
./ProcessOrderResultTests.exe
```

| Test | What It Validates | Result |
|---|---|---|
| `testProcessOrderResultCompletedAfterFullExecution` | Successful processing after full execution. | PASSED |
| `testProcessOrderResultCompletedWithRestingLimitOrder` | Successful processing when a Limit order remains in the OrderBook. | PASSED |
| `testProcessOrderResultCompletedWithCanceledMarketRemainder` | Successful processing when an unfilled Market remainder is canceled. | PASSED |
| `testProcessOrderResultFailedBeforeAnyTrade` | Failure reporting when processing fails before any execution is confirmed. | PASSED |
| `testProcessOrderResultPartiallyProcessedAfterTrade` | Partial processing reporting when a later step fails after an execution has been confirmed. | PASSED |
| `testProcessOrderResultRecoveryAfterConfirmedExecution` | Recovery after when an interrupted order has been confirmed. | PASSED |

These tests validate the three processing outcomes:

- `Completed`
- `Failed`
- `PartiallyProcessed`

They also verify that previously committed executions remain recorded when a subsequent processing step fails.

### 4.6 TradeTraitsTests

**Verification type:** Compile-time assertions

Compilation command:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -c TradeTraitsTests.cpp -o TradeTraitsTests.o
```

The suite uses `static_assert` and type traits to verify the exception-related properties of `Trade` and `TradeID`.

#### Trade Type Properties

| Assertion | What It Validates |
|---|---|
| `std::is_nothrow_copy_constructible_v<Trade>` | Trade can be copy-constructed without throwing. |
| `std::is_nothrow_move_constructible_v<Trade>` | Trade can be move-constructed without throwing. |
| `std::is_nothrow_copy_assignable_v<Trade>` | Trade can be copy-assigned without throwing. |
| `std::is_nothrow_move_assignable_v<Trade>` | Trade can be move-assigned without throwing. |

#### TradeID Type Properties

| Assertion | What It Validates |
|---|---|
| `std::is_nothrow_copy_constructible_v<TradeID>` | TradeID can be copy-constructed without throwing. |
| `std::is_nothrow_move_constructible_v<TradeID>` | TradeID can be move-constructed without throwing. |

#### Order Type Properties

| Assertion | What It Validates |
|---|---|
| `std::is_nothrow_copy_constructible_v<Order>` | Order can be copy-constructed without throwing. |
| `std::is_nothrow_move_constructible_v<Order>` | Order can be move-constructed without throwing. |

These assertions are evaluated by the compiler. A failed assertion causes compilation to fail.

They are not runtime test cases and are not included in the runtime test count.

## 5. Failure and Consistency Scenarios

The implemented test suites cover several important failure and consistency scenarios:

- Invalid Order construction and lifecycle operations.
- Invalid Trade attributes.
- Invalid execution quantities.
- Duplicate OrderID prevention.
- FIFO priority validation.
- FIFO index synchronization.
- OrderBook insertion and removal consistency.
- Prevalidation failures before execution.
- Preservation of unrelated orders after failed prevalidation.
- Processing failure before any confirmed execution.
- Processing failure after one or more confirmed executions.
- FIFO priority sequence overflow protection.
- Structural invariant verification across OrderBook internal data structures.
- Iterator and index correspondence validation after state-changing operations.

These tests help validate normal operation and selected exceptional conditions.

## 6. Known Testing Limitations

The current test suites validate individual components and selected interactions. However, some areas still require additional verification or development:

- Complete integration testing across all components.
- Deterministic fault-injection testing for allocation and insertion failures is not implemented. Rollback paths have been reviewed through code analysis; exhaustive runtime verification of exceptional allocation paths remains outside the current test scope.
- Multi-order market simulation.
- Expanded performance analysis, including warm-up iterations and comparisons across different price-level distributions.

### 7. Initial Performance Benchmark

An initial benchmark was implemented to measure `OrderBook` insertion performance.

#### OrderBook Insertion Benchmark

**Workload configuration:**
- 10,000 preconstructed Buy Limit orders.
- 10,000 distinct price levels.
- Quantity: 10 per order.
- 10 independent repetitions.
- A fresh `OrderBook` instance is created for each repetition.

**Measurement methodology:**

- Uses `std::chrono::steady_clock`.
- Measures only the execution time of the `insertOrder()` loop.
- Order construction takes place before the timed section.
- Inserted orders are validated using `findOrder()` after timing.
- Reports elapsed time, throughput, average, median, minimum, maximum, standard deviation, and coefficient of variation.

#### Recorded Results

One benchmark execution produced the following results:

| Metric | Result |
|---|---:|
| Orders per repetition | 10,000 |
| Repetitions | 10 |
| Average time | 17,306.4 μs |
| Average throughput | 578,187 orders/second |
| Throughput from average time | 577,821 orders/second |
| Median throughput | 580,380 orders/second |
| Minimum throughput | 539,450 orders/second |
| Maximum throughput | 591,370 orders/second |
| Standard deviation | 470.098 μs |
| Coefficient of variation | 2.71632% |

#### Interpretation and Limitations

The recorded execution shows relatively consistent insertion times across the ten repetitions, with a coefficient of variation of approximately 2.72%.

These results represent one benchmark execution under a specific workload and environment. They should not be interpreted as guaranteed or universal performance figures.

The current benchmark does not include warm-up iterations and evaluates only one price-level distribution. Further work is required to compare different workloads and improve the reliability of performance analysis.

## 8. Overall Testing Status

The confirmed runtime test results are:

- OrderTests: 22 passed.
- OrderBookTests: 34 passed.
- MatchingEngineTests: 41 passed.
- ProcessOrderResultTests: 6 passed.
- TradeTests: 5 passed.

**Total confirmed: 108 runtime tests passed, 0 failed.**

TradeTraitsTests contains six compile-time assertions covering copy and move properties of `Trade` and `TradeID`.

The current results demonstrate successful validation of the implemented component-level functionality and selected cross-component interactions. Broader integration testing, deterministic failure injection, and performance evaluation remain future development tasks.

This document should be updated as new tests are implemented and executed.
