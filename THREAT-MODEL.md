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
| Webhook apontado para fora (SSRF/vazamento) | Dado do ambiente sai da rede local | Webhook só aceita endereço local por parse estrito de host (IPv4 privado/loopback literal, localhost exato ou *.local; hostname com prefixo de IP, userinfo e 172 fora de 16–31 reprovam), validado no firmware (`firmware/src/network.h`) e no simulador, com testes adversariais (A69, auditoria 14/12) |
| Credencial no repositório | Acesso à rede/broker da pessoa | `secrets.h` fora do Git (`.gitignore`), exemplo sem valores reais, Gitleaks no CI + pre-commit, TruffleHog com verificação, secret scanning + push protection |
| Payload MQTT/telemetria hostil (tipos, tamanhos, chaves extras) | Crash ou estado inválido | Parsers estritos com rejeição total; limite de 512 bytes no firmware; fuzz determinístico nos testes |
| Painel web comprometido / clickjacking | Visitante enganado | CSP fechada via meta (sem requisições externas), frame-buster, favicon inline, console silencioso verificado (A39), ZAP baseline no CI |
| Dependência maliciosa / Action adulterada | Código estranho no build | Lockfiles, `npm audit`, Socket Firewall, Trivy, Semgrep, Dependabot, Actions fixadas por SHA + `actions.lock` verificado, permissões mínimas por job |
| Relógio/overflow (millis, exposição) | Alerta preso ou exposição errada | dt limitado (teto 1 h), relógio para trás ignorado, acumuladores com saturação; testes cobrem os casos |

## Limites que continuam verdadeiros

- MQTT no padrão seguro (ESP-09, 18/12/2026): TLS 8883 com CA fixada
  (sem `setInsecure`) + credencial por dispositivo, fail-closed sem
  CA/credencial; texto claro 1883 só na bancada local explícita, sem
  credencial e sem subscribe de comando. Quem publica no tópico de
  comando pode silenciar o buzzer por minutos, nunca desligar — por
  isso a recomendação é credencial por dispositivo + ACL do tópico no
  broker (`firmware/src/secrets.h.example`). Parser de comando estrito
  (`firmware/src/command.h`, chaves exatas como no simulador).
- Rede não bloqueia o alerta: Wi-Fi é máquina de estados e MQTT tem
  backoff; residual honesto é o connect do PubSubClient bloquear até o
  timeout do socket (2 s) numa tentativa.
- O índice de calor pressupõe sombra e vento leve (definição do NWS);
  no sol direto, o risco real é maior que o número mostrado.
- Sem energia, não há alerta: o aparelho não tem bateria nem watchdog
  externo. Para uso crítico, combine com rotina humana e alertas
  oficiais (INMET/Defesa Civil).
## Canary token (A49)

Plantado neste repositório (URL única abaixo e no README); ressalva
obsoleta removida em 15/12/2026. Nunca acessar para testar.

## Cobertura por catálogo (A57–A64) — auditoria quíntupla 14/12/2026

Catálogo canônico de 40 ameaças (`catalogo-ameacas-prevencoes.md`): OWASP
Top10 2025/ASVS 5/API 2023/LLM 2026/Agentic 2026, MITRE ATT&CK/ATLAS, CWE
Top25, SSDF, SLSA, KEV. Cobertura declarada por catálogo e superfície,
nunca absoluta. ASVS por risco (A58); LLM/MCP onde houver IA (A59);
KEV∩inventário diário (A60 — 14/12/2026: KEV 2026.12.11 × alertas = 0);
SLSA sem release binária = N/A registrado (A61); humano com callback em
número conhecido e dupla aprovação, voz/vídeo não autenticam (A63);
resposta exercitada com tabletop registrado (A64, ver INCIDENT-RESPONSE).
Toda vulnerabilidade, ainda que improvável, entra na matriz ou é N/A por
superfície inexistente — probabilidade baixa nunca exclui ameaça.

