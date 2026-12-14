import { describe, expect, it } from "vitest";
import { HeatHistory } from "./history.js";

const s = (minute: number, hi: number) => ({ minute, tempC: 30, rhPct: 50, heatIndexC: hi });

describe("histórico", () => {
  it("vazio devolve zeros", () => {
    const h = new HeatHistory();
    expect(h.size).toBe(0);
    expect(h.maxHeatIndex()).toBe(0);
    expect(h.trendPerHour()).toBe(0);
  });
  it("máx/mín/média/minutos acima", () => {
    const h = new HeatHistory();
    h.push(s(0, 30)); h.push(s(1, 40)); h.push(s(2, 39.4)); h.push(s(3, 20));
    expect(h.maxHeatIndex()).toBe(40);
    expect(h.minHeatIndex()).toBe(20);
    expect(h.meanHeatIndex()).toBeCloseTo(32.35, 2);
    expect(h.minutesAtOrAbove(39.4)).toBe(2);
    expect(h.peakMinute()).toBe(1);
  });
  it("capacidade descarta a mais antiga", () => {
    const h = new HeatHistory(3);
    for (let i = 0; i < 5; i++) h.push(s(i, 30 + i));
    expect(h.size).toBe(3);
    expect(h.all()[0]?.minute).toBe(2);
  });
  it("tendência linear em °C/hora", () => {
    const h = new HeatHistory();
    for (let i = 0; i <= 60; i++) h.push(s(i, 30 + i * 0.1));
    expect(h.trendPerHour()).toBeCloseTo(6, 1);
  });
  it("amostra não finita é ignorada; clear zera", () => {
    const h = new HeatHistory();
    h.push(s(0, Number.NaN));
    expect(h.size).toBe(0);
    h.push(s(1, 30));
    h.clear();
    expect(h.size).toBe(0);
  });
});
