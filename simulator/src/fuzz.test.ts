import { describe, expect, it } from "vitest";
import { AlertController } from "./alert.js";
import { heatIndexC, isPlausibleReading, levelFor } from "./heat.js";
import { parseCommand, parseTelemetry } from "./telemetry.js";

// Fuzz determinístico (LCG com semente fixa): entradas hostis nunca
// quebram o controlador nem produzem nível fora de 0..4.
function lcg(seed: number) {
  let state = seed >>> 0;
  return () => {
    state = (state * 1664525 + 1013904223) >>> 0;
    return state / 0xffffffff;
  };
}

describe("fuzz determinístico", () => {
  it("leituras aleatórias extremas não quebram o alerta", () => {
    const rand = lcg(42);
    const a = new AlertController();
    for (let i = 0; i < 5000; i++) {
      const tempC = rand() * 200 - 80;
      const rhPct = rand() * 240 - 70;
      a.feed(tempC, rhPct, i * 10_000);
      expect(a.level).toBeGreaterThanOrEqual(0);
      expect(a.level).toBeLessThanOrEqual(4);
      if (isPlausibleReading(tempC, rhPct)) {
        expect(Number.isFinite(heatIndexC(tempC, rhPct))).toBe(true);
      }
    }
  });
  it("nível é monotônico no índice", () => {
    let prev = 0;
    for (let hi = -10; hi <= 70; hi += 0.5) {
      const level = levelFor(hi);
      expect(level).toBeGreaterThanOrEqual(prev);
      prev = level;
    }
  });
  it("parsers nunca lançam com lixo", () => {
    const rand = lcg(7);
    const junk: unknown[] = [null, undefined, 0, "x", [], {}, { action: 1 }, { tempC: {} }];
    for (let i = 0; i < 500; i++) {
      junk.push({ action: ["silenciar", "testar", "desligar"][i % 3], minutes: rand() * 500 - 50 });
      junk.push({ deviceId: i, tempC: rand() * 100, rhPct: rand() * 100 });
    }
    for (const j of junk) {
      expect(() => parseCommand(j)).not.toThrow();
      expect(() => parseTelemetry(j)).not.toThrow();
    }
  });
});
