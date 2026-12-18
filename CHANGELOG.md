# Changelog

## [Não publicado]

### Adicionado
- Elevações ESP-01–21 aplicadas (especialistas 2026-12-18): documentação de produto/arquitetura/privacidade/SLO/rollback, release fechada com SBOM e atestação, acessibilidade de teclado, lint/format reais e dependências vigiadas.

## Não lançado — segurança ESP-09 (2026-12-18)

- **MQTT no padrão seguro:** o padrão entregue era texto claro na porta
  1883 com TLS opcional — credencial, telemetria e comando legíveis/
  forjáveis na LAN. Agora o padrão é TLS na 8883 com CA fixada
  (`MQTT_CA_CERT`) e credencial por dispositivo, fail-closed sem CA ou
  sem credencial (decisão pura `MqttTransportDecision` em
  `firmware/src/network.h`, com testes Unity). Texto claro na 1883 só
  com a flag explícita de bancada local `MQTT_BENCH_PLAINTEXT_LOCAL=1`,
  broker na LAN, sem credencial real e sem subscribe de comando — modo
  de teste inseguro, nunca instalação. Configuração antiga em claro é
  recusada no boot (alerta local continua); migre o broker para TLS
  8883 e preencha CA + usuário/senha em `secrets.h`.

## Não lançado — segurança (auditoria quíntupla 14/12/2026)

- Webhook só local por parse estrito de host no firmware e no simulador
  (hostname com prefixo de IP, userinfo e 172 fora de 16–31 reprovam).
- MQTT remoto só com TLS + CA e credencial por dispositivo; sem TLS,
  só broker na LAN. Wi-Fi não-bloqueante; parser de comando MQTT
  estrito (corrige o bug do `minutes`); escape JSON do nome do aparelho.

## 1.0.0 — 2026-12-14

- Lançamento: firmware ESP32 + SHT31 (I2C com CRC), índice de calor
  Rothfusz/NWS, alerta local em 5 níveis com persistência/histerese,
  falha de sensor como estado próprio, silêncio com teto, histórico de
  24 h e exposição por nível, MQTT + webhook local opcionais.
- Simulador TypeScript espelhado (54 testes) com 6 cenários de dia
  inteiro; painel web estático com calculadora ao vivo e curva do dia.
- 36 testes Unity do firmware; CI completo (build ESP32 incluído) e
  GitHub Pages.
