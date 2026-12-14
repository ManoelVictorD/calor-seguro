// calor-seguro — validação estrita de telemetria e comandos MQTT.
// Entrada não confiável: tipo, faixa e chaves extras são rejeitados;
// nenhum comando desliga o alerta (silenciar tem teto no controlador).
import { LEVEL_NAMES, isPlausibleReading, type LevelName } from "./heat.js";

export interface Telemetry {
  deviceId: string;
  tempC: number;
  rhPct: number;
  heatIndexC: number;
  level: LevelName;
  sensorFault: boolean;
  wbgtEstimateC: number;
  ts: number;
}

const DEVICE_ID = /^[a-z0-9][a-z0-9-]{0,31}$/;

function isRecord(v: unknown): v is Record<string, unknown> {
  return typeof v === "object" && v !== null && !Array.isArray(v);
}

function exactKeys(obj: Record<string, unknown>, keys: string[]): boolean {
  const actual = Object.keys(obj).sort();
  return actual.length === keys.length && actual.every((k, i) => k === [...keys].sort()[i]);
}

export function parseTelemetry(input: unknown): Telemetry | null {
  if (!isRecord(input)) return null;
  const keys = ["deviceId", "tempC", "rhPct", "heatIndexC", "level", "sensorFault", "wbgtEstimateC", "ts"];
  if (!exactKeys(input, keys)) return null;
  const { deviceId, tempC, rhPct, heatIndexC, level, sensorFault, wbgtEstimateC, ts } = input;
  if (typeof deviceId !== "string" || !DEVICE_ID.test(deviceId)) return null;
  if (typeof tempC !== "number" || typeof rhPct !== "number" ||
      !isPlausibleReading(tempC, rhPct)) return null;
  if (typeof heatIndexC !== "number" || !Number.isFinite(heatIndexC) ||
      heatIndexC < -20 || heatIndexC > 90) return null;
  if (typeof wbgtEstimateC !== "number" || !Number.isFinite(wbgtEstimateC) ||
      wbgtEstimateC < -20 || wbgtEstimateC > 60) return null;
  if (typeof level !== "string" || !(LEVEL_NAMES as readonly string[]).includes(level)) return null;
  if (typeof sensorFault !== "boolean") return null;
  if (typeof ts !== "number" || !Number.isInteger(ts) || ts < 0) return null;
  return {
    deviceId, tempC, rhPct, heatIndexC,
    level: level as LevelName, sensorFault, wbgtEstimateC, ts,
  };
}

export type Command =
  | { action: "silenciar"; minutes: number }
  | { action: "testar" };

export function parseCommand(input: unknown): Command | null {
  if (!isRecord(input)) return null;
  if (input.action === "testar") {
    return exactKeys(input, ["action"]) ? { action: "testar" } : null;
  }
  if (input.action === "silenciar") {
    if (!exactKeys(input, ["action", "minutes"])) return null;
    const minutes = input.minutes;
    if (typeof minutes !== "number" || !Number.isInteger(minutes) ||
        minutes < 1 || minutes > 120) return null;
    return { action: "silenciar", minutes };
  }
  return null;
}

/** Webhook só para endereço local (anti-SSRF), como no firmware. */
export function isLocalWebhookUrl(url: string): boolean {
  let parsed: URL;
  try {
    parsed = new URL(url);
  } catch {
    return false;
  }
  if (parsed.protocol !== "http:" && parsed.protocol !== "https:") return false;
  const host = parsed.hostname;
  if (host === "localhost" || host.startsWith("127.")) return true;
  if (host.startsWith("192.168.") || host.startsWith("10.")) return true;
  const m = /^172\.(\d{1,3})\./.exec(host);
  if (m) {
    const second = Number(m[1]);
    return second >= 16 && second <= 31;
  }
  return false;
}
