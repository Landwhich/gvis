#pragma once

#include <chrono>

namespace GVIS {

// dedicated service locator class for timestamps and delta time
class Time {
  private:
    const static inline auto startTime = std::chrono::steady_clock::now(); 
    
  public:
    Time() = delete;
    Time(const Time&) = delete;
    Time& operator=(const Time&) = delete;
    ~Time() = delete;
    
    const static float DeltaTime() {
        auto high_resolution_time_delta = std::chrono::steady_clock::now() - startTime;  
        return std::chrono::duration<float, std::chrono::seconds::period>(high_resolution_time_delta).count();
    }
    
    static auto Now() { return std::chrono::steady_clock::now();  }
    static auto Stop(auto& t) { 
        auto delta = std::chrono::steady_clock::now() - t; 
        t += delta;
        return std::chrono::duration<float, 
               std::chrono::milliseconds::period>(delta).count();
    }
    const static auto Lap(auto t) {
        auto delta = std::chrono::steady_clock::now() - t; 
        return std::chrono::duration<float, 
               std::chrono::milliseconds::period>(delta).count();
    }
};

} // GVIS
