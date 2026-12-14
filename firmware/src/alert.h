// calor-seguro — máquina de alerta (lógica pura, sem Arduino.h).
//
// Regras (espelhadas no simulador TypeScript):
// - Subida para Perigo/Perigo extremo: imediata (não espera).
// - Subida para Atenção/Cautela extrema: exige persistência de 2 min
//   (um pico de sensor não dispara alarme).
// - Descida: exige 5 min abaixo do limiar do nível atual menos a
//   histerese (1 °C) — o alerta não pisca na fronteira.
// - Sensor inválido 3 leituras seguidas = FALHA DE SENSOR (estado
//   próprio, nunca tratado como "seguro"). Leitura válida limpa.
// - Silenciar só cala o buzzer (LED continua), no máximo 30 min
//   (10 min em Perigo extremo); expira sozinho.
// - Exposição acumulada por nível (minutos) para o relatório do dia.
#pragma once

#include <cstdint>

#include "heat.h"

namespace calorseguro {

struct AlertConfig {
  HeatConfig heat;
  uint32_t upgrade_persist_ms = 120000;    // 2 min
  uint32_t downgrade_persist_ms = 300000;  // 5 min
  uint8_t fault_after_invalid = 3;
  uint16_t max_silence_min = 30;
  uint16_t max_silence_extreme_min = 10;
};

bool ValidateAlertConfig(const AlertConfig& c);

class AlertController {
 public:
  explicit AlertController(AlertConfig config = AlertConfig());

  // Alimenta uma leitura. Retorna true se nível ou falha mudou.
  bool Feed(float temp_c, float rh_pct, uint32_t now_ms);

  HeatLevel level() const { return level_; }
  bool sensor_fault() const { return sensor_fault_; }
  float heat_index_c() const { return heat_index_c_; }
  float temp_c() const { return temp_c_; }
  float rh_pct() const { return rh_pct_; }

  // Silencia o buzzer por até o teto do nível. Retorna minutos aceitos.
  uint16_t Silence(uint16_t minutes, uint32_t now_ms);
  bool buzzer_silenced(uint32_t now_ms) const;
  // Buzzer deve soar agora? (nível >= cautela ou falha, fora do silêncio)
  bool buzzer_active(uint32_t now_ms) const;

  uint32_t exposure_minutes(HeatLevel level) const {
    return exposure_ms_[static_cast<uint8_t>(level)] / 60000U;
  }
  uint32_t invalid_streak() const { return invalid_streak_; }
  void ResetExposure();

 private:
  AlertConfig config_;
  HeatLevel level_ = HeatLevel::kSeguro;
  bool sensor_fault_ = false;
  float heat_index_c_ = 0.0f;
  float temp_c_ = 0.0f;
  float rh_pct_ = 0.0f;
  uint32_t invalid_streak_ = 0;
  HeatLevel pending_level_ = HeatLevel::kSeguro;
  uint32_t pending_since_ms_ = 0;
  bool has_pending_ = false;
  uint32_t silence_until_ms_ = 0;
  bool has_silence_ = false;
  uint32_t last_feed_ms_ = 0;
  bool has_last_feed_ = false;
  uint32_t exposure_ms_[5] = {0, 0, 0, 0, 0};
};

}  // namespace calorseguro
