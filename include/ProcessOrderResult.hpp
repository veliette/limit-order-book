#pragma once

#include "Order.hpp"
#include "TradingTypes.hpp"

#include <exception>
#include <vector>

enum class ProcessingStatus {
    Completed,
    PartiallyProcessed,
    Failed
};

struct ProcessOrderResult {
    Order order;
    ProcessingStatus status;
    std::vector<TradeID> confirmedTrades;
    std::exception_ptr error;
};
