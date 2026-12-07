#pragma once

#include "matching_engine_api.h"

#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <unordered_map>
#include <algorithm>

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
  uint32_t match_against(BookMap& opposite, uint64_t taker_id, uint64_t seq, uint8_t taker_side, uint32_t remaining, CanCrossFn&& can_cross, EmitFn&& emit){
    while(remaining > 0 && !opposite.empty()){
      auto level_it = opposite.begin();
      if(!can_cross(level_it->first)){
        break;
      }

      Level& level = level_it->second;
      while(remaining > 0 && !level.orders.empty()){
        Order& resting_order = level.orders.front();
        const uint32_t fill_qty = std::min(remaining, resting_order.quantity);

        me_report_t trade{};
        trade.type = ME_TRADE;
        trade.side = taker_side;
        trade.sequence_number = seq;
        trade.order_id = taker_id;
        trade.price_ticks = resting_order.price_ticks;
        trade.quantity = fill_qty;
        trade.maker_order_id = resting_order.order_id;
        trade.taker_order_id = taker_id;
        emit(trade);

        remaining -= fill_qty;
        resting_order.quantity -= fill_qty;
        level.total_qty -= fill_qty;

        if(resting_order.quantity == 0){
          index_.erase(resting_order.order_id);
          level.orders.pop_front();
        }
      }

      if(level.orders.empty()){
        opposite.erase(level_it);
      }
    }

    return remaining;
  }

  void rest_order(uint64_t order_id, int64_t price_ticks, uint32_t qty, uint8_t side){
    Level& level = (side == 0) ? bids_[price_ticks] : asks_[price_ticks];
    level.orders.push_back(Order{order_id, price_ticks, qty, side});
    level.total_qty += qty;

    auto it = std::prev(level.orders.end());
    index_.emplace(order_id, Locator{side, price_ticks, it});
  }

  void remove_resting(IndexMap::iterator idx_it){
    const Locator loc = idx_it->second;
    index_.erase(idx_it);

    auto erase_from = [&]<typename T>(T& book){
      auto level_it = book.find(loc.price_ticks);
      level_it->second.total_qty -= loc.order_it->quantity;
      level_it->second.orders.erase(loc.order_it);
      if(level_it->second.orders.empty()){
        book.erase(level_it);
      }
    };

    if(loc.side == 0){
      erase_from(bids_);
    }else{
      erase_from(asks_);
    }
  }

public:
  template<typename EmitFn>
  void on_new_order(const new_order_t& order, EmitFn&& emit){
    me_report_t ack{};
    ack.type = ME_ORDER_ACK;
    ack.side = order.side;
    ack.sequence_number = order.sequence_number;
    ack.order_id = order.order_id;
    ack.price_ticks = order.price_ticks;
    ack.quantity = order.quantity;
    emit(ack);

    uint32_t remaining = order.quantity;
    if(order.side == 0){
      remaining = match_against(
                  asks_, order.order_id, order.sequence_number, order.side, remaining,
                  [&](int64_t best_price){ return best_price <= order.price_ticks; },
                  emit
                );
    }else{
      remaining = match_against(
                  bids_, order.order_id, order.sequence_number, order.side, remaining,
                  [&](int64_t best_price){ return best_price >= order.price_ticks; },
                  emit
                );
    }

    if(remaining > 0){
      if(order.ioc != 0){
        me_report_t cancel_ack{};
        cancel_ack.type = ME_CANCEL_ACK;
        cancel_ack.side = order.side;
        cancel_ack.sequence_number = order.sequence_number;
        cancel_ack.order_id = order.order_id;
        cancel_ack.price_ticks = order.price_ticks;
        emit(cancel_ack);
      }else{
        rest_order(order.order_id, order.price_ticks, remaining, order.side);
      }
    }
  }

  template<typename EmitFn>
  void on_cancel(const cancel_t& cancel, EmitFn&& emit){
    auto idx_it = index_.find(cancel.order_id);
    if(idx_it == index_.end()){
      me_report_t rej{};
      rej.type = ME_CANCEL_REJECT;
      rej.sequence_number = cancel.sequence_number;
      rej.order_id = cancel.order_id;
      emit(rej);
      return;
    }

    const uint8_t side = idx_it->second.side;
    const int64_t price = idx_it->second.price_ticks;
    remove_resting(idx_it);

    me_report_t ack{};
    ack.type = ME_CANCEL_ACK;
    ack.side = side;
    ack.sequence_number = cancel.sequence_number;
    ack.order_id = cancel.order_id;
    ack.price_ticks = price;
    emit(ack);
  }

  template<typename EmitFn>
  void on_modify(const modify_t& mod, EmitFn&& emit){
    auto idx_it = index_.find(mod.order_id);
    if(idx_it == index_.end()){
      me_report_t rej{};
      rej.type = ME_MODIFY_REJECT;
      rej.sequence_number = mod.sequence_number;
      rej.order_id = mod.order_id;
      emit(rej);
      return;
    }

    const uint8_t side = idx_it->second.side;
    remove_resting(idx_it);

    uint32_t remaining = mod.new_quantity;
    if(side == 0){
      remaining = match_against(
                  asks_, mod.order_id, mod.sequence_number, side, remaining,
                  [&](int64_t best_price){ return best_price <= mod.new_price_ticks; },
                  emit
                );
    }else{
      remaining = match_against(
                  bids_, mod.order_id, mod.sequence_number, side, remaining,
                  [&](int64_t best_price){ return best_price >= order.new_price_ticks; },
                  emit
                );
    }

    if(remaining > 0){
      rest_order(mod.order_id, mod.new_price_ticks, remaining, side);
    }

    me_report_t ack{};
    ack.type = ME_MODIFY_ACK;
    ack.side = side;
    ack.sequence_number = mod.sequence_number;
    ack.order_id = mod.order_id;
    ack.price_ticks = mod.new_price_ticks;
    ack.quantity = mod.new_quantity;
    emit(ack);
  }

  [[nodiscard]]
  int64_t best_bid() const{
    return bids_.empty() ? std::numeric_limits<int64_t>::min() : bids_.begin()->first;
  }

  [[nodiscard]]
  int64_t best_ask() const{
    return asks_.empty() ? std::numeric_limits<int64_t>::max() : asks_.begin()->first;
  }

  [[nodiscard]]
  uint64_t depth_at(int64_t price_ticks, uint8_t side) const{
    if(side == 0){
      auto it = bids_.find(price_ticks);
      return it == bids_.end() ? 0 : it->second.total_qty;
    }

    auto it = asks_.find(price_ticks);
    return it == asks_.end() ? 0 : it->second.total_qty;
  }

  void clear(){
    bids_.clear();
    asks_.clear();
    index_.clear();
  }
};

} // namespace flash1_lob
