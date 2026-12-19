# Calor Seguro

> **O calor avisa antes de derrubar.** Sensor de temperatura e umidade
> onde a pessoa está, índice de calor calculado na hora e alerta local
> em níveis — LED e buzzer — mesmo sem internet.

Minas Gerais chegou a **40 °C** com alerta vermelho de onda de calor em
dezembro de 2026. O problema não é só o termômetro: é a combinação de
temperatura **e umidade** que decide quanto o corpo consegue se resfriar
suando. A 40 °C com 30% de umidade, a sensação (índice de calor) é de
**43,1 °C**; num galpão a 33 °C com 75% de umidade, passa de **45 °C**.
Quem trabalha ou mora nesse calor costuma perceber só quando passa mal.

O **Calor Seguro** fecha esse ciclo com hardware barato e decisão local:
ESP32 + sensor SHT31 medindo o ambiente real, índice de calor pela
regressão de **Rothfusz (National Weather Service)**, níveis de alerta
das faixas do NWS e orientação prática em português — hidratar, pausar,
sair do calor — antes do mal-estar.

**Demonstração (sem hardware):** https://manoelvictord.github.io/calor-seguro/

> **Aviso honesto:** isto é um **auxílio de percepção de risco**. Não é
> dispositivo médico, não mede IBUTG e **não substitui** medição
> ocupacional certificada (NR-15 Anexo 3 / NHO-06), avaliação médica nem
> os alertas oficiais do INMET/Defesa Civil. Sintomas de insolação são
> emergência: **192 (SAMU)**.

## Captura de tela

![Captura de tela da interface do projeto](tests/visual/baseline-1440.png)

## O que ele faz

- **Mede onde a pessoa está** — temperatura e umidade a cada 10 s
  (SHT31, I2C, com CRC conferido em toda leitura).
- **Calcula o índice de calor** — regressão de Rothfusz (1990) com os
  ajustes do NWS para umidade baixa/alta; abaixo de 80 °F, a fórmula
  simples do NWS. Também expõe ponto de orvalho (Magnus), bulbo úmido
  (Stull, 2011), umidade absoluta e um **WBGT interno estimado**
  (0,7·bulbo úmido + 0,3·temperatura, globo ≈ ar) — estimativa rotulada,
  nunca apresentada como IBUTG.
- **Alerta em 5 níveis** (faixas do NWS):

  | Nível | Índice de calor | Aparelho | Orientação geral |
  |---|---|---|---|
  | Seguro | < 26,7 °C | LED verde | Ritmo normal, água por perto |
  | Atenção | 26,7–32,1 °C | LED amarelo | Água a cada 45 min; observar vulneráveis |
  | Cautela extrema | 32,2–39,3 °C | LED amarelo piscando + buzzer | Água a cada 30 min; pausa 15 min/hora |
  | Perigo | 39,4–51,6 °C | LED vermelho + buzzer | Parar esforço pesado; água a cada 15 min |
  | Perigo extremo | ≥ 51,7 °C | LED vermelho piscando + buzzer | Parar tudo, local fresco; sintomas = 192 |

- **Não pisca nem dispara por pico** — subida para perigo é imediata;
  atenção/cautela exigem 2 min de persistência; a descida exige 5 min
  abaixo do limiar menos 1 °C de histerese.
- **Falha de sensor é alerta, não silêncio** — 3 leituras inválidas
  seguidas viram estado de falha (LED vermelho piscando + buzzer +
  mensagem). Leitura inválida nunca é tratada como "seguro".
- **Silenciar com teto** — botão físico ou MQTT calam só o buzzer por
  até 30 min (10 min em perigo extremo); o LED continua e o silêncio
  expira sozinho. Nenhum comando desliga o alerta.
- **Histórico e exposição** — 24 h de índice de calor em anel (amostras
  de 5 min), tendência em °C/hora e minutos acumulados por nível.
- **Rede só local e opcional** — MQTT (telemetria/alerta/comando) e
  webhook restrito a endereço local (Home Assistant, Mosquitto, ntfy
  self-hosted). Sem Wi-Fi, o alerta local funciona igual.
- **Simula sem hardware** — o mesmo motor roda no navegador: calculadora
  ao vivo (temperatura/umidade → sensação, nível, orientação) e cenários
  de dia inteiro (onda de calor em MG, galpão úmido, quarto sem
  ventilação, obra, climatizado, falha de sensor) com curva, alertas e
  exposição.

## Lista de materiais

> **Custo estimado: ~R$ 70 no total** — estimativa de pesquisa feita em
> **14/12/2026** (componentes avulsos em lojas de eletrônica/maker no
> Brasil). É estimativa com data, **não preço garantido**: confira os
> preços atuais antes de comprar; frete varia.

