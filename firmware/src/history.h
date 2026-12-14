// calor-seguro — histórico em anel (lógica pura, sem Arduino.h).
// 288 amostras de 5 min = 24 h de índice de calor, sem alocação dinâmica.
#pragma once

#include <cstddef>
#include <cstdint>

namespace calorseguro {

class HeatHistory {
 public:
  static constexpr std::size_t kCapacity = 288;

  void Push(float heat_index_c);
  std::size_t size() const { return size_; }
  float At(std::size_t i) const;  // 0 = mais antiga
  float Max() const;
  float Min() const;
  float Mean() const;
  // Amostras (×5 min) com índice >= limiar.
  std::size_t SamplesAtOrAbove(float threshold_c) const;
  // Tendência °C/hora pela regressão linear das amostras (5 min cada).
  float TrendPerHour() const;
  void Clear();

 private:
  float samples_[kCapacity] = {};
  std::size_t head_ = 0;  // próxima posição de escrita
  std::size_t size_ = 0;
};

}  // namespace calorseguro
