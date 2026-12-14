import { describe, expect, it } from "vitest";
import { SCENARIOS, runScenario, scenarioById } from "./engine.js";

describe("cenários sem hardware", () => {
  it("há 6 cenários com ids únicos", () => {
    expect(SCENARIOS).toHaveLength(6);
    expect(new Set(SCENARIOS.map((s) => s.id)).size).toBe(6);
  });
  it("dia MG 40 °C chega a perigo com horas acima de cautela", () => {
    const r = runScenario(scenarioById("dia-mg-40")!);
    expect(r.peakLevel).toBe("perigo");
    expect(r.peakHeatIndexC).toBeGreaterThan(42);
    expect(r.minutesAtOrAbove.cautela_extrema).toBeGreaterThan(120);
    expect(r.alerts.length).toBeGreaterThan(0);
    expect(r.sensorFault).toBe(false);
  });
  it("galpão úmido: sensação muito acima do termômetro", () => {
    const r = runScenario(scenarioById("galpao-umido")!);
    expect(r.peakHeatIndexC).toBeGreaterThan(43);
    expect(r.maxWbgtEstimateC).toBeGreaterThan(28);
  });
  it("climatizado nunca alerta", () => {
    const r = runScenario(scenarioById("climatizado")!);
    expect(r.peakLevel).toBe("seguro");
    expect(r.alerts).toHaveLength(0);
    expect(r.minutesAtOrAbove.atencao).toBe(0);
  });
  it("falha de sensor é declarada, não vira segurança", () => {
    const r = runScenario(scenarioById("falha-sensor")!);
    expect(r.sensorFault).toBe(true);
  });
  it("quarto de idoso acumula exposição em atenção/cautela", () => {
    const r = runScenario(scenarioById("quarto-ididoso")!);
    expect(r.exposureMinutes.atencao + r.exposureMinutes.cautela_extrema).toBeGreaterThan(300);
  });
  it("obra chega a perigo", () => {
    const r = runScenario(scenarioById("obra-sol")!);
    expect(["perigo", "perigo_extremo"]).toContain(r.peakLevel);
  });
  it("id desconhecido devolve undefined", () => {
    expect(scenarioById("nada")).toBeUndefined();
  });
});
