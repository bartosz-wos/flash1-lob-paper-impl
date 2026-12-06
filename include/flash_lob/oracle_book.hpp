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

  BidMap bids_;
  AskMap asks_;
  IndexMap index_;

  template<typename BookMap, typename CanCrossFn, typename EmitFn>
  uint32_t match_against(BookMap& opposite, uint64_t taker_id, uint64_t seq, uint8_t taker_side, uint32_t remaining, CanCrossFn&& can_Cross, EmitFn&& emit);

  void rest_order(uint64_t order_id, int64_t price_ticks, uint32_t qty, uint8_t side);

  void remove_resting(IndexMap::iterator idx_it);

public:
  [[nodiscard]]
  int64_t best_bid() const{
    return bids_.empty() ? std::numeric_limits<int64_t>::min() : bids_.begin()->first;
  }

  [[nodiscard]]
  int64_t best_ask() const{
    return asks_.empty() ? std::numeric_limits<int64_t>::max() : asks_.begin()->first;
  }

  void clear(){
    bids_.clear();
    asks_.clear();
    index_.clear();
  }
};

} // namespace flash1_lob
