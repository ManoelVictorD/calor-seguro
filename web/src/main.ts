// calor-seguro — painel web + simulador sem hardware.
//
// O mesmo motor do firmware (simulator/src) roda aqui: ajuste
// temperatura/umidade ou rode um cenário de dia inteiro e veja o nível
// de alerta decidir. Frame-buster (A7/A39): o GitHub Pages não permite
// header Content-Security-Policy com frame-ancestors; sem essa diretiva
// na meta (ela geraria mensagem no console) e com esta trava, o site
// nunca roda dentro de um iframe de terceiros.
if (window.top !== null && window.top !== window.self) {
  window.top.location.href = window.self.location.href;
}

import {
  LEVEL_GUIDANCE,
  LEVEL_LABELS,
  LEVEL_NAMES,
  SCENARIOS,
  absoluteHumidityGM3,
  dewPointC,
  heatIndexC,
  hydrationIntervalMin,
  levelFor,
  restMinutesPerHour,
  runScenario,
  scenarioById,
  wbgtIndoorEstimateC,
  wetBulbC,
  type LevelName,
} from "../../simulator/src/index.js";

let tempC = 40;
let rhPct = 30;
let scenarioId = "dia-mg-40";

const escapeHtml = (s: string): string =>
  s.replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[c] as string);

const fmt = (v: number, digits = 1): string =>
  v.toLocaleString("pt-BR", { minimumFractionDigits: digits, maximumFractionDigits: digits });

const LEVEL_CLASS: Record<LevelName, string> = {
  seguro: "lvl-seguro",
  atencao: "lvl-atencao",
  cautela_extrema: "lvl-cautela",
  perigo: "lvl-perigo",
  perigo_extremo: "lvl-extremo",
};

const PRESETS: { label: string; tempC: number; rhPct: number }[] = [
  { label: "MG 40 °C (alerta vermelho)", tempC: 40, rhPct: 30 },
  { label: "Galpão úmido 33 °C/75%", tempC: 33, rhPct: 75 },
  { label: "Quarto quente 31 °C/60%", tempC: 31, rhPct: 60 },
  { label: "Obra na sombra 36 °C/45%", tempC: 36, rhPct: 45 },
  { label: "Climatizado 24 °C/50%", tempC: 24, rhPct: 50 },
];

function gaugePercent(heatIndex: number): number {
  // Escala visual 20–55 °C de índice de calor.
  return Math.min(100, Math.max(0, ((heatIndex - 20) / 35) * 100));
}

