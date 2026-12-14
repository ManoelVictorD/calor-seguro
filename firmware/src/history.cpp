// calor-seguro — histórico em anel (implementação). Ver history.h.
#include "history.h"

#include <cmath>

namespace calorseguro {

void HeatHistory::Push(float heat_index_c) {
  if (!std::isfinite(heat_index_c)) return;
  samples_[head_] = heat_index_c;
  head_ = (head_ + 1) % kCapacity;
  if (size_ < kCapacity) size_++;
}

float HeatHistory::At(std::size_t i) const {
  if (size_ == 0 || i >= size_) return 0.0f;
  const std::size_t start = (head_ + kCapacity - size_) % kCapacity;
  return samples_[(start + i) % kCapacity];
}

float HeatHistory::Max() const {
  float m = size_ ? At(0) : 0.0f;
  for (std::size_t i = 1; i < size_; i++) m = At(i) > m ? At(i) : m;
  return m;
}

float HeatHistory::Min() const {
  float m = size_ ? At(0) : 0.0f;
  for (std::size_t i = 1; i < size_; i++) m = At(i) < m ? At(i) : m;
  return m;
}

float HeatHistory::Mean() const {
  if (size_ == 0) return 0.0f;
  double sum = 0.0;
  for (std::size_t i = 0; i < size_; i++) sum += At(i);
  return static_cast<float>(sum / static_cast<double>(size_));
}

std::size_t HeatHistory::SamplesAtOrAbove(float threshold_c) const {
  std::size_t n = 0;
  for (std::size_t i = 0; i < size_; i++) {
    if (At(i) >= threshold_c) n++;
  }
  return n;
}

float HeatHistory::TrendPerHour() const {
  if (size_ < 2) return 0.0f;
  const double n = static_cast<double>(size_);
  double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
  for (std::size_t i = 0; i < size_; i++) {
    const double x = static_cast<double>(i) * (5.0 / 60.0);  // horas
    const double y = At(i);
    sx += x;
    sy += y;
    sxx += x * x;
    sxy += x * y;
  }
  const double denom = n * sxx - sx * sx;
  if (denom == 0.0) return 0.0f;
  return static_cast<float>((n * sxy - sx * sy) / denom);
}

void HeatHistory::Clear() {
  head_ = 0;
  size_ = 0;
}

}  // namespace calorseguro
