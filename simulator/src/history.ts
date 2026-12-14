// calor-seguro — histórico do dia (espelha firmware/src/history.cpp,
// aqui com amostras por minuto para o simulador/painel).
export interface Sample {
  minute: number; // minuto do dia 0..1439 ou minuto da simulação
  tempC: number;
  rhPct: number;
  heatIndexC: number;
}

export class HeatHistory {
  private samples: Sample[] = [];

  constructor(private readonly capacity = 1440) {}

  push(sample: Sample): void {
    if (![sample.tempC, sample.rhPct, sample.heatIndexC].every(Number.isFinite)) return;
    this.samples.push(sample);
    if (this.samples.length > this.capacity) this.samples.shift();
  }

  get size(): number {
    return this.samples.length;
  }

  all(): readonly Sample[] {
    return this.samples;
  }

  maxHeatIndex(): number {
    return this.samples.reduce((m, s) => Math.max(m, s.heatIndexC), 0);
  }

  minHeatIndex(): number {
    return this.samples.length
      ? this.samples.reduce((m, s) => Math.min(m, s.heatIndexC), Infinity)
      : 0;
  }

  meanHeatIndex(): number {
    if (!this.samples.length) return 0;
    return this.samples.reduce((a, s) => a + s.heatIndexC, 0) / this.samples.length;
  }

  minutesAtOrAbove(thresholdC: number): number {
    return this.samples.filter((s) => s.heatIndexC >= thresholdC).length;
  }

  /** Tendência do índice de calor em °C/hora (regressão linear). */
  trendPerHour(): number {
    const n = this.samples.length;
    if (n < 2) return 0;
    let sx = 0, sy = 0, sxx = 0, sxy = 0;
    this.samples.forEach((s, i) => {
      const x = i / 60;
      sx += x; sy += s.heatIndexC; sxx += x * x; sxy += x * s.heatIndexC;
    });
    const denom = n * sxx - sx * sx;
    return denom === 0 ? 0 : (n * sxy - sx * sy) / denom;
  }

  peakMinute(): number {
    let best = -Infinity;
    let minute = 0;
    for (const s of this.samples) {
      if (s.heatIndexC > best) { best = s.heatIndexC; minute = s.minute; }
    }
    return minute;
  }

  clear(): void {
    this.samples = [];
  }
}
