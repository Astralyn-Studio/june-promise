#pragma once
#include <chrono>
#include <array>
namespace meter {
using Watch=std::chrono::steady_clock;
inline auto boot=Watch::now(),stamp=boot;
using Sample=std::array<double,14>;
inline Sample row{};
inline bool enabled=false;
inline double ms(Watch::time_point t){return std::chrono::duration<double,std::milli>(Watch::now()-t).count();}
inline void begin(){if(enabled){stamp=Watch::now();row.fill(0);}}
inline void mark(int n){if(enabled){row[n]+=ms(stamp);stamp=Watch::now();}}
}
