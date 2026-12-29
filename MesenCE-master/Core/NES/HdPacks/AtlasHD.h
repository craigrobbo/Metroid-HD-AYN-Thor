#pragma once
#include <atomic>
#include <string>
// One emulator per process. Loader data is accessed on the emulation thread.
namespace AtlasHD {
 inline std::string reason;
 inline int fixed=0,patched=0;
 inline std::atomic<bool> rendered{false};
 inline void reset(){reason.clear();fixed=patched=0;rendered.store(false);}
 inline void hit(){if(!rendered.load(std::memory_order_relaxed))rendered.store(true,std::memory_order_relaxed);}
}
