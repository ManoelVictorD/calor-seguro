// calor-seguro — máquina de alerta (espelha firmware/src/alert.cpp).
// Perigo sobe imediato; atenção/cautela exigem 2 min de persistência;
// descida exige 5 min abaixo de (limiar − histerese); 3 leituras
// inválidas seguidas = falha de sensor; silêncio só do buzzer, com teto.
import {
  DEFAULT_HEAT_CONFIG,
  heatIndexC,
  isPlausibleReading,
  levelFor,
  levelThresholdC,
  validateHeatConfig,
  type HeatConfig,
  type HeatLevel,
} from "./heat.js";

export interface AlertConfig {
  heat: HeatConfig;
  upgradePersistMs: number;
  downgradePersistMs: number;
  faultAfterInvalid: number;
  maxSilenceMin: number;
  maxSilenceExtremeMin: number;
}

export const DEFAULT_ALERT_CONFIG: AlertConfig = {
  heat: DEFAULT_HEAT_CONFIG,
  upgradePersistMs: 120_000,
  downgradePersistMs: 300_000,
  faultAfterInvalid: 3,
  maxSilenceMin: 30,
  maxSilenceExtremeMin: 10,
};

export function validateAlertConfig(c: AlertConfig): boolean {
  if (!validateHeatConfig(c.heat)) return false;
  if (!(c.upgradePersistMs >= 0 && c.upgradePersistMs <= 3_600_000)) return false;
  if (!(c.downgradePersistMs >= 0 && c.downgradePersistMs <= 3_600_000)) return false;
  if (!(c.faultAfterInvalid >= 1 && c.faultAfterInvalid <= 20)) return false;
  if (!(c.maxSilenceMin >= 1 && c.maxSilenceMin <= 120)) return false;
  return c.maxSilenceExtremeMin <= c.maxSilenceMin;
}

export class AlertController {
  level: HeatLevel = 0;
  sensorFault = false;
  heatIndex = 0;
  tempC = 0;
  rhPct = 0;
  invalidStreak = 0;
  private pendingLevel: HeatLevel = 0;
  private pendingSinceMs = 0;
  private hasPending = false;
  private silenceUntilMs: number | null = null;
  private lastFeedMs: number | null = null;
  private exposureMs = [0, 0, 0, 0, 0];

  constructor(private readonly config: AlertConfig = DEFAULT_ALERT_CONFIG) {}

  feed(tempC: number, rhPct: number, nowMs: number): boolean {
    let dtMs = 0;
    if (this.lastFeedMs !== null && nowMs >= this.lastFeedMs) {
      dtMs = Math.min(nowMs - this.lastFeedMs, 3_600_000);
    }
    this.lastFeedMs = nowMs;
    if (!this.sensorFault) {
      this.exposureMs[this.level] = (this.exposureMs[this.level] ?? 0) + dtMs;
    }

    let changed = false;
    if (!isPlausibleReading(tempC, rhPct)) {
      this.invalidStreak++;
      if (this.invalidStreak >= this.config.faultAfterInvalid && !this.sensorFault) {
        this.sensorFault = true;
        changed = true;
      }
      return changed;
    }
    this.invalidStreak = 0;
    if (this.sensorFault) {
      this.sensorFault = false;
      changed = true;
    }
    this.tempC = tempC;
    this.rhPct = rhPct;
    this.heatIndex = heatIndexC(tempC, rhPct);
    const candidate = levelFor(this.heatIndex, this.config.heat);

    if (candidate === this.level) {
      this.hasPending = false;
      return changed;
    }
    if (candidate > this.level) {
      if (candidate >= 3) {
        this.level = candidate;
        this.hasPending = false;
        return true;
      }
      if (!this.hasPending || this.pendingLevel !== candidate) {
        this.pendingLevel = candidate;
        this.pendingSinceMs = nowMs;
        this.hasPending = true;
        return changed;
      }
      if (nowMs - this.pendingSinceMs >= this.config.upgradePersistMs) {
        this.level = candidate;
        this.hasPending = false;
        return true;
      }
      return changed;
    }
    const floorC = levelThresholdC(this.level, this.config.heat) - this.config.heat.hysteresisC;
    if (this.heatIndex >= floorC) {
      this.hasPending = false;
      return changed;
    }
    if (!this.hasPending || this.pendingLevel !== candidate) {
      this.pendingLevel = candidate;
      this.pendingSinceMs = nowMs;
      this.hasPending = true;
      return changed;
    }
    if (nowMs - this.pendingSinceMs >= this.config.downgradePersistMs) {
      this.level = candidate;
      this.hasPending = false;
      return true;
    }
    return changed;
  }

  silence(minutes: number, nowMs: number): number {
    const cap = this.level === 4 ? this.config.maxSilenceExtremeMin : this.config.maxSilenceMin;
    const accepted = Math.max(0, Math.min(Math.floor(minutes), cap));
    if (accepted === 0) return 0;
    this.silenceUntilMs = nowMs + accepted * 60_000;
    return accepted;
  }

  buzzerSilenced(nowMs: number): boolean {
    return this.silenceUntilMs !== null && nowMs < this.silenceUntilMs;
  }

  buzzerActive(nowMs: number): boolean {
    if (this.buzzerSilenced(nowMs)) return false;
    return this.sensorFault || this.level >= 2;
  }

  exposureMinutes(level: HeatLevel): number {
    return Math.floor((this.exposureMs[level] ?? 0) / 60_000);
  }

  resetExposure(): void {
    this.exposureMs = [0, 0, 0, 0, 0];
  }
}
