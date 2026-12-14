// calor-seguro — motor de simulação sem hardware.
// Cenários são curvas determinísticas (temperatura/umidade por minuto)
// que alimentam o MESMO AlertController do firmware.
import { AlertController } from "./alert.js";
import { HeatHistory, type Sample } from "./history.js";
import {
  LEVEL_NAMES,
  heatIndexC,
  wbgtIndoorEstimateC,
  type HeatLevel,
  type LevelName,
} from "./heat.js";

export interface Scenario {
  id: string;
  label: string;
  description: string;
  minutes: number;
  /** Temperatura/umidade no minuto m (determinístico, sem aleatório). */
  at: (minute: number) => { tempC: number; rhPct: number };
}

const curve = (
  minutes: number,
  from: [number, number],
  peak: [number, number],
  to: [number, number],
) => (minute: number) => {
  // Sobe de `from` até `peak` (meio do período) e desce até `to`, com
  // suavização cossenoidal — o pico é atingido de verdade no meio.
  const t = Math.min(1, Math.max(0, minute / minutes));
  const smooth = (x: number) => (1 - Math.cos(Math.PI * x)) / 2;
  const [a, b, x] = t < 0.5 ? [from, peak, smooth(t * 2)] : [peak, to, smooth((t - 0.5) * 2)];
  return {
    tempC: a[0] + (b[0] - a[0]) * x,
    rhPct: Math.min(100, Math.max(5, a[1] + (b[1] - a[1]) * x)),
  };
};

export const SCENARIOS: Scenario[] = [
  {
    id: "dia-mg-40",
    label: "Dia de onda de calor em MG (pico 40 °C)",
    description:
      "Manhã de 26 °C subindo até 40 °C à tarde com umidade de 30% — o alerta vermelho de dezembro/2026 no Norte de Minas.",
    minutes: 720,
    at: curve(720, [26, 55], [40, 30], [31, 45]),
  },
  {
    id: "galpao-umido",
    label: "Galpão quente e úmido",
    description: "33 °C com 75% de umidade: a sensação passa de 45 °C mesmo sem sol direto.",
    minutes: 480,
    at: curve(480, [29, 70], [33, 75], [30, 72]),
  },
  {
    id: "quarto-ididoso",
    label: "Quarto sem ventilação (idoso em casa)",
    description: "Calor acumulado dentro de casa: 31 °C e 60% a tarde toda, sem cair à noite.",
    minutes: 720,
    at: curve(720, [28, 62], [32, 60], [30, 63]),
  },
  {
    id: "obra-sol",
    label: "Canteiro de obra (sombra do sensor)",
    description: "Sensor na sombra a 36 °C/45%: quem está no sol sente ainda mais — o número é piso, não teto.",
    minutes: 540,
    at: curve(540, [27, 60], [36, 45], [33, 50]),
  },
  {
    id: "climatizado",
    label: "Ambiente climatizado",
    description: "24 °C e 50% o dia todo: nível seguro, nenhum alerta.",
    minutes: 720,
    at: () => ({ tempC: 24, rhPct: 50 }),
  },
  {
    id: "falha-sensor",
    label: "Falha de sensor no meio do dia",
    description: "Sensor desconecta às 2 h: o sistema declara falha em vez de fingir segurança.",
    minutes: 360,
    at: (minute) =>
      minute >= 120 ? { tempC: -100, rhPct: -1 } : { tempC: 30 + minute / 60, rhPct: 55 },
  },
];

export interface SimulationResult {
  scenario: Scenario;
  samples: Sample[];
  peakHeatIndexC: number;
  peakMinute: number;
  peakLevel: LevelName;
  minutesAtOrAbove: Record<LevelName, number>;
  exposureMinutes: Record<LevelName, number>;
  sensorFault: boolean;
  trendPerHour: number;
  maxWbgtEstimateC: number;
  alerts: { minute: number; level: LevelName; heatIndexC: number }[];
}

export function runScenario(scenario: Scenario): SimulationResult {
  const controller = new AlertController();
  const history = new HeatHistory();
  const alerts: SimulationResult["alerts"] = [];
  let peakLevel: HeatLevel = 0;
  let maxWbgt = -Infinity;

  for (let minute = 0; minute <= scenario.minutes; minute++) {
    const { tempC, rhPct } = scenario.at(minute);
    const changed = controller.feed(tempC, rhPct, minute * 60_000);
    if (!controller.sensorFault) {
      history.push({ minute, tempC, rhPct, heatIndexC: heatIndexC(tempC, rhPct) });
      maxWbgt = Math.max(maxWbgt, wbgtIndoorEstimateC(tempC, rhPct));
    }
    if (controller.level > peakLevel) peakLevel = controller.level;
    if (changed && (controller.level >= 1 || controller.sensorFault)) {
      alerts.push({
        minute,
        level: LEVEL_NAMES[controller.level] as LevelName,
        heatIndexC: controller.heatIndex,
      });
    }
  }

  const minutesAtOrAbove = {} as Record<LevelName, number>;
  const exposureMinutes = {} as Record<LevelName, number>;
  const thresholds: Record<LevelName, number> = {
    seguro: -Infinity, atencao: 26.7, cautela_extrema: 32.2, perigo: 39.4, perigo_extremo: 51.7,
  };
  LEVEL_NAMES.forEach((name, i) => {
    minutesAtOrAbove[name] = history.minutesAtOrAbove(thresholds[name]);
    exposureMinutes[name] = controller.exposureMinutes(i as HeatLevel);
  });

  return {
    scenario,
    samples: [...history.all()],
    peakHeatIndexC: history.maxHeatIndex(),
    peakMinute: history.peakMinute(),
    peakLevel: LEVEL_NAMES[peakLevel] as LevelName,
    minutesAtOrAbove,
    exposureMinutes,
    sensorFault: controller.sensorFault,
    trendPerHour: history.trendPerHour(),
    maxWbgtEstimateC: maxWbgt === -Infinity ? 0 : maxWbgt,
    alerts,
  };
}

export function scenarioById(id: string): Scenario | undefined {
  return SCENARIOS.find((s) => s.id === id);
}
