#include "flash_lob/orace_book.hpp"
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

}
