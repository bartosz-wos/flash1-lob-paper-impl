#pragma once

#include "matching_engine_api.h"

namespace flash1_lob{

class OracleBook{
private:
  struct Order{
    uint64_t order_id;
    int64_t price_ticks; // int64_t for some reason, because of the API
    uint32_t quantity;
    uint8_t side;
  };

  struct Level{
    std::list<Order> orders;
    uint64_t total_qty = 0;
  };

  struct Locator{
    uint8_t side;
    int64_t price_ticks;
    std::list<Order>::iterator order_it;
  };

  using BidMap = std::map<int64_t, Level, std::greater<int64_t>>;
  using AskMap = std::map<int64_t, Level, std::less<int64_t>>;
  using IndexMap = std::unordered_map<uint64_t, Locator>;
};

} flash1_lob
