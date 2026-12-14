# Arquitetura — Calor Seguro

## Princípio

A decisão é **local e determinística**: sensor → índice de calor →
nível → LED/buzzer. Rede (MQTT/webhook) é observação e comando
limitado, nunca pré-requisito do alerta.

## Módulos

| Camada | Arquivos | Responsabilidade |
|---|---|---|
| Matemática pura | `firmware/src/heat.{h,cpp}` · `simulator/src/heat.ts` | Rothfusz/NWS, Magnus, Stull, WBGT estimado, níveis, orientação |
| Máquina de alerta | `firmware/src/alert.{h,cpp}` · `simulator/src/alert.ts` | Persistência, histerese, falha de sensor, silêncio com teto, exposição |
| Histórico | `firmware/src/history.{h,cpp}` · `simulator/src/history.ts` | Anel de 24 h, máx/mín/média, tendência °C/hora |
| Entrada não confiável | `simulator/src/telemetry.ts` (+ validação no `main.cpp`) | Telemetria/comando estritos, webhook só local |
| Cenários | `simulator/src/engine.ts` | 6 dias determinísticos alimentando o mesmo controlador |
| Firmware | `firmware/src/main.cpp` | SHT31 I2C com CRC, LEDs/buzzer/botão, Wi-Fi/MQTT/webhook locais |
| Painel | `web/src/main.ts` | Calculadora ao vivo + curva do cenário, importando `simulator/src` |

## Por que espelhar C++ e TypeScript

O simulador precisa decidir **igual** ao firmware para o teste sem
hardware valer alguma coisa. A lógica pura existe nos dois lados com os
mesmos limiares e regras, e os dois lados têm testes com os mesmos
valores de referência (tabela do NWS, fronteiras, persistência,
histerese, falha, silêncio). Mudou um lado, muda o outro — os testes
acusam divergência de comportamento.

## Fluxo de uma leitura

1. SHT31 entrega temperatura/umidade; CRC confere a integridade.
2. Leitura fora da faixa plausível conta como inválida (3 seguidas =
   falha de sensor declarada).
3. Índice de calor (Rothfusz) → nível candidato (faixas do NWS).
4. Máquina de alerta aplica persistência/histerese e decide o nível.
5. LED/buzzer refletem o nível; mudança gera alerta MQTT/webhook local
   e telemetria; exposição por nível acumula; histórico guarda 5 min.

## Decisões e limites

- **Sem nuvem, sem conta, sem coleta**: nada sai da rede local.
- **WBGT é estimativa** (globo ≈ ar, sem sol): rotulado como tal em
  toda superfície; não é IBUTG (NR-15/NHO-06 exige globo e medição
  certificada).
- **Orientação é geral** (hidratação/pausa por nível), não prescrição
  médica individual.
- Painel estático com CSP fechada: zero requisições externas, console
  silencioso verificado no CI.