function renderCalculator(): string {
  const hi = heatIndexC(tempC, rhPct);
  const level = levelFor(hi);
  const name = LEVEL_NAMES[level] as LevelName;
  return `
  <section class="card" aria-labelledby="calc-title">
    <h2 id="calc-title">Quanto o corpo sente agora?</h2>
    <p class="hint">Arraste como se fosse a leitura do sensor SHT31 no local onde a pessoa está.</p>
    <div class="presets" role="group" aria-label="Situações prontas">
      ${PRESETS.map(
        (p, i) =>
          `<button type="button" class="preset" data-preset="${i}">${escapeHtml(p.label)}</button>`,
      ).join("")}
    </div>
    <label class="slider-label" for="temp">Temperatura do ar: <strong id="temp-val">${fmt(tempC)} °C</strong></label>
    <input id="temp" type="range" min="15" max="45" step="0.5" value="${tempC}" />
    <label class="slider-label" for="rh">Umidade relativa: <strong id="rh-val">${fmt(rhPct, 0)}%</strong></label>
    <input id="rh" type="range" min="5" max="100" step="1" value="${rhPct}" />
    <div class="verdict ${LEVEL_CLASS[name]}" id="verdict" aria-live="polite">
      <div class="verdict-main">
        <span class="verdict-label">Índice de calor (sensação)</span>
        <span class="verdict-value" id="hi-val">${fmt(hi)} °C</span>
        <span class="verdict-level" id="level-val">${escapeHtml(LEVEL_LABELS[name])}</span>
      </div>
      <div class="gauge" role="img" aria-label="Índice de calor ${fmt(hi)} graus, nível ${escapeHtml(LEVEL_LABELS[name])}">
        <div class="gauge-track">
          <span class="gauge-zone z-seguro"></span><span class="gauge-zone z-atencao"></span><span class="gauge-zone z-cautela"></span><span class="gauge-zone z-perigo"></span><span class="gauge-zone z-extremo"></span>
          <span class="gauge-needle" id="needle"></span>
        </div>
        <div class="gauge-scale"><span>20°</span><span>26,7°</span><span>32,2°</span><span>39,4°</span><span>51,7°</span><span>55°</span></div>
      </div>
      <p class="guidance" id="guidance">${escapeHtml(LEVEL_GUIDANCE[name])}</p>
    </div>
    <dl class="metrics">
      <div><dt>Ponto de orvalho</dt><dd id="m-dew">${fmt(dewPointC(tempC, rhPct))} °C</dd></div>
      <div><dt>Bulbo úmido (Stull)</dt><dd id="m-wet">${fmt(wetBulbC(tempC, rhPct))} °C</dd></div>
      <div><dt>WBGT interno estimado*</dt><dd id="m-wbgt">${fmt(wbgtIndoorEstimateC(tempC, rhPct))} °C</dd></div>
      <div><dt>Umidade absoluta</dt><dd id="m-abs">${fmt(absoluteHumidityGM3(tempC, rhPct))} g/m³</dd></div>
      <div><dt>Água a cada</dt><dd id="m-hyd">${hydrationIntervalMin(level)} min</dd></div>
      <div><dt>Pausa sugerida</dt><dd id="m-rest">${restMinutesPerHour(level)} min/hora</dd></div>
    </dl>
    <p class="fine">* Estimativa sem globo nem sol direto, não é IBUTG medido nem substitui medição ocupacional certificada (NR-15/NHO-06).</p>
  </section>`;
}

function chartSvg(): string {
  const scenario = scenarioById(scenarioId);
  if (!scenario) {
    return `
  <section class="card estado-erro" data-estado="erro" role="alert" aria-labelledby="sim-erro-title">
    <h2 id="sim-erro-title">Erro: cenário desconhecido</h2>
    <p>O cenário selecionado não existe neste painel, nenhum alerta é afirmado a partir dele.
    Volte ao cenário do dia de 40 °C em Minas para continuar.</p>
    <button type="button" class="preset" data-recuperar-cenario>Voltar ao cenário de Minas 40 °C</button>
  </section>`;
  }
  const result = runScenario(scenario);
  const width = 720;
  const height = 220;
  const pad = 28;
  const maxHi = Math.max(45, result.peakHeatIndexC + 2);
  const minHi = 15;
  const x = (minute: number) => pad + (minute / scenario.minutes) * (width - pad * 2);
  const y = (hi: number) => height - pad - ((hi - minHi) / (maxHi - minHi)) * (height - pad * 2);
  const points = result.samples
    .filter((_, i) => i % 5 === 0)
    .map((s) => `${x(s.minute).toFixed(1)},${y(s.heatIndexC).toFixed(1)}`)
    .join(" ");
  const thresholdLine = (hi: number, label: string, cls: string) =>
    hi < maxHi
      ? `<line x1="${pad}" x2="${width - pad}" y1="${y(hi)}" y2="${y(hi)}" class="th ${cls}" /><text x="${width - pad + 2}" y="${y(hi) + 3}" class="th-label">${label}</text>`
      : "";
  const alerts = result.alerts
    .map(
      (a) =>
        `<li><strong>${Math.floor(a.minute / 60)}h${String(a.minute % 60).padStart(2, "0")}</strong>, ${escapeHtml(LEVEL_LABELS[a.level])} (índice ${fmt(a.heatIndexC)} °C)</li>`,
    )
    .join("");
  return `
  <section class="card" aria-labelledby="sim-title">
    <h2 id="sim-title">Simulador de dia inteiro (sem hardware)</h2>
    <p class="hint">O mesmo motor de alerta do firmware, alimentado minuto a minuto pelo cenário.</p>
    <label class="slider-label" for="scenario">Cenário</label>
    <select id="scenario">
      ${SCENARIOS.map(
        (s) => `<option value="${s.id}"${s.id === scenarioId ? " selected" : ""}>${escapeHtml(s.label)}</option>`,
      ).join("")}
    </select>
    <p class="scenario-desc">${escapeHtml(scenario.description)}</p>
    <svg viewBox="0 0 ${width} ${height}" class="chart" role="img"
         aria-label="Curva do índice de calor no cenário ${escapeHtml(scenario.label)}, pico de ${fmt(result.peakHeatIndexC)} graus">
      ${thresholdLine(26.7, "atenção", "th-atencao")}
      ${thresholdLine(32.2, "cautela", "th-cautela")}
      ${thresholdLine(39.4, "perigo", "th-perigo")}
      ${thresholdLine(51.7, "extremo", "th-extremo")}
      <polyline points="${points}" class="curve" fill="none" />
    </svg>
    <dl class="metrics">
      <div><dt>Pico do índice</dt><dd>${fmt(result.peakHeatIndexC)} °C</dd></div>
      <div><dt>Nível máximo</dt><dd>${escapeHtml(LEVEL_LABELS[result.peakLevel])}</dd></div>
      <div><dt>Minutos em cautela+</dt><dd>${result.minutesAtOrAbove.cautela_extrema}</dd></div>
      <div><dt>Minutos em perigo+</dt><dd>${result.minutesAtOrAbove.perigo}</dd></div>
      <div><dt>WBGT estimado máx.</dt><dd>${fmt(result.maxWbgtEstimateC)} °C</dd></div>
      <div><dt>Sensor</dt><dd>${result.sensorFault ? "FALHA declarada" : "ok"}</dd></div>
    </dl>
    ${alerts ? `<h3>Alertas do dia</h3><ul class="alerts">${alerts}</ul>` : `<p class="hint" data-estado="vazio">Nenhum alerta neste cenário. Troque o cenário ou arraste temperatura/umidade para ver os níveis.</p>`}
  </section>`;
}

