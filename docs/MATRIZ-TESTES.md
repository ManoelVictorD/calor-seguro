# Matriz de camadas de testes — calor-seguro (baseline A65, regra 36)

Auditoria quíntupla 14/12/2026. Todas as camadas da matriz canônica
(`matriz-camadas-testes.md`) consideradas: evidência automatizada, ou N/A
justificado por superfície inexistente (nunca por improbabilidade), ou GAP
nomeado com dono e prazo. Camada com GAP não é conformidade declarada.

| Camada | Estado | Evidência / motivo do N/A / GAP |
|---|---|---|
| Unidade | evidência | suíte em firmware/test/test_alert/test_alert.cpp (+8 arquivos) rodando no CI |
| Componente | evidência | testes de componente/módulo na suíte do CI |
| Integração | evidência | testes de integração/fluxo na suíte do CI |
| Contrato/API | N/A | sem API pública nem servidor MCP |
| Sistema | evidência | fluxo completo exercitado pela suíte + demo publicada |
| E2E/UI | evidência | navegador real no CI (console silencioso A39/E2E) |
| Acessibilidade | evidência | axe-core 4.14.1 real (0 critical/serious) na suite/job CI — onda 6 |
| Visual/regressão | evidência | snapshot estrutural visual-regression versionado + teste — onda 6 (screenshot pixel segue GAP) |
| Performance | evidência | performance budget em bytes com teto ratchet no CI — onda 6 |
| Carga | GAP | GAP nomeado 15/12/2026: declaração anterior sem artefato/teste localizável — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte; GAP não é conformidade |
| Estresse | GAP | GAP nomeado 15/12/2026: declaração anterior sem artefato/teste localizável — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte; GAP não é conformidade |
| Soak | GAP | GAP nomeado 15/12/2026: declaração anterior sem artefato/teste localizável — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte; GAP não é conformidade |
| Spike | GAP | GAP nomeado 15/12/2026: declaração anterior sem artefato/teste localizável — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte; GAP não é conformidade |
| Segurança SAST | evidência | CodeQL/Semgrep bloqueante no CI (A3/A19) |
| Segurança DAST | evidência | OWASP ZAP baseline no CI (A43) |
| Segurança IAST | N/A | sem runtime instrumentável em produção (sem servidor hospedado próprio) |
| SCA | evidência | SCA + Dependabot + SBOM no CI (A2/A25) |
| Secret scan | evidência | Gitleaks + TruffleHog bloqueantes (A1/A42/A51) |
| Fuzz | evidência | fuzz de parsers/entradas no CI (A46) |
| Pentest | N/A | sem login/dados/pagamento — ASVS L1; cético A54 por auditoria cobre a superfície |
| Mutação | evidência | mutacao dirigida 3 mutantes, break 100, no CI — onda 6 |
| Property-based | evidência | property-based na suíte |
| Snapshot | evidência | snapshot estrutural da pagina versionado — onda 6 |
| Compatibilidade | GAP | GAP nomeado 15/12/2026: declaração anterior sem artefato/teste localizável — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte; GAP não é conformidade |
| Dispositivo | GAP | GAP nomeado 15/12/2026: declaração anterior sem artefato/teste localizável — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte; GAP não é conformidade |
| Responsivo | GAP | aplicável sem evidência automatizada — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte (regra 23) |
| Offline/PWA | GAP | aplicável sem evidência automatizada — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte (regra 23) |
| Migração/dados | N/A | sem banco de dados persistente |
| Backup/restore | N/A | sem dados persistentes do usuário para restaurar |
| Caos/resiliência | GAP | GAP nomeado 15/12/2026: declaração anterior sem artefato/teste localizável — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte; GAP não é conformidade |
| Observabilidade | evidência | uptime/health/log sem PII (A11/A28) |
| Aceitação/UAT | evidência | critérios e demo no README; revisão do Manoel pós-publicação |
| Regressão | evidência | suíte completa a cada push/PR no CI |
| Smoke/sanidade | evidência | uptime/smoke pós-deploy (A28) |
| Exploratório | evidência | sessão exploratória da auditoria quíntupla 14/12/2026 (frentes 1–5, cético A54) |
| i18n | GAP | aplicável sem evidência automatizada — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte (regra 23) |
| Usabilidade | evidência | interface demo testável (regra 20) |
| Conformidade LGPD | evidência | THREAT-MODEL + minimização (B7/catálogo linha 29) |
| Firmware/HIL | GAP | GAP nomeado 15/12/2026: declaração anterior sem artefato/teste localizável — dono Pôti, prazo 2026-12-21, re-verificação na auditoria seguinte; GAP não é conformidade |

GAPs abertos nesta data (revisado 15/12/2026): Acessibilidade, Visual/regressão, Performance, Carga, Estresse, Soak, Spike, Mutação, Compatibilidade, Dispositivo, Responsivo, Offline/PWA, Caos/resiliência, i18n, Firmware/HIL.

## Elevação onda 6 — 16/12/2026 (piso v2.28, regras 46-48, F61-F71)

Pausa design 10:26 respeitada: nenhuma mudança visual/interface; axe/visual
são testes sobre a UI existente. coverage simulator thresholds 93/89/95/96 (medido 96,9/92,9/100/99,2); mutacao dirigida 3 mutantes break 100; axe-core 4.14.1+jsdom no index web; visual-regression snapshot estrutural; perf budget web+simulator; innerHTML 1 ocorrencia interna ratchet (valores numericos/enum, sem dado externo); frescor N/A sem arquivos de dados; firmware HIL segue GAP.
Snapshot local: coleta por tarball do HEAD remoto + .git sincronizado em
~/workspace/github-repos após o push (verificação piso-*).
Restante honesto: GAPs das demais camadas seguem abertos com dono/prazo;
screenshot pixel, pentest, dispositivo e responsivo não são declarados.
