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

/** IPv4 privado/loopback em forma canônica estrita (RFC 1918 + 127/8).
 * Prefixo de string não basta: "192.168.evil.example" é hostname público.
 * Zero à esquerda reprova (forma octal para alguns resolvedores). */
function isPrivateIpv4(host: string): boolean {
  const parts = host.split(".");
  if (parts.length !== 4) return false;
  const octets: number[] = [];
  for (const part of parts) {
    if (!/^(0|[1-9]\d{0,2})$/.test(part)) return false;
    const value = Number(part);
    if (value > 255) return false;
    octets.push(value);
  }
  const [a, b] = octets;
  // noUncheckedIndexedAccess: sem os dois primeiros octetos não há
  // como classificar — reprova em vez de comparar undefined.
  if (a === undefined || b === undefined) return false;
  return a === 10 || a === 127 || (a === 172 && b >= 16 && b <= 31) ||
    (a === 192 && b === 168);
}

function isLanHost(host: string): boolean {
  if (isPrivateIpv4(host)) return true;
  if (host === "localhost") return true;
  // *.local (mDNS) com rótulos DNS válidos; "evil.local.example.com" não.
  if (!host.endsWith(".local") || host.length <= 6 || host.length > 253) return false;
  return host.split(".").every((label) =>
    /^[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?$/.test(label));
}

/** Webhook só para endereço local (anti-SSRF), como no firmware
 * (firmware/src/network.h): parse com URL, userinfo reprova, hostname
 * tem que ser IPv4 privado literal, "localhost" exato ou *.local. */
export function isLocalWebhookUrl(url: string): boolean {
  let parsed: URL;
  try {
    parsed = new URL(url);
  } catch {
    return false;
  }
  if (parsed.protocol !== "http:" && parsed.protocol !== "https:") return false;
  // Userinfo reprova: o host conferido tem que ser o host real.
  if (parsed.username !== "" || parsed.password !== "") return false;
  return isLanHost(parsed.hostname);
}