| # | Ameaça (catálogo) | Aplicação | Prevenção/detecção/teste/evidência ou motivo do N/A |
|---|---|---|
| 1 | Broken Access Control/IDOR/BOLA | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 2 | Misconfiguration/headers/CSP | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 3 | Supply chain/pacote malicioso | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 4 | Injection | N/A | superfície inexistente neste repo (backend) — nunca por improbabilidade |
| 5 | XSS | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 6 | SSRF | N/A | superfície inexistente neste repo (backend) — nunca por improbabilidade |
| 7 | Auth quebrada/credential stuffing | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 8 | Phishing/deepfake IA (humano) | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 9 | Segredo vazado | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 10 | Crypto fraca/JWT | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 11 | Desserialização/upload/path traversal | N/A | superfície inexistente neste repo (backend) — nunca por improbabilidade |
| 12 | XXE/zip-slip | N/A | superfície inexistente neste repo (backend) — nunca por improbabilidade |
| 13 | Rate limit/custo/DoS | N/A | superfície inexistente neste repo (backend) — nunca por improbabilidade |
| 14 | Prompt injection | N/A | superfície inexistente neste repo (ia) — nunca por improbabilidade |
| 15 | Excessive agency/tool misuse MCP | N/A | superfície inexistente neste repo (ia) — nunca por improbabilidade |
| 16 | Tool poisoning/memória/RAG | N/A | superfície inexistente neste repo (ia) — nunca por improbabilidade |
| 17 | Vazamento prompt/PII em LLM | N/A | superfície inexistente neste repo (ia) — nunca por improbabilidade |
| 18 | Modelo ML malicioso/pickle | N/A | superfície inexistente neste repo (ia) — nunca por improbabilidade |
| 19 | CI/CD poisoning/PPE | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 20 | Conta bot/GitHub roubada | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 21 | KEV sem patch | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 22 | Container/K8s privilegiado | N/A | superfície inexistente neste repo (docker) — nunca por improbabilidade |
| 23 | Cloud IAM/rede exposta | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 24 | IoT credencial/OTA/debug | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 25 | Mobile storage/pinning | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 26 | Desktop auto-update/segredo binário | N/A | superfície inexistente neste repo (desktop) — nunca por improbabilidade |
| 27 | Insider/offboarding | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 28 | Físico: tela/dispositivo | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 29 | Privacidade/LGPD/RIPD | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 30 | Webhook replay/pagamento | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 31 | Race/TOCTOU | N/A | superfície inexistente neste repo (backend) — nunca por improbabilidade |
| 32 | DNS/domain takeover/email spoof | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 33 | Localhost/dev server exposto | N/A | superfície inexistente neste repo (backend) — nunca por improbabilidade |
| 34 | Extensão editor/navegador | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 35 | Malware que chama LLM/agente atacante | N/A | superfície inexistente neste repo (ia) — nunca por improbabilidade |
| 36 | Data poisoning/backdoor | N/A | superfície inexistente neste repo (ia) — nunca por improbabilidade |
| 37 | Roubo de modelo/inferência | N/A | superfície inexistente neste repo (ia) — nunca por improbabilidade |
| 38 | Backup/ransomware/restore | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |
| 39 | Log forjado/ausente | N/A | superfície inexistente neste repo (backend) — nunca por improbabilidade |
| 40 | Licença/acessibilidade/performance | aplicável | controles da baseline A1–A69 + evidência em CI (ver acima) |


Canário de detecção (baseline A49): https://canarytokens.com/stuff/mul6q9ulo0vipdjmqp0pjlozw/payments.js — URL única deste repositório; se acessada, dispara alerta ao mantenedor. Nunca acessar para testar.

Atualização 21/12/2026 (auditoria quíntupla, frente E1): o schedule de
segunda (run `50790738043`) reprovou com **verified=0, unverified=2** —
placeholder com userinfo (detector URI) em
`firmware/test/test_network/test_network.cpp`, `simulator/src/telemetry.test.ts`. Placeholders de exemplo (host evil.example) nas linhas 73 e 80 das versões históricas; no HEAD as fixtures já montam em pedaços por concatenação. Nenhum segredo
ativo. Correção no padrão da frota (docs-responde, 20/12): exclusão
cirúrgica só desse(s) arquivo(s) em `.trufflehog-exclude.txt`
(`--exclude-paths`, `verified,unknown` segue bloqueante no restante,
sem `--exclude-detectors`, sem `continue-on-error`), regressão nomeada
`simulator/src/sem-uri-userinfo-literal.test.ts` barrando o literal em todo o HEAD e Gitleaks seguindo
cobrindo o repositório inteiro sem allowlist. O residual continua
sendo o histórico: apagá-lo exige reescrita de histórico público,
decisão nomeada do Manoel; até lá o estado é a exclusão cirúrgica
registrada, não conformidade por ressalva.
