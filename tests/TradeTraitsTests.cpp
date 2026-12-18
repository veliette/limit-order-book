#include "MatchingEngine.hpp"

#include <type_traits>

static_assert(std::is_nothrow_copy_constructible_v<Trade>);
static_assert(std::is_nothrow_move_constructible_v<Trade>);

static_assert(std::is_nothrow_copy_assignable_v<Trade>);
static_assert(std::is_nothrow_move_assignable_v<Trade>);

static_assert(std::is_nothrow_copy_constructible_v<TradeID>);
static_assert(std::is_nothrow_move_constructible_v<TradeID>);

int main() {
    return 0;
}
