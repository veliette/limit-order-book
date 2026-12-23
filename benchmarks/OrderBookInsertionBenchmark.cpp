#include "OrderBook.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using Scenario = std::pair<int, int>;

class OrderTestAccess {
public:
    static void assignFifoPriority(Order& order, FifoPriority priority) {
        order.assignFifoPriority(priority);
    }
};

std::vector<Order> generateOrders(int numberOfOrders, int numberOfPriceLevels);
double executeRep(const std::vector<Order>& orders);
bool executeScenario(int warmupIterations, int repetitions, bool showIndividualThroughputs, std::vector<double>& executionTimes, 
    const std::vector<Order>& orders);

int main() {
    constexpr int repetitions = 20;
    constexpr int warmupIterations = 2;
    constexpr bool showIndividualThroughputs = false;

    std::vector<double> executionTimes;
    std::vector<Scenario> scenarios = {{10000, 1}, {10000, 10}, {10000, 100}, {10000, 10000}};

    if (repetitions < 2) {
        std::cerr << "Invalid repetitions.\n";
        return -1;
    }

    if (warmupIterations < 0) {
        std::cerr << "Invalid warmup iterations.\n";
        return -1;
    }

    executionTimes.reserve(repetitions);

    std::cout << '\n';

    for (const auto& [numberOfOrders, numberOfPriceLevels] : scenarios) {
        executionTimes.clear();

        std::vector<Order> orders = generateOrders(numberOfOrders, numberOfPriceLevels);

        if (orders.empty())
            return -1;

        std::cout << "CASE: " << numberOfOrders << " ORDERS, " << numberOfPriceLevels << " PRICE LEVELS.\n\n";

        bool executed = executeScenario(warmupIterations, repetitions, showIndividualThroughputs, executionTimes, orders);

        if (!executed) {
            std::cerr << "Benchmark failed at scenario: " << numberOfOrders << " orders, " << numberOfPriceLevels << " price levels.\n";
            return -1;
        }
    }

    return 0;
}

std::vector<Order> generateOrders(int numberOfOrders, int numberOfPriceLevels) {
    std::vector<Order> orders;

    if (numberOfOrders <= 0 || numberOfPriceLevels <= 0 || numberOfPriceLevels > numberOfOrders)
        return orders;

    orders.reserve(numberOfOrders);

    for (OrderID i = 1; i <= numberOfOrders; i++) {
        OrderID id = static_cast<OrderID>(i);
        Price price = static_cast<Price>(1 + ((i-1) % numberOfPriceLevels));

        Order order(id, Side::Buy, OrderType::Limit, price, 10);

        OrderTestAccess::assignFifoPriority(order, static_cast<FifoPriority>(i));

        orders.push_back(order);
    }

    return orders;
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

bool executeScenario(int warmupIterations, int repetitions, bool showIndividualThroughputs, std::vector<double>& executionTimes, 
    const std::vector<Order>& orders) {
    for (int i = 0; i < warmupIterations; i++) {
        double warmup = executeRep(orders);

        if (warmup < 0)
            return false;
    }

    for (int i = 0; i < repetitions; i++) {
        double executionTime = executeRep(orders);

        if (executionTime < 0)
            return false;

        executionTimes.push_back(executionTime);
    }

    double averageThroughput = 0.0;

    if (showIndividualThroughputs)
        std::cout << "Throughputs: \n";

    for (const auto& executionTime : executionTimes) {
        double throughput = static_cast<double>(orders.size()) / (executionTime / 1'000'000.0);

        if (showIndividualThroughputs)
            std::cout << "  " << throughput << '\n';

        averageThroughput += throughput;
    }

    if (showIndividualThroughputs)
        std::cout << '\n';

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
    std::cout << "Minimum Throughput: " << minimumThroughput << " orders/second\n";
    std::cout << "Maximum Throughput: " << maximumThroughput << " orders/second\n";
    std::cout << "Median Throughput: " << medianThroughput << " orders/second\n";
    std::cout << "Standard Deviation: " << standardDeviation << " microseconds\n";
    std::cout << "Coefficient of Variation: " << coefficientOfVariation << "%\n\n";

    return true;
}

