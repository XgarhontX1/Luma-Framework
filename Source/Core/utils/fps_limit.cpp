#include "fps_limit.hpp"

#include <atomic>
#include <cstdlib>
#include <format>

#include <Windows.h>

#include "utils/log.hpp"

namespace Luma::Utils::Limiter {

namespace {
std::atomic<float> target_fps = 0.0f; // atomic makes this one-instance global static // TODO: extern? dxgi_hooks is troll
std::atomic<float> timer_threshold_ms = 2.5f; // 2.5ms
std::atomic<float> timer_spin_ms = 2.f; // 2ms
std::atomic<bool> limit_dirty = true;
std::atomic<LONGLONG> ticks_late = 0;
std::atomic<uint8_t> dxgi_block_mode = 0;

HANDLE timer = nullptr; // CreateWaitableTimerEx

LONGLONG tick_deadline = 0;
LONGLONG ticks_period = 0;
LONGLONG ticks_threshold = 0;
LONGLONG ticks_spin = 0;

LONGLONG ticks_freq = 0; // QueryPerformanceFrequency
LONGLONG QpcNow()
{
   LARGE_INTEGER value;
   QueryPerformanceCounter(&value);
   return value.QuadPart;
}
}

void SetFPS(float fps)
{
   target_fps.store(fps, std::memory_order_relaxed);
   limit_dirty.store(true, std::memory_order_relaxed);
}
void SetTimerThreshold(float ms)
{
   timer_threshold_ms.store(ms, std::memory_order_relaxed);
   limit_dirty.store(true, std::memory_order_relaxed);
}
void SetTimerSpin(float ms)
{
   timer_spin_ms.store(ms, std::memory_order_relaxed);
   limit_dirty.store(true, std::memory_order_relaxed);
}
float GetLateMs() // just stats
{
   return ticks_late.load(std::memory_order_relaxed) * 1000.f / static_cast<float>(ticks_freq);
}

void PrePresent()
{
   // fps
   const float fps = target_fps.load(std::memory_order_relaxed);
   if (fps <= 0.0f) return; // none

   // setup
   [[unlikely]] if (!timer)
   {
      LARGE_INTEGER value;
      if (!QueryPerformanceFrequency(&value))
      {
         MessageBoxA(nullptr, "FATAL! QueryPerformanceFrequency failed", "Luma", MB_ICONERROR);
         std::exit(EXIT_FAILURE);
      }
      ticks_freq = value.QuadPart;


      timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
      if (!timer)
      {
         MessageBoxA(nullptr, "FATAL! CreateWaitableTimerEx failed", "Luma", MB_ICONERROR);
         std::exit(EXIT_FAILURE);
      }
   }

   // update FPS if dirty
   LONGLONG now = QpcNow();
   [[unlikely]] if (limit_dirty.load(std::memory_order_relaxed))
   {
      limit_dirty.store(false, std::memory_order_relaxed);

      ticks_threshold = static_cast<LONGLONG>(static_cast<double>(ticks_freq) * static_cast<double>(timer_threshold_ms.load(std::memory_order_relaxed) / 1000.0));
      ticks_spin = static_cast<LONGLONG>(static_cast<double>(ticks_freq) * static_cast<double>(timer_spin_ms.load(std::memory_order_relaxed) / 1000.0));

      if (fps > 0.0f) ticks_period = static_cast<LONGLONG>(static_cast<double>(ticks_freq) / static_cast<double>(fps));

      tick_deadline = now;

      Luma::Utils::Log::Info("Limiter: FPS {}, ticks_threshold {}, ticks_spin {}, ticks_period {}, ticks_freq {}", fps, ticks_threshold, ticks_spin, ticks_period, ticks_freq);
   }

   // ideal / deadline https://github.com/pmnoxx/display-commander/blob/9a2897fc33fd4ae690e8afc3b5d59eb8bd2cd932/src/addons/display_commander/swapchain_events.cpp#L1202
   tick_deadline += ticks_period;

   // sleep
   LONGLONG remaining = tick_deadline - now;
   [[likely]] if (remaining > 0) // on time
   {
      // timer
      if (remaining > ticks_threshold)
      {
         LONGLONG wait_ticks_100ns = (remaining - ticks_spin) * 10'000'000 / ticks_freq;

         LARGE_INTEGER due;
         due.QuadPart = -wait_ticks_100ns;

         SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE); // TODO: should check fail?
         WaitForSingleObject(timer, INFINITE);
      }

      now = QpcNow();
      ticks_late.store(now - tick_deadline, std::memory_order_relaxed);

      // spin
      while (now < tick_deadline)
      {
         YieldProcessor(); // _mm_pause();
         now = QpcNow();
      }
   }
   else [[unlikely]] // late
   {
      ticks_late.store(now - tick_deadline, std::memory_order_relaxed);
      tick_deadline = now; // reset deadline
   }
}
}
