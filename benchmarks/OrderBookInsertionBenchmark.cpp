#include "OrderBook.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>

class OrderTestAccess {
public:
    static void assignFifoPriority(Order& order, FifoPriority priority) {
        order.assignFifoPriority(priority);
    }
};

double executeRep(const std::vector<Order>& orders);

int main() {
    constexpr int repetitions = 10;

    std::vector<double> executionTimes;

    if (repetitions <= 0) {
        std::cerr << "Invalid repetitions.\n";
        return -1;
    }

    executionTimes.reserve(repetitions);

    std::vector<Order> orders;
    orders.reserve(10000);

    for (OrderID i = 1; i <= 10000; i++) {
        Order order(static_cast<OrderID>(i), Side::Buy, OrderType::Limit, static_cast<Price>(i), 10);

        OrderTestAccess::assignFifoPriority(order, static_cast<FifoPriority>(i));

        orders.push_back(order);
    }

    for (int i = 0; i < repetitions; i++) {
        executionTimes.push_back(executeRep(orders));
        
        if (executionTimes[i] == -1)
            return -1;
    }

    double averageThroughput = 0.0;

    std::cout << '\n';

    for (const auto& executionTime : executionTimes) {
        std::cout << "Orders inserted: " << orders.size() << '\n';
        std::cout << "Elapsed time: " << executionTime << " microseconds\n";

        double throughput = static_cast<double>(orders.size()) / (executionTime / 1'000'000.0);
        averageThroughput += throughput;

        std::cout << "Throughput: " << throughput << " orders/second\n\n";
    }

    double averageTime = 0.0;
    double median = 0.0;
    double standardDeviation = 0.0;

    std::sort(executionTimes.begin(), executionTimes.end());

    for (const auto& executionTime : executionTimes) {
        averageTime += executionTime;
    }

    averageTime /= repetitions;
    averageThroughput /= repetitions;

    for (const auto& executionTime : executionTimes) {
        standardDeviation += (executionTime - averageTime) * (executionTime - averageTime);
    }

    standardDeviation = std::sqrt(standardDeviation / (repetitions - 1));

    if (repetitions % 2 == 0)
        median = (executionTimes[repetitions / 2 - 1] + executionTimes[repetitions / 2]) / 2.0;
    else
        median = executionTimes[repetitions / 2];

    double throughputFromAverageTime = static_cast<double>(orders.size()) / (averageTime / 1'000'000.0);
    double medianThroughput = static_cast<double>(orders.size()) / (median / 1'000'000.0);
    double minimumThroughput = static_cast<double>(orders.size()) / (*executionTimes.rbegin() / 1'000'000.0);
    double maximumThroughput = static_cast<double>(orders.size()) / (*executionTimes.begin() / 1'000'000.0);
    double coefficientOfVariation = standardDeviation / averageTime * 100;

    std::cout << "Average Time: " << averageTime << " microseconds\n";
    std::cout << "Average Throughput: " << averageThroughput << " orders/second\n";
    std::cout << "Average Throughput from Average Time: " << throughputFromAverageTime << " orders/second\n";
    std::cout << "Median: " << medianThroughput << " orders/second\n";
    std::cout << "Minimum: " << minimumThroughput << " orders/second\n";
    std::cout << "Maximum: " << maximumThroughput << " orders/second\n";
    std::cout << "Standard Deviation: " << standardDeviation << " microseconds\n";
    std::cout << "Coefficient of Variation: " << coefficientOfVariation << "%\n\n";

    return 0;
}

double executeRep(const std::vector<Order>& orders) {
    OrderBook orderBook;

    auto start = std::chrono::steady_clock::now();

    for (const auto& order : orders) {
        orderBook.insertOrder(order);
    }

    auto end = std::chrono::steady_clock::now();

    for (const auto& order : orders) {
        if (orderBook.findOrder(order.getID()) == nullptr) {
            std::cerr << "Benchmark validation failed at order " << order.getID() << '\n';
            return -1;
        }
    }

    std::chrono::duration<double, std::micro> elapsed = end - start;

    if (elapsed.count() <= 0) {
        std::cerr << "Invalid benchmark duration.\n";
        return -1;
    }

    return elapsed.count();
}

