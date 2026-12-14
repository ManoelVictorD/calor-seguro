# Changelog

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
