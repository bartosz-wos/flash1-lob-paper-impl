#include "flash_lob/oracle_book.hpp"
#include "matching_engine_api.h"

namespace{

flash1_lob::OracleBook g_book;
const me_transport_t* g_transport{ nullptr };
void* g_report_sink{ nullptr };

inline void emit_report(const me_report_t& report){
  while(!g_transport->push(g_report_sink, &report)){
    // spin
  }
}

} // anonymous namespace

#define ABI_EXPORT __attribute__((visibility("default"))) // no-op unless -fvisibility=hidden used


extern "C"{

ABI_EXPORT
void engine_init(uint64_t /* seed */, const me_transport_t* transport, void* report_sink){
  g_transport = transport;
  g_report_sink = report_sink;
  g_book.clear();
}

ABI_EXPORT
void engine_shutdown(void){
  g_book.clear();
  g_transport = nullptr;
  g_report_sink = nullptr;
}

ABI_EXPORT
void engine_on_new_order(const new_order_t* order){
  g_book.on_new_order(*order, emit_report);
}

ABI_EXPORT
void engine_on_cancel(const cancel_t* cancel){
  g_book.on_cancel(*cancel, emit_report);
}

ABI_EXPORT
void engine_on_modify(const modify_t* modify){
  g_book.on_modify(*modify, emit_report);
}

ABI_EXPORT
void engine_flush(void){}

ABI_EXPORT
int64_t engine_query_best_bid(void){
  return g_book.best_bid();
}

ABI_EXPORT
int64_t engine_query_best_ask(void){
  return g_book.best_ask();
}

ABI_EXPORT
uint64_t engine_query_depth_at(int64_t price_ticks, uint8_t side){
  return g_book.depth_at(price_ticks, side);
}

} // extern "C"
