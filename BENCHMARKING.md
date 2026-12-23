# Benchmarking — Limit Order Book

**Date:** December 23, 2026  
**Build configuration:** Release  
**Compiler optimization:** `-O2`  
**Assertions:** Disabled with `-DNDEBUG`  

## 1. Objective

Evaluate the insertion performance of the `OrderBook` implementation under different price-level distributions.

The benchmark measures how the number of distinct price levels affects insertion time and throughput when inserting a fixed number of orders.

This experiment focuses exclusively on order insertion. Matching performance, cancellations, and other operations are outside its scope.

## 2. Test Environment

**Hardware**
- CPU: Intel Core i5-1135G7 (11th Gen)
- Physical cores: 4
- Logical processors: 8
- Reported base frequency: 2.42 GHz
- L1 cache: 320 KB
- L2 cache: 5 MB
- L3 cache: 8 MB

**Execution environment**
- Device form factor: All-in-One desktop computer
- Manufacturer: Acer
- Operating system: Windows
- IDE / terminal: Visual Studio Code integrated terminal

**Compiler configuration**
- GCC 16.2.0 (MSYS2 Rev4)

```bash
g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic -Iinclude benchmarks/OrderBookInsertionBenchmark.cpp src/OrderBook.cpp -o OrderBookBenchmark.exe
```

`-O2` enables compiler optimizations, while `-DNDEBUG` disables assertions.

## 3. Workload Design

Each scenario inserts 10,000 Buy Limit orders into a fresh `OrderBook`.

All orders have:
- Sequential IDs, starting at 1
- Side: Buy
- Type: Limit
- Quantity: 10
- Prices distributed across the configured number of price levels
- FIFO priorities assigned in insertion order

The price assigned to each order follows a cyclic distribution:

```cpp
price = 1 + ((i - 1) % numberOfPriceLevels);
```

### Scenarios

| Scenario | Orders | Distinct price levels |
|---|---:|---:|
| 1 | 10,000 | 1 |
| 2 | 10,000 | 10 |
| 3 | 10,000 | 100 |
| 4 | 10,000 | 10,000 |

This allows us to compare insertion behavior while keeping the total number of orders constant.

## 4. Measurement Methodology

Each scenario uses:
- 2 warm-up iterations.
- 20 measured repetitions.
- A fresh `OrderBook` for each execution.

The benchmark measures only the insertion loop using `std::chrono::steady_clock`.

Order generation takes place outside the timed interval.

After the timed insertion loop, the benchmark checks that every generated order can be located using `findOrder`. Since `insertOrder` returns void, insertion acceptance is not checked directly. The post-insertion lookup acts as an indirect validation of order accessibility.

## 5. Metrics

The benchmark reports the following metrics:

- **Average Time:** Arithmetic mean of measured execution times.
- **Average Throughput:** Arithmetic mean of the individual repetition throughputs.
- **Average Throughput from Average Time:** Number of orders divided by average execution time.
- **Minimum Throughput:** Lowest observed throughput.
- **Maximum Throughput:** Highest observed throughput.
- **Median Throughput:** Throughput calculated using median execution time.
- **Standard Deviation:** Sample standard deviation of execution times.
- **Coefficient of Variation (CV):** Relative dispersion of execution times.

The coefficient of variation is calculated as:

```math
CV = \frac{s}{\bar{x}} \times 100
```

Where:
- $`s`$ is the sample standard deviation.
- $`\bar{x}`$ is the average execution time.

A lower CV indicates lower relative dispersion across repetitions. It does not, by itself, establish measurement accuracy.

## 6. Results — December 23, 2026

**Release build — 20 repetitions per scenario**

| Price levels | Average time (µs) | Average throughput (orders/s) | Throughput from average time (orders/s) | Min throughput (orders/s) | Max throughput (orders/s) | Median throughput (orders/s) | Std. dev. (µs) | CV |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 2,846.20 | 3,530,120 | 3,513,460 | 2,804,730 | 3,794,630 | 3,605,750 | 215.083 | 7.56% |
| 10 | 2,578.21 | 3,904,000 | 3,878,670 | 3,267,550 | 4,527,550 | 3,904,570 | 213.793 | 8.29% |
| 100 | 2,498.30 | 4,012,050 | 4,002,730 | 3,656,040 | 4,311,650 | 4,041,550 | 124.278 | 4.97% |
| 10,000 | 4,459.68 | 2,266,560 | 2,242,320 | 1,884,840 | 2,660,490 | 2,273,760 | 474.800 | 10.65% |

### 6.1 Initial Observations

- The 100-price-level scenario achieved the highest average throughput, approximately 4.01 million orders per second.
- The 100-price-level scenario also exhibited the lowest coefficient of variation (4.97%).
- The 10,000-price-level scenario had the highest average execution time and lowest average throughput.
- The 1-price-level and 10-price-level scenarios showed intermediate performance.

The 10,000-level scenario required approximately 1.79 times the average insertion time of the 100-level scenario.

### 6.2 Interpretation

The results suggest that the distribution of orders across price levels has a measurable relationship with insertion performance.

However, the current measurements do not establish the underlying cause of these differences.

Potential factors to investigate include:  
- Price-level lookup costs.
- Ordered-map operations.
- Memory allocation patterns.
- Cache locality.
- Internal index maintenance.

Further experiments and implementation analysis are necessary before attributing performance differences to any particular factor.

## 7. Limitations

These results represent measurements from one machine and one execution environment.

The following limitations should be considered:

- Background processes may affect execution times.
- CPU frequency and thermal behavior may vary.
- Short benchmark executions can be sensitive to system-level noise.
- A successful `findOrder` validation confirms order accessibility but does not independently verify every internal data structure invariant.
- The current workload measures insertion only and does not represent a complete trading workload.
- The benchmark does not explicitly catch exceptions thrown during insertion. An unexpected insertion exception therefore terminates the benchmark rather than producing a controlled failure report.

The results should therefore be treated as an initial performance baseline rather than a definitive characterization of the implementation.

## 8. Future Work

Planned improvements and investigations:

- [ ] Preserve and inspect individual execution times.
- [ ] Analyze the distribution of measurements.
- [ ] Investigate potential outliers without arbitrarily discarding observations.
- [ ] Evaluate reproducibility across independent benchmark runs.
- [ ] Investigate the performance differences between price-level configurations.
- [ ] Consider additional workload distributions.
- [ ] Document compiler version and exact system conditions for future comparisons.
- [ ] Evaluate stronger internal consistency validation.

---

**Status:** Initial Release benchmark documented. Further statistical analysis pending.
