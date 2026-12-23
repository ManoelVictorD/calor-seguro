// Bancada HIL de 2026-12-23: sensor virtual alimenta o controlador
// que espelha firmware/src/alert.cpp, com traço temporal completo,
// injeção de falha de sensor, teto de silêncio, histerese de descida
// e paridade de constantes com o firmware. O Unity nativo e o build
// ESP32 rodam no CI; esta bancada fecha o comportamento ponta a
// ponta do laço sensor, decisão, buzzer e telemetria.
import { readFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { describe, expect, it } from "vitest";
import { AlertController, DEFAULT_ALERT_CONFIG } from "./alert.js";
import { heatIndexC, LEVEL_NAMES, wbgtIndoorEstimateC } from "./heat.js";
import { parseCommand, parseTelemetry } from "./telemetry.js";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "../..");

describe("bancada HIL com sensor virtual", () => {
  it("traço completo: subida com persistência, perigo imediato e descida", () => {
    const controlador = new AlertController();
    let agora = 0;
    const alimentar = (tempC: number, rhPct: number, minutos: number) => {
      agora += minutos * 60_000;
      return controlador.feed(tempC, rhPct, agora);
    };
    alimentar(24, 50, 0);
    expect(controlador.level).toBe(0);
    // Atenção exige persistência de 2 minutos.
    alimentar(30, 70, 1);
    expect(controlador.level).toBe(0);
    alimentar(30, 70, 2);
    expect(controlador.level).toBeGreaterThanOrEqual(1);
    // Perigo sobe imediato, sem esperar persistência.
    alimentar(42, 80, 1);
    expect(controlador.level).toBeGreaterThanOrEqual(3);
    expect(controlador.buzzerActive(agora)).toBe(true);
    // Silêncio tem teto e nunca desliga o alerta, só o buzzer.
    const aceito = controlador.silence(999, agora);
    expect(aceito).toBeLessThanOrEqual(DEFAULT_ALERT_CONFIG.maxSilenceMin);
    expect(controlador.buzzerActive(agora)).toBe(false);
    expect(controlador.level).toBeGreaterThanOrEqual(3);
    // Descida exige 5 minutos abaixo do limiar com histerese.
    alimentar(22, 40, 31);
    expect(controlador.level).toBeGreaterThanOrEqual(3);
    alimentar(22, 40, 5);
    expect(controlador.level).toBe(0);
  });

  it("falha de sensor entra na terceira leitura inválida e recupera", () => {
    const controlador = new AlertController();
    controlador.feed(25, 50, 0);
    controlador.feed(Number.NaN, 50, 60_000);
    controlador.feed(999, 50, 120_000);
    expect(controlador.sensorFault).toBe(false);
    controlador.feed(25, 500, 180_000);
    expect(controlador.sensorFault).toBe(true);
    expect(controlador.buzzerActive(180_000)).toBe(true);
    controlador.feed(25, 50, 240_000);
    expect(controlador.sensorFault).toBe(false);
  });

  it("telemetria do laço valida e comando nunca desliga o alerta", () => {
    const controlador = new AlertController();
    // Leitura extrema mas dentro da faixa de telemetria valida.
    controlador.feed(36, 60, 0);
    controlador.feed(36, 60, 60_000);
    controlador.feed(36, 60, 120_000);
    const telemetria = parseTelemetry({
      deviceId: "calor-seguro-01",
      tempC: controlador.tempC,
      rhPct: controlador.rhPct,
      heatIndexC: heatIndexC(controlador.tempC, controlador.rhPct),
      level: LEVEL_NAMES[controlador.level],
      sensorFault: controlador.sensorFault,
      wbgtEstimateC: wbgtIndoorEstimateC(controlador.tempC, controlador.rhPct),
      ts: 1_767_000_000,
    });
    expect(telemetria?.level).toBe(LEVEL_NAMES[controlador.level]);
    expect(parseCommand({ action: "desligar" })).toBeNull();
    expect(parseCommand({ action: "silenciar", minutes: 999 })).toBeNull();
    expect(parseCommand({ action: "testar" })).toEqual({ action: "testar" });
  });

  it("paridade de constantes com o firmware e Unity no CI", () => {
    const firmware = readFileSync(join(ROOT, "firmware/src/alert.h"), "utf8");
    expect(firmware).toContain(
      `upgrade_persist_ms = ${DEFAULT_ALERT_CONFIG.upgradePersistMs}`,
    );
    expect(firmware).toContain(
      `downgrade_persist_ms = ${DEFAULT_ALERT_CONFIG.downgradePersistMs}`,
    );
    expect(firmware).toContain(
      `fault_after_invalid = ${DEFAULT_ALERT_CONFIG.faultAfterInvalid}`,
    );
    expect(firmware).toContain(
      `max_silence_min = ${DEFAULT_ALERT_CONFIG.maxSilenceMin}`,
    );
    expect(firmware).toContain(
      `max_silence_extreme_min = ${DEFAULT_ALERT_CONFIG.maxSilenceExtremeMin}`,
    );
    const ci = readFileSync(join(ROOT, ".github/workflows/ci.yml"), "utf8");
    expect(ci).toContain("pio test -e native");
  });
});
