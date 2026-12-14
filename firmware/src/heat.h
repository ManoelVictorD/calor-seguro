// calor-seguro — matemática do calor (lógica pura, sem Arduino.h).
//
// Índice de calor: regressão de Rothfusz (1990), a fórmula do National
// Weather Service (EUA) — https://www.wpc.ncep.noaa.gov/html/heatindex_equation.shtml
// Abaixo de 80 °F usa a fórmula simples do NWS; acima, o polinômio de
// Rothfusz com os ajustes de umidade baixa (<13%) e alta (>85%).
// Faixas de risco do NWS (80/90/103/125 °F → 26,7/32,2/39,4/51,7 °C).
//
// Ponto de orvalho: Magnus (a=17,27; b=237,7 °C).
// Bulbo úmido: aproximação de Stull (2011), J. Appl. Meteorol. Climatol.
// "WBGT interno estimado" = 0,7·bulbo úmido + 0,3·temperatura (globo ≈
// ar, sem sol direto). É ESTIMATIVA indicativa — NÃO é IBUTG medido com
// globo/carga solar e NÃO substitui medição ocupacional certificada
// (NR-15 Anexo 3 / NHO-06) nem avaliação médica.
#pragma once

#include <cstdint>

namespace calorseguro {

enum class HeatLevel : uint8_t {
  kSeguro = 0,
  kAtencao = 1,
  kCautelaExtrema = 2,
  kPerigo = 3,
  kPerigoExtremo = 4,
};

struct HeatConfig {
  float atencao_c = 26.7f;         // 80 °F
  float cautela_extrema_c = 32.2f; // 90 °F
  float perigo_c = 39.4f;          // 103 °F
  float perigo_extremo_c = 51.7f;  // 125 °F
  float hysteresis_c = 1.0f;
};

bool ValidateHeatConfig(const HeatConfig& c);

// Leitura plausível de sensor interno: -10..60 °C, 0..100 %UR, finitos.
// Fora disso é falha de sensor (nunca "calor" nem "seguro").
bool IsPlausibleReading(float temp_c, float rh_pct);

float HeatIndexC(float temp_c, float rh_pct);
float DewPointC(float temp_c, float rh_pct);
float WetBulbC(float temp_c, float rh_pct);
float AbsoluteHumidityGM3(float temp_c, float rh_pct);
float WbgtIndoorEstimateC(float temp_c, float rh_pct);

HeatLevel LevelFor(float heat_index_c, const HeatConfig& c = HeatConfig());
float LevelThresholdC(HeatLevel level, const HeatConfig& c = HeatConfig());
// Intervalo sugerido de hidratação (min) por nível — orientação geral,
// não prescrição médica.
uint16_t HydrationIntervalMin(HeatLevel level);
// Minutos de pausa sugeridos a cada hora de exposição (orientação geral).
uint16_t RestMinutesPerHour(HeatLevel level);

}  // namespace calorseguro
