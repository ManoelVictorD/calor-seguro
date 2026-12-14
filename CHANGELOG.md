# Changelog

## 1.0.0 — 2026-12-14

- Lançamento: firmware ESP32 + SHT31 (I2C com CRC), índice de calor
  Rothfusz/NWS, alerta local em 5 níveis com persistência/histerese,
  falha de sensor como estado próprio, silêncio com teto, histórico de
  24 h e exposição por nível, MQTT + webhook local opcionais.
- Simulador TypeScript espelhado (54 testes) com 6 cenários de dia
  inteiro; painel web estático com calculadora ao vivo e curva do dia.
- 36 testes Unity do firmware; CI completo (build ESP32 incluído) e
  GitHub Pages.
