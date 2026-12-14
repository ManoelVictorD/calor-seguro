// calor-seguro — máquina de alerta (implementação). Ver alert.h.
#include "alert.h"

namespace calorseguro {

bool ValidateAlertConfig(const AlertConfig& c) {
  if (!ValidateHeatConfig(c.heat)) return false;
  if (c.upgrade_persist_ms > 3600000U) return false;
  if (c.downgrade_persist_ms > 3600000U) return false;
  if (c.fault_after_invalid < 1 || c.fault_after_invalid > 20) return false;
  if (c.max_silence_min < 1 || c.max_silence_min > 120) return false;
  if (c.max_silence_extreme_min > c.max_silence_min) return false;
  return true;
}

AlertController::AlertController(AlertConfig config) : config_(config) {}

void AlertController::ResetExposure() {
  for (uint32_t& v : exposure_ms_) v = 0;
}

bool AlertController::Feed(float temp_c, float rh_pct, uint32_t now_ms) {
  uint32_t dt_ms = 0;
  if (has_last_feed_ && now_ms >= last_feed_ms_) dt_ms = now_ms - last_feed_ms_;
  if (dt_ms > 3600000U) dt_ms = 3600000U;  // relógio pulou: teto de 1 h
  last_feed_ms_ = now_ms;
  has_last_feed_ = true;
  if (!sensor_fault_) {
    uint32_t& acc = exposure_ms_[static_cast<uint8_t>(level_)];
    const uint64_t next = static_cast<uint64_t>(acc) + dt_ms;
    acc = next > 0xFFFFFFFFULL ? 0xFFFFFFFFU : static_cast<uint32_t>(next);
  }

  bool changed = false;
  if (!IsPlausibleReading(temp_c, rh_pct)) {
    invalid_streak_++;
    if (invalid_streak_ >= config_.fault_after_invalid && !sensor_fault_) {
      sensor_fault_ = true;
      changed = true;
    }
    return changed;
  }
  invalid_streak_ = 0;
  if (sensor_fault_) {
    sensor_fault_ = false;
    changed = true;
  }
  temp_c_ = temp_c;
  rh_pct_ = rh_pct;
  heat_index_c_ = HeatIndexC(temp_c, rh_pct);
  const HeatLevel candidate = LevelFor(heat_index_c_, config_.heat);

  if (candidate == level_) {
    has_pending_ = false;
    return changed;
  }
  if (static_cast<uint8_t>(candidate) > static_cast<uint8_t>(level_)) {
    // Subida: perigo é imediato; níveis menores exigem persistência.
    if (static_cast<uint8_t>(candidate) >= static_cast<uint8_t>(HeatLevel::kPerigo)) {
      level_ = candidate;
      has_pending_ = false;
      return true;
    }
    if (!has_pending_ || pending_level_ != candidate) {
      pending_level_ = candidate;
      pending_since_ms_ = now_ms;
      has_pending_ = true;
      return changed;
    }
    if (now_ms - pending_since_ms_ >= config_.upgrade_persist_ms) {
      level_ = candidate;
      has_pending_ = false;
      return true;
    }
    return changed;
  }
  // Descida: só abaixo de (limiar do nível atual − histerese), persistindo.
  const float floor_c =
      LevelThresholdC(level_, config_.heat) - config_.heat.hysteresis_c;
  if (heat_index_c_ >= floor_c) {
    has_pending_ = false;
    return changed;
  }
  if (!has_pending_ || pending_level_ != candidate) {
    pending_level_ = candidate;
    pending_since_ms_ = now_ms;
    has_pending_ = true;
    return changed;
  }
  if (now_ms - pending_since_ms_ >= config_.downgrade_persist_ms) {
    level_ = candidate;
    has_pending_ = false;
    return true;
  }
  return changed;
}

uint16_t AlertController::Silence(uint16_t minutes, uint32_t now_ms) {
  const uint16_t cap = level_ == HeatLevel::kPerigoExtremo
                           ? config_.max_silence_extreme_min
                           : config_.max_silence_min;
  const uint16_t accepted = minutes > cap ? cap : minutes;
  if (accepted == 0) return 0;
  silence_until_ms_ = now_ms + static_cast<uint32_t>(accepted) * 60000U;
  has_silence_ = true;
  return accepted;
}

bool AlertController::buzzer_silenced(uint32_t now_ms) const {
  return has_silence_ && now_ms < silence_until_ms_;
}

bool AlertController::buzzer_active(uint32_t now_ms) const {
  if (buzzer_silenced(now_ms)) return false;
  if (sensor_fault_) return true;
  return static_cast<uint8_t>(level_) >=
         static_cast<uint8_t>(HeatLevel::kCautelaExtrema);
}

}  // namespace calorseguro
