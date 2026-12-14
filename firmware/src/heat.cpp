// calor-seguro — matemática do calor (implementação). Ver heat.h.
#include "heat.h"

#include <cmath>

namespace calorseguro {

bool ValidateHeatConfig(const HeatConfig& c) {
  if (!std::isfinite(c.atencao_c) || !std::isfinite(c.cautela_extrema_c) ||
      !std::isfinite(c.perigo_c) || !std::isfinite(c.perigo_extremo_c) ||
      !std::isfinite(c.hysteresis_c)) {
    return false;
  }
  if (!(c.atencao_c > 0.0f && c.atencao_c < c.cautela_extrema_c &&
        c.cautela_extrema_c < c.perigo_c && c.perigo_c < c.perigo_extremo_c &&
        c.perigo_extremo_c < 80.0f)) {
    return false;
  }
  return c.hysteresis_c >= 0.0f && c.hysteresis_c <= 5.0f;
}

bool IsPlausibleReading(float temp_c, float rh_pct) {
  return std::isfinite(temp_c) && std::isfinite(rh_pct) && temp_c >= -10.0f &&
         temp_c <= 60.0f && rh_pct >= 0.0f && rh_pct <= 100.0f;
}

float HeatIndexC(float temp_c, float rh_pct) {
  const double t = temp_c * 9.0 / 5.0 + 32.0;  // °F
  const double r = rh_pct;
  // Fórmula simples do NWS; se a média com T ficar abaixo de 80 °F, é ela.
  const double simple = 0.5 * (t + 61.0 + (t - 68.0) * 1.2 + r * 0.094);
  double hi_f = (simple + t) / 2.0;
  if (hi_f >= 80.0) {
    // Regressão de Rothfusz (1990).
    hi_f = -42.379 + 2.04901523 * t + 10.14333127 * r - 0.22475541 * t * r -
           0.00683783 * t * t - 0.05481717 * r * r + 0.00122874 * t * t * r +
           0.00085282 * t * r * r - 0.00000199 * t * t * r * r;
    if (r < 13.0 && t >= 80.0 && t <= 112.0) {
      hi_f -= ((13.0 - r) / 4.0) * std::sqrt((17.0 - std::fabs(t - 95.0)) / 17.0);
    } else if (r > 85.0 && t >= 80.0 && t <= 87.0) {
      hi_f += ((r - 85.0) / 10.0) * ((87.0 - t) / 5.0);
    }
  }
  return static_cast<float>((hi_f - 32.0) * 5.0 / 9.0);
}

float DewPointC(float temp_c, float rh_pct) {
  const double a = 17.27;
  const double b = 237.7;
  const double rh = rh_pct < 0.1 ? 0.1 : (rh_pct > 100.0 ? 100.0 : rh_pct);
  const double alpha = (a * temp_c) / (b + temp_c) + std::log(rh / 100.0);
  return static_cast<float>((b * alpha) / (a - alpha));
}

float WetBulbC(float temp_c, float rh_pct) {
  // Stull (2011): Tw em °C, RH em %.
  const double t = temp_c;
  const double r = rh_pct;
  const double tw = t * std::atan(0.151977 * std::sqrt(r + 8.313659)) +
                    std::atan(t + r) - std::atan(r - 1.676331) +
                    0.00391838 * std::pow(r, 1.5) * std::atan(0.023101 * r) - 4.686035;
  return static_cast<float>(tw);
}

float AbsoluteHumidityGM3(float temp_c, float rh_pct) {
  const double es = 6.112 * std::exp((17.67 * temp_c) / (temp_c + 243.5));  // hPa
  const double e = (rh_pct / 100.0) * es;
  return static_cast<float>(216.7 * e / (273.15 + temp_c));
}

float WbgtIndoorEstimateC(float temp_c, float rh_pct) {
  return 0.7f * WetBulbC(temp_c, rh_pct) + 0.3f * temp_c;
}

HeatLevel LevelFor(float heat_index_c, const HeatConfig& c) {
  if (!std::isfinite(heat_index_c)) return HeatLevel::kSeguro;
  if (heat_index_c >= c.perigo_extremo_c) return HeatLevel::kPerigoExtremo;
  if (heat_index_c >= c.perigo_c) return HeatLevel::kPerigo;
  if (heat_index_c >= c.cautela_extrema_c) return HeatLevel::kCautelaExtrema;
  if (heat_index_c >= c.atencao_c) return HeatLevel::kAtencao;
  return HeatLevel::kSeguro;
}

float LevelThresholdC(HeatLevel level, const HeatConfig& c) {
  switch (level) {
    case HeatLevel::kAtencao: return c.atencao_c;
    case HeatLevel::kCautelaExtrema: return c.cautela_extrema_c;
    case HeatLevel::kPerigo: return c.perigo_c;
    case HeatLevel::kPerigoExtremo: return c.perigo_extremo_c;
    default: return -10.0f;
  }
}

uint16_t HydrationIntervalMin(HeatLevel level) {
  switch (level) {
    case HeatLevel::kAtencao: return 45;
    case HeatLevel::kCautelaExtrema: return 30;
    case HeatLevel::kPerigo: return 15;
    case HeatLevel::kPerigoExtremo: return 10;
    default: return 60;
  }
}

uint16_t RestMinutesPerHour(HeatLevel level) {
  switch (level) {
    case HeatLevel::kAtencao: return 5;
    case HeatLevel::kCautelaExtrema: return 15;
    case HeatLevel::kPerigo: return 30;
    case HeatLevel::kPerigoExtremo: return 45;
    default: return 0;
  }
}

}  // namespace calorseguro
