import { describe, expect, it } from "vitest";
import {
  absoluteHumidityGM3, dewPointC, heatIndexC, hydrationIntervalMin,
  isPlausibleReading, levelFor, levelThresholdC, restMinutesPerHour,
  validateHeatConfig, wbgtIndoorEstimateC, wetBulbC, DEFAULT_HEAT_CONFIG,
} from "./heat.js";

describe("índice de calor (Rothfusz/NWS)", () => {
  it("90 °F/70% ≈ 41,0 °C (tabela NWS)", () => {
    expect(heatIndexC(32.2, 70)).toBeCloseTo(41.0, 0);
  });
  it("MG 40 °C/30% ≈ 43,1 °C (perigo)", () => {
    expect(heatIndexC(40, 30)).toBeCloseTo(43.1, 0);
    expect(levelFor(heatIndexC(40, 30))).toBe(3);
  });
  it("umidade pesa mais que temperatura sozinha", () => {
    expect(heatIndexC(35, 80)).toBeGreaterThan(heatIndexC(35, 40) + 8);
  });
  it("abaixo de 80 °F usa fórmula simples", () => {
    expect(heatIndexC(25, 50)).toBeCloseTo(24.9, 0);
    expect(heatIndexC(20, 50)).toBeLessThan(20.5);
  });
  it("40 °C/60% é perigo extremo", () => {
    expect(levelFor(heatIndexC(40, 60))).toBe(4);
  });
  it("ajuste de umidade baixa reduz o índice", () => {
    expect(heatIndexC(38, 10)).toBeLessThan(heatIndexC(38, 30));
  });
  it("monotônico em temperatura e umidade", () => {
    for (let t = 26; t < 42; t += 2) {
      expect(heatIndexC(t + 2, 50)).toBeGreaterThan(heatIndexC(t, 50));
      expect(heatIndexC(t, 70)).toBeGreaterThan(heatIndexC(t, 40));
    }
  });
});

describe("grandezas derivadas", () => {
  it("ponto de orvalho Magnus", () => {
    expect(dewPointC(30, 50)).toBeCloseTo(18.4, 0);
    expect(dewPointC(30, 100)).toBeCloseTo(30, 0);
  });
  it("bulbo úmido Stull abaixo do ar seco", () => {
    expect(wetBulbC(30, 50)).toBeCloseTo(22.3, 0);
    expect(wetBulbC(40, 30)).toBeCloseTo(25.9, 0);
  });
  it("umidade absoluta", () => {
    expect(absoluteHumidityGM3(30, 50)).toBeCloseTo(15.2, 0);
    expect(absoluteHumidityGM3(30, 100)).toBeGreaterThan(absoluteHumidityGM3(30, 50));
  });
  it("WBGT estimado entre bulbo úmido e temperatura", () => {
    const w = wbgtIndoorEstimateC(40, 30);
    expect(w).toBeGreaterThan(wetBulbC(40, 30));
    expect(w).toBeLessThan(40);
    expect(w).toBeCloseTo(30.1, 0);
  });
});

describe("níveis e orientação", () => {
  it("fronteiras NWS", () => {
    expect(levelFor(26.6)).toBe(0);
    expect(levelFor(26.7)).toBe(1);
    expect(levelFor(32.2)).toBe(2);
    expect(levelFor(39.4)).toBe(3);
    expect(levelFor(51.7)).toBe(4);
  });
  it("NaN não vira nível alto (falha é outra camada)", () => {
    expect(levelFor(Number.NaN)).toBe(0);
  });
  it("limiares por nível", () => {
    expect(levelThresholdC(3)).toBe(39.4);
    expect(levelThresholdC(1)).toBe(26.7);
  });
  it("hidratação encurta e pausa cresce com o nível", () => {
    expect(hydrationIntervalMin(0)).toBe(60);
    expect(hydrationIntervalMin(4)).toBe(10);
    expect(restMinutesPerHour(0)).toBe(0);
    expect(restMinutesPerHour(4)).toBe(45);
  });
  it("config padrão válida; desordenada/NaN inválida", () => {
    expect(validateHeatConfig(DEFAULT_HEAT_CONFIG)).toBe(true);
    expect(validateHeatConfig({ ...DEFAULT_HEAT_CONFIG, perigoC: 30 })).toBe(false);
    expect(validateHeatConfig({ ...DEFAULT_HEAT_CONFIG, atencaoC: Number.NaN })).toBe(false);
  });
  it("leitura plausível tem faixa fechada", () => {
    expect(isPlausibleReading(40, 30)).toBe(true);
    expect(isPlausibleReading(61, 50)).toBe(false);
    expect(isPlausibleReading(30, 101)).toBe(false);
    expect(isPlausibleReading(Number.NaN, 50)).toBe(false);
    expect(isPlausibleReading(Infinity, 50)).toBe(false);
  });
});
