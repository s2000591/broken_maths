#pragma once
#include <array>
#include <atomic>
#include <cstdint>
namespace bm {
// Best-effort UI display only. No audio-thread allocations/locks.
// Individual atomic samples are safe even if a snapshot overlaps wraparound.
class ScopeBuffer {
public:
 static constexpr unsigned length=512;
 using Frame=std::array<std::array<float,length>,2>;
private:
 std::array<std::array<std::atomic<float>,length>,2> samples{};
 std::atomic<unsigned> cursor{0};
 unsigned decimate=0;
public:
 void push(float l,float r) noexcept {
  if(++decimate<4)return;decimate=0;
  auto n=cursor.load(std::memory_order_relaxed);
  samples[0][n].store(l,std::memory_order_relaxed);
  samples[1][n].store(r,std::memory_order_relaxed);
  cursor.store((n+1)%length,std::memory_order_release);
 }
 Frame read()const noexcept {
  Frame f{};auto n=cursor.load(std::memory_order_acquire);
  for(unsigned i=0;i<length;++i)for(unsigned ch=0;ch<2;++ch)f[ch][i]=samples[ch][(n+i)%length].load(std::memory_order_relaxed);
  return f;
 }
};
static_assert(std::atomic<float>::is_always_lock_free);
}
