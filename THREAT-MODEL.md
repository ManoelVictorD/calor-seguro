# Modelo de ameaças — Calor Seguro

Superfícies: firmware ESP32 (sensor I2C, LEDs/buzzer/botão, Wi-Fi,
MQTT, webhook), simulador TypeScript, painel web estático (GitHub
Pages) e a cadeia de suprimentos do repositório (CI/dependências).

## Ativos e o que pode dar errado

| Ameaça | Impacto | Mitigação |
|---|---|---|
| Alerta suprimido por comando forjado (MQTT) | Pessoa sem aviso no calor | Comandos são só `silenciar` (teto 30/10 min, LED continua, expira) e `testar`; nenhum comando desliga o alerta; validação estrita de payload (chaves exatas, faixas) no simulador e no firmware |
| Leitura inválida tratada como "seguro" | Falsa sensação de segurança | Faixa plausível fechada (−10..60 °C, 0..100 %UR, finitos); 3 inválidas seguidas = estado de falha com buzzer/LED/mensagem; CRC do SHT31 conferido |
| Sensor mal posicionado (sol/parede quente) | Mede o aparelho, não o ar | Documentação de posicionamento (`docs/fiacao.md`); aviso no README e no painel; tendência/histórico ajudam a perceber anomalia |
| Falsa sensação de segurança (uso como instrumento certificado) | Decisão ocupacional/médica sobre número indicativo | Aviso explícito no README, painel e firmware: não é dispositivo médico, não mede IBUTG, WBGT é estimativa rotulada; orientação é geral, com 192 para sintomas |
| Webhook apontado para fora (SSRF/vazamento) | Dado do ambiente sai da rede local | Webhook só aceita endereço local (192.168/10/172.16-31/localhost/127), validado no firmware e no simulador, com testes |
| Credencial no repositório | Acesso à rede/broker da pessoa | `secrets.h` fora do Git (`.gitignore`), exemplo sem valores reais, Gitleaks no CI + pre-commit, TruffleHog com verificação, secret scanning + push protection |
| Payload MQTT/telemetria hostil (tipos, tamanhos, chaves extras) | Crash ou estado inválido | Parsers estritos com rejeição total; limite de 512 bytes no firmware; fuzz determinístico nos testes |
| Painel web comprometido / clickjacking | Visitante enganado | CSP fechada via meta (sem requisições externas), frame-buster, favicon inline, console silencioso verificado (A39), ZAP baseline no CI |
| Dependência maliciosa / Action adulterada | Código estranho no build | Lockfiles, `npm audit`, Socket Firewall, Trivy, Semgrep, Dependabot, Actions fixadas por SHA + `actions.lock` verificado, permissões mínimas por job |
| Relógio/overflow (millis, exposição) | Alerta preso ou exposição errada | dt limitado (teto 1 h), relógio para trás ignorado, acumuladores com saturação; testes cobrem os casos |

## Limites que continuam verdadeiros

- MQTT sem TLS na rede local é o padrão dos brokers domésticos; quem
  está na LAN pode publicar no tópico de comando — por isso o comando
  mais forte possível é silenciar o buzzer por minutos, nunca desligar.
- O índice de calor pressupõe sombra e vento leve (definição do NWS);
  no sol direto, o risco real é maior que o número mostrado.
- Sem energia, não há alerta: o aparelho não tem bateria nem watchdog
  externo. Para uso crítico, combine com rotina humana e alertas
  oficiais (INMET/Defesa Civil).
## Canary token (A49) — PENDENTE (ressalva)

A criação do token URL em canarytokens.org foi tentada duas vezes em
14/12/2026 e travou sem retorno (timeout de 280 s, nenhum token
gerado). Nenhuma URL foi inventada nem acessada. Plantio pendente em
commit próprio (URL https no README e aqui) quando o serviço responder.
