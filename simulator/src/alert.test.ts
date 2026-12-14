import { describe, expect, it } from "vitest";
import { AlertController, validateAlertConfig, DEFAULT_ALERT_CONFIG } from "./alert.js";

describe("máquina de alerta", () => {
  it("perigo sobe imediato e apita", () => {
    const a = new AlertController();
    expect(a.feed(40, 30, 0)).toBe(true);
    expect(a.level).toBe(3);
    expect(a.buzzerActive(0)).toBe(true);
  });
  it("atenção exige 2 min de persistência e não apita", () => {
    const a = new AlertController();
    a.feed(28, 60, 0);
    expect(a.level).toBe(0);
    a.feed(28, 60, 60_000);
    expect(a.level).toBe(0);
    expect(a.feed(28, 60, 120_000)).toBe(true);
    expect(a.level).toBe(1);
    expect(a.buzzerActive(120_000)).toBe(false);
  });
  it("pico curto de cautela não dispara", () => {
    const a = new AlertController();
    a.feed(32, 55, 0);
    a.feed(24, 50, 30_000);
    a.feed(24, 50, 300_000);
    expect(a.level).toBe(0);
  });
  it("descida exige 5 min abaixo da histerese", () => {
    const a = new AlertController();
    a.feed(40, 30, 0);
    a.feed(24, 50, 60_000);
    a.feed(24, 50, 60_000 + 299_000);
    expect(a.level).toBe(3);
    expect(a.feed(24, 50, 60_000 + 300_000)).toBe(true);
    expect(a.level).toBe(0);
  });
  it("fronteira não pisca (histerese de 1 °C)", () => {
    const a = new AlertController();
    a.feed(40, 30, 0);
    for (let t = 60_000; t <= 900_000; t += 60_000) a.feed(35, 45, t); // índice ~38,8
    expect(a.level).toBe(3);
  });
  it("3 leituras inválidas = falha de sensor, com buzzer", () => {
    const a = new AlertController();
    a.feed(-100, -1, 0);
    a.feed(-100, -1, 10_000);
    expect(a.sensorFault).toBe(false);
    expect(a.feed(-100, -1, 20_000)).toBe(true);
    expect(a.sensorFault).toBe(true);
    expect(a.buzzerActive(20_000)).toBe(true);
  });
  it("leitura válida limpa a falha", () => {
    const a = new AlertController();
    for (let i = 0; i < 3; i++) a.feed(-100, -1, i * 10_000);
    a.feed(25, 50, 40_000);
    expect(a.sensorFault).toBe(false);
    expect(a.invalidStreak).toBe(0);
  });
  it("silêncio tem teto de 30 min e expira sozinho", () => {
    const a = new AlertController();
    a.feed(40, 30, 0);
    expect(a.silence(90, 0)).toBe(30);
    expect(a.buzzerActive(60_000)).toBe(false);
    expect(a.buzzerActive(31 * 60_000)).toBe(true);
  });
  it("silêncio em perigo extremo tem teto de 10 min", () => {
    const a = new AlertController();
    a.feed(40, 60, 0);
    expect(a.level).toBe(4);
    expect(a.silence(30, 0)).toBe(10);
  });
  it("silêncio zero/negativo não silencia", () => {
    const a = new AlertController();
    a.feed(40, 30, 0);
    expect(a.silence(0, 0)).toBe(0);
    expect(a.buzzerActive(0)).toBe(true);
  });
  it("exposição acumula por nível e zera", () => {
    const a = new AlertController();
    a.feed(40, 30, 0);
    a.feed(40, 30, 10 * 60_000);
    a.feed(40, 30, 25 * 60_000);
    expect(a.exposureMinutes(3)).toBe(25);
    a.resetExposure();
    expect(a.exposureMinutes(3)).toBe(0);
  });
  it("relógio para trás não quebra nem acumula", () => {
    const a = new AlertController();
    a.feed(25, 50, 100_000);
    a.feed(25, 50, 50_000);
    expect(a.level).toBe(0);
    expect(a.exposureMinutes(0)).toBe(0);
  });
  it("config inválida é rejeitada", () => {
    expect(validateAlertConfig(DEFAULT_ALERT_CONFIG)).toBe(true);
    expect(validateAlertConfig({ ...DEFAULT_ALERT_CONFIG, faultAfterInvalid: 0 })).toBe(false);
    expect(validateAlertConfig({ ...DEFAULT_ALERT_CONFIG, maxSilenceMin: 999 })).toBe(false);
  });
});
