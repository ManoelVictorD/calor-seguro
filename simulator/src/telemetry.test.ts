import { describe, expect, it } from "vitest";
import { isLocalWebhookUrl, parseCommand, parseTelemetry } from "./telemetry.js";

const valid = {
  deviceId: "galpao-1", tempC: 40, rhPct: 30, heatIndexC: 43.1,
  level: "perigo", sensorFault: false, wbgtEstimateC: 30.1, ts: 123456,
};

describe("telemetria estrita", () => {
  it("aceita payload válido", () => {
    expect(parseTelemetry(valid)?.level).toBe("perigo");
  });
  it("rejeita chave extra e chave faltante", () => {
    expect(parseTelemetry({ ...valid, extra: 1 })).toBeNull();
    const { ts: _ts, ...semTs } = valid;
    expect(parseTelemetry(semTs)).toBeNull();
  });
  it("rejeita tipos errados e faixas absurdas", () => {
    expect(parseTelemetry({ ...valid, tempC: "40" })).toBeNull();
    expect(parseTelemetry({ ...valid, tempC: 200 })).toBeNull();
    expect(parseTelemetry({ ...valid, rhPct: 101 })).toBeNull();
    expect(parseTelemetry({ ...valid, heatIndexC: Number.NaN })).toBeNull();
    expect(parseTelemetry({ ...valid, ts: -1 })).toBeNull();
    expect(parseTelemetry({ ...valid, ts: 1.5 })).toBeNull();
  });
  it("rejeita nível e deviceId fora do padrão", () => {
    expect(parseTelemetry({ ...valid, level: "critico" })).toBeNull();
    expect(parseTelemetry({ ...valid, deviceId: "Galpão 1!" })).toBeNull();
    expect(parseTelemetry(null)).toBeNull();
    expect(parseTelemetry([valid])).toBeNull();
  });
});

describe("comandos MQTT", () => {
  it("silenciar e testar válidos", () => {
    expect(parseCommand({ action: "silenciar", minutes: 15 })).toEqual({ action: "silenciar", minutes: 15 });
    expect(parseCommand({ action: "testar" })).toEqual({ action: "testar" });
  });
  it("nenhum comando desliga o alerta", () => {
    expect(parseCommand({ action: "desligar" })).toBeNull();
    expect(parseCommand({ action: "silenciar", minutes: 9999 })).toBeNull();
    expect(parseCommand({ action: "silenciar", minutes: 0 })).toBeNull();
    expect(parseCommand({ action: "silenciar" })).toBeNull();
    expect(parseCommand({ action: "testar", minutes: 5 })).toBeNull();
  });
});

describe("webhook só local (anti-SSRF)", () => {
  it("aceita rede local", () => {
    expect(isLocalWebhookUrl("http://192.168.0.10/hook")).toBe(true);
    expect(isLocalWebhookUrl("http://10.0.0.5/hook")).toBe(true);
    expect(isLocalWebhookUrl("http://172.16.0.5/hook")).toBe(true);
    expect(isLocalWebhookUrl("http://localhost:8123/hook")).toBe(true);
  });
  it("recusa público, 172 fora da faixa e esquema estranho", () => {
    expect(isLocalWebhookUrl("https://example.com/hook")).toBe(false);
    expect(isLocalWebhookUrl("http://172.32.0.5/hook")).toBe(false);
    expect(isLocalWebhookUrl("file:///etc/passwd")).toBe(false);
    expect(isLocalWebhookUrl("não é url")).toBe(false);
  });
  it("aceita 172.31, 127 e *.local; recusa 172.2/172.200 públicos", () => {
    expect(isLocalWebhookUrl("http://172.31.0.5/hook")).toBe(true);
    expect(isLocalWebhookUrl("http://127.0.0.1:8123/hook")).toBe(true);
    expect(isLocalWebhookUrl("http://casa.local/hook")).toBe(true);
    expect(isLocalWebhookUrl("http://172.2.0.1/hook")).toBe(false);
    expect(isLocalWebhookUrl("http://172.200.0.1/hook")).toBe(false);
    expect(isLocalWebhookUrl("http://172.15.0.1/hook")).toBe(false);
  });
  it("regressão A69: hostname com prefixo de IP privado não é local", () => {
    // Bypass original do firmware (prefixo de string) — auditoria 14/12.
    expect(isLocalWebhookUrl("http://192.168.evil.example/hook")).toBe(false);
    expect(isLocalWebhookUrl("http://10.evil.example/hook")).toBe(false);
    expect(isLocalWebhookUrl("http://127.evil.example/hook")).toBe(false);
    expect(isLocalWebhookUrl("http://localhost.evil.example/hook")).toBe(false);
    expect(isLocalWebhookUrl("http://evil.local.example.com/hook")).toBe(false);
  });
  it("regressão A69: userinfo reprova mesmo com host local", () => {
    expect(isLocalWebhookUrl("http://" + "192.168.0.1" + "@evil.example/hook")).toBe(false);
    expect(isLocalWebhookUrl("http://192.168.0.1:80" + "@evil.example/hook")).toBe(false);
    expect(isLocalWebhookUrl("http://usuario" + ":senha@192.168.0.1/hook")).toBe(false);
  });
});