| Item | Especificação | Estimativa (14/12/2026) |
|---|---|---|
| ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz | ~R$ 32 |
| Sensor SHT31 | Temperatura + umidade, I2C (módulo GY-SHT31) | ~R$ 28 |
| LEDs + buzzer + botão | 3 LEDs 5 mm, buzzer ativo 5 V, botão momentâneo, resistores 220 Ω | ~R$ 6 |
| Fonte/cabo USB 5 V | Alimentação do ESP32 | ~R$ 4 |
| **Total estimado** | | **~R$ 70** |

Fora da estimativa: caixa/abrigo ventilado para o sensor, fios e frete.
O DHT22 é alternativa mais barata e menos precisa; o firmware publicado
usa o SHT31 (I2C com CRC) — trocar o sensor exige adaptar a leitura em
`firmware/src/main.cpp`, a lógica de alerta é a mesma.

## Montagem

Esquema completo, pinos e cuidados de posicionamento em
[`docs/fiacao.md`](docs/fiacao.md). Resumo:

```
SHT31 (I2C) ── SDA GPIO 21 · SCL GPIO 22 · 3V3 · GND
LED verde GPIO 2 · LED amarelo GPIO 4 · LED vermelho GPIO 5 (220 Ω)
Buzzer GPIO 25 · Botão silenciar GPIO 0 (pull-up interno)
```

**Posicionamento decide a qualidade da medição:** sensor na altura da
pessoa, longe de sol direto, parede quente e fonte de calor, com
ventilação natural. No sol, ele mede o próprio aquecimento — não o ar.

## Firmware

```bash
cd firmware
pio test -e native        # testes Unity da lógica pura (sem hardware)
pio run -e esp32dev       # build do firmware ESP32
pio run -e esp32dev -t upload
```

Credenciais (Wi-Fi/MQTT/webhook) vão em `firmware/src/secrets.h` —
copie de `secrets.h.example`; o arquivo real está no `.gitignore` e
nunca é commitado. Sem `secrets.h`, o aparelho roda 100% local.

MQTT no padrão seguro (ESP-09): TLS 8883 com CA + credencial por
dispositivo, fail-closed sem CA/credencial; texto claro 1883 só na
bancada local explícita, sem credencial e sem comando. Webhook só para
endereço local validado por parse estrito de host. Detalhes em
`firmware/src/secrets.h.example`.

Comandos MQTT (tópico `calor-seguro/comando`, validação estrita):
`{"action":"silenciar","minutes":15}` e `{"action":"testar"}`.
Telemetria em `calor-seguro/telemetria`, alertas em `calor-seguro/alerta`.

## Simulador e painel

```bash
cd simulator && npm ci && npm test   # motor + cenários (Vitest)
cd web && npm ci && npm run dev      # painel local
```

O painel publicado é estático, sem dependências de runtime e sem
nenhuma requisição externa (CSP fechada, console silencioso verificado
no CI).

## Arquitetura e segurança

- [`docs/architecture.md`](docs/architecture.md) — módulos, fluxo de
  decisão e por que a lógica é espelhada em C++ e TypeScript.
- [`THREAT-MODEL.md`](THREAT-MODEL.md) — ameaças, mitigações e limites
  honestos (inclui o risco de falsa sensação de segurança).
- [`SECURITY.md`](SECURITY.md) — como reportar vulnerabilidade.
- **Canary token (A49):** plantado neste repositório (URL única no fim
  deste README e no `THREAT-MODEL.md`); ressalva obsoleta removida em
  15/12/2026. Nunca acessar para testar.
## Testes

57 testes do simulador (Vitest, incluindo fuzz determinístico de
leituras e parsers) + 42 testes do firmware (Unity: matemática,
máquina de alerta, histórico) + build ESP32 no CI, além de lint,
typecheck, auditoria de dependências, Gitleaks, TruffleHog, Trivy,
Semgrep, Socket, Scorecard, ZAP e console silencioso.

## Licença

MIT — ver [`LICENSE`](LICENSE).


Matriz de camadas de testes (baseline A65): [docs/MATRIZ-TESTES.md](docs/MATRIZ-TESTES.md).


Canário de detecção (baseline A49): https://canarytokens.com/stuff/mul6q9ulo0vipdjmqp0pjlozw/payments.js — URL única deste repositório; se acessada, dispara alerta ao mantenedor. Nunca acessar para testar.

## Como usar

Abra o `index.html` da demonstração (link no topo) ou sirva a pasta com qualquer servidor estático local.

Testes: rode a suíte do repositório antes de qualquer mudança (comando no `package.json`/CI). Contribuição: veja `CONTRIBUTING.md`.