function render(): void {
  const app = document.getElementById("app");
  if (!app) return;
  app.innerHTML = `
  <header class="hero">
    <p class="kicker">ESP32 + SHT31 · alerta local · sem nuvem</p>
    <h1>Calor Seguro</h1>
    <p class="lede">Minas chegou a <strong>40 °C</strong> com alerta vermelho de onda de calor, e quem
    trabalha ou mora no calor extremo só percebe quando passa mal. O Calor Seguro mede temperatura e
    umidade <strong>onde a pessoa está</strong>, calcula o índice de calor e avisa em níveis
    (LED + buzzer) a hora de hidratar, pausar e sair do calor, mesmo sem internet.</p>
  </header>
  <main>
    ${renderCalculator()}
    ${chartSvg()}
    <section class="card" aria-labelledby="levels-title">
      <h2 id="levels-title">Níveis de alerta (faixas do NWS)</h2>
      <div class="tabela-rolavel" tabindex="0" role="region" aria-label="Tabela de níveis de alerta (role para ver todas as colunas)">
      <table>
        <thead><tr><th>Nível</th><th>Índice de calor</th><th>Aparelho</th><th>Orientação geral</th></tr></thead>
        <tbody>
          <tr><td><span class="dot d-seguro"></span>Seguro</td><td>abaixo de 26,7 °C</td><td>LED verde</td><td>Ritmo normal, água por perto.</td></tr>
          <tr><td><span class="dot d-atencao"></span>Atenção</td><td>26,7 a 32,1 °C</td><td>LED amarelo</td><td>Água a cada 45 min; observar vulneráveis.</td></tr>
          <tr><td><span class="dot d-cautela"></span>Cautela extrema</td><td>32,2 a 39,3 °C</td><td>LED amarelo piscando + buzzer</td><td>Água a cada 30 min; pausa 15 min/hora.</td></tr>
          <tr><td><span class="dot d-perigo"></span>Perigo</td><td>39,4 a 51,6 °C</td><td>LED vermelho + buzzer</td><td>Parar esforço pesado; água a cada 15 min.</td></tr>
          <tr><td><span class="dot d-extremo"></span>Perigo extremo</td><td>51,7 °C ou mais</td><td>LED vermelho piscando + buzzer</td><td>Parar tudo, local fresco; sintomas = 192.</td></tr>
        </tbody>
      </table>
      </div>
      <p class="fine">Subida para perigo é imediata; atenção/cautela exigem 2 min de persistência e a
      descida tem histerese de 1 °C, o alerta não pisca na fronteira nem dispara por pico de sensor.
      Sensor com falha vira alerta próprio: leitura inválida nunca é tratada como "seguro".</p>
    </section>
    <section class="card" aria-labelledby="build-title">
      <h2 id="build-title">Monte o seu</h2>
      <p>ESP32 + sensor SHT31 (I2C) + 3 LEDs + buzzer + botão de silenciar, por cerca de
      <strong>R$ 70</strong> em peças (estimativa de 14/12/2026, sem frete). MQTT e webhook locais
      opcionais (Home Assistant/ntfy na sua rede); a decisão é sempre local. Fiação, lista de
      materiais e firmware PlatformIO estão no repositório.</p>
      <p><a href="https://github.com/ManoelVictorD/calor-seguro">github.com/ManoelVictorD/calor-seguro</a></p>
    </section>
  </main>
  <footer>
    <p><strong>Aviso honesto:</strong> auxílio de percepção de risco. Não é dispositivo médico, não
    mede IBUTG e não substitui medição ocupacional certificada (NR-15 Anexo 3 / NHO-06), avaliação
    médica nem os alertas oficiais do INMET/Defesa Civil. Sintomas de insolação são emergência: 192.</p>
    <p>Índice de calor pela regressão de Rothfusz (NWS); bulbo úmido por Stull (2011); ponto de
    orvalho por Magnus. Código MIT.</p>
  </footer>`;

  const needle = document.getElementById("needle");
  if (needle) needle.style.left = `${gaugePercent(heatIndexC(tempC, rhPct))}%`;
  const temp = document.getElementById("temp") as HTMLInputElement | null;
  const rh = document.getElementById("rh") as HTMLInputElement | null;
  const updateCalculator = (): void => {
    // Atualiza só os valores (sem recriar os sliders no meio do arrasto).
    const hi = heatIndexC(tempC, rhPct);
    const level = levelFor(hi);
    const name = LEVEL_NAMES[level] as LevelName;
    const set = (id: string, text: string): void => {
      const el = document.getElementById(id);
      if (el) el.textContent = text;
    };
    set("temp-val", `${fmt(tempC)} °C`);
    set("rh-val", `${fmt(rhPct, 0)}%`);
    set("hi-val", `${fmt(hi)} °C`);
    set("level-val", LEVEL_LABELS[name]);
    set("guidance", LEVEL_GUIDANCE[name]);
    set("m-dew", `${fmt(dewPointC(tempC, rhPct))} °C`);
    set("m-wet", `${fmt(wetBulbC(tempC, rhPct))} °C`);
    set("m-wbgt", `${fmt(wbgtIndoorEstimateC(tempC, rhPct))} °C`);
    set("m-abs", `${fmt(absoluteHumidityGM3(tempC, rhPct))} g/m³`);
    set("m-hyd", `${hydrationIntervalMin(level)} min`);
    set("m-rest", `${restMinutesPerHour(level)} min/hora`);
    const verdict = document.getElementById("verdict");
    if (verdict) verdict.className = `verdict ${LEVEL_CLASS[name]}`;
    const needle = document.getElementById("needle");
    if (needle) needle.style.left = `${gaugePercent(hi)}%`;
  };
  temp?.addEventListener("input", () => {
    tempC = Number(temp.value);
    updateCalculator();
  });
  rh?.addEventListener("input", () => {
    rhPct = Number(rh.value);
    updateCalculator();
  });
  document.querySelectorAll<HTMLButtonElement>("[data-preset]").forEach((button) => {
    button.addEventListener("click", () => {
      const preset = PRESETS[Number(button.dataset.preset)];
      if (preset) {
        tempC = preset.tempC;
        rhPct = preset.rhPct;
        render();
      }
    });
  });
  document.querySelector<HTMLButtonElement>("[data-recuperar-cenario]")?.addEventListener("click", () => {
    scenarioId = "dia-mg-40";
    render();
  });
  const select = document.getElementById("scenario") as HTMLSelectElement | null;
  select?.addEventListener("change", () => {
    scenarioId = select.value;
    render();
    document.getElementById("scenario")?.focus();
  });
}

render();
