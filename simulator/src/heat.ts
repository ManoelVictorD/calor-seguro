// calor-seguro — matemática do calor (espelha firmware/src/heat.cpp).
//
// Índice de calor: regressão de Rothfusz (1990), a fórmula do National
// Weather Service (EUA) — https://www.wpc.ncep.noaa.gov/html/heatindex_equation.shtml
// Abaixo de 80 °F usa a fórmula simples do NWS; acima, o polinômio de
// Rothfusz com ajustes de umidade baixa (<13%) e alta (>85%).
// Faixas do NWS: 80/90/103/125 °F → 26,7/32,2/39,4/51,7 °C.
// Ponto de orvalho: Magnus (a=17,27; b=237,7 °C).
// Bulbo úmido: aproximação de Stull (2011).
// WBGT interno ESTIMADO = 0,7·bulbo úmido + 0,3·temperatura (globo ≈ ar).
// Não é IBUTG medido nem substitui medição ocupacional certificada.

export type HeatLevel = 0 | 1 | 2 | 3 | 4;

export const LEVEL_NAMES = [
  "seguro",
  "atencao",
  "cautela_extrema",
  "perigo",
  "perigo_extremo",
] as const;
export type LevelName = (typeof LEVEL_NAMES)[number];

export const LEVEL_LABELS: Record<LevelName, string> = {
  seguro: "Seguro",
  atencao: "Atenção",
  cautela_extrema: "Cautela extrema",
  perigo: "Perigo",
  perigo_extremo: "Perigo extremo",
};

export interface HeatConfig {
  atencaoC: number;
  cautelaExtremaC: number;
  perigoC: number;
  perigoExtremoC: number;
  hysteresisC: number;
}

export const DEFAULT_HEAT_CONFIG: HeatConfig = {
  atencaoC: 26.7,
  cautelaExtremaC: 32.2,
  perigoC: 39.4,
  perigoExtremoC: 51.7,
  hysteresisC: 1.0,
};

export function validateHeatConfig(c: HeatConfig): boolean {
  const values = [c.atencaoC, c.cautelaExtremaC, c.perigoC, c.perigoExtremoC, c.hysteresisC];
  if (!values.every(Number.isFinite)) return false;
  if (!(c.atencaoC > 0 && c.atencaoC < c.cautelaExtremaC &&
        c.cautelaExtremaC < c.perigoC && c.perigoC < c.perigoExtremoC &&
        c.perigoExtremoC < 80)) return false;
  return c.hysteresisC >= 0 && c.hysteresisC <= 5;
}

export function isPlausibleReading(tempC: number, rhPct: number): boolean {
  return Number.isFinite(tempC) && Number.isFinite(rhPct) &&
    tempC >= -10 && tempC <= 60 && rhPct >= 0 && rhPct <= 100;
}

export function heatIndexC(tempC: number, rhPct: number): number {
  const t = (tempC * 9) / 5 + 32;
  const r = rhPct;
  const simple = 0.5 * (t + 61 + (t - 68) * 1.2 + r * 0.094);
  let hiF = (simple + t) / 2;
  if (hiF >= 80) {
    hiF =
      -42.379 + 2.04901523 * t + 10.14333127 * r - 0.22475541 * t * r -
      0.00683783 * t * t - 0.05481717 * r * r + 0.00122874 * t * t * r +
      0.00085282 * t * r * r - 0.00000199 * t * t * r * r;
    if (r < 13 && t >= 80 && t <= 112) {
      hiF -= ((13 - r) / 4) * Math.sqrt((17 - Math.abs(t - 95)) / 17);
    } else if (r > 85 && t >= 80 && t <= 87) {
      hiF += ((r - 85) / 10) * ((87 - t) / 5);
    }
  }
  return ((hiF - 32) * 5) / 9;
}

export function dewPointC(tempC: number, rhPct: number): number {
  const a = 17.27;
  const b = 237.7;
  const rh = Math.min(100, Math.max(0.1, rhPct));
  const alpha = (a * tempC) / (b + tempC) + Math.log(rh / 100);
  return (b * alpha) / (a - alpha);
}

export function wetBulbC(tempC: number, rhPct: number): number {
  const t = tempC;
  const r = rhPct;
  return (
    t * Math.atan(0.151977 * Math.sqrt(r + 8.313659)) +
    Math.atan(t + r) -
    Math.atan(r - 1.676331) +
    0.00391838 * Math.pow(r, 1.5) * Math.atan(0.023101 * r) -
    4.686035
  );
}

export function absoluteHumidityGM3(tempC: number, rhPct: number): number {
  const es = 6.112 * Math.exp((17.67 * tempC) / (tempC + 243.5));
  const e = (rhPct / 100) * es;
  return (216.7 * e) / (273.15 + tempC);
}

export function wbgtIndoorEstimateC(tempC: number, rhPct: number): number {
  return 0.7 * wetBulbC(tempC, rhPct) + 0.3 * tempC;
}

export function levelFor(heatIndex: number, c: HeatConfig = DEFAULT_HEAT_CONFIG): HeatLevel {
  if (!Number.isFinite(heatIndex)) return 0;
  if (heatIndex >= c.perigoExtremoC) return 4;
  if (heatIndex >= c.perigoC) return 3;
  if (heatIndex >= c.cautelaExtremaC) return 2;
  if (heatIndex >= c.atencaoC) return 1;
  return 0;
}

export function levelThresholdC(level: HeatLevel, c: HeatConfig = DEFAULT_HEAT_CONFIG): number {
  switch (level) {
    case 1: return c.atencaoC;
    case 2: return c.cautelaExtremaC;
    case 3: return c.perigoC;
    case 4: return c.perigoExtremoC;
    default: return -10;
  }
}

export function hydrationIntervalMin(level: HeatLevel): number {
  return [60, 45, 30, 15, 10][level] ?? 60;
}

export function restMinutesPerHour(level: HeatLevel): number {
  return [0, 5, 15, 30, 45][level] ?? 0;
}

export const LEVEL_GUIDANCE: Record<LevelName, string> = {
  seguro: "Ambiente confortável. Mantenha água por perto e siga o ritmo normal.",
  atencao:
    "Calor perceptível: beba água a cada 45 min, prefira sombra e observe idosos, crianças e quem trabalha ao sol.",
  cautela_extrema:
    "Risco real de mal-estar: água a cada 30 min, pausa de 15 min por hora na sombra, reduza esforço físico.",
  perigo:
    "Perigo: interrompa esforço pesado, água a cada 15 min, pausa de 30 min por hora em local fresco. Tontura, náusea ou confusão = procure atendimento.",
  perigo_extremo:
    "Perigo extremo: pare a atividade, vá para local fresco/climatizado, hidrate-se. Sintomas de insolação são emergência — ligue 192 (SAMU).",
};
