# Política de segurança — Calor Seguro

## Reportar uma vulnerabilidade

Envie um e-mail para **victorduarterabelo@gmail.com** com o assunto
`[calor-seguro] vulnerabilidade`, descrevendo o problema, o impacto e,
se possível, como reproduzir. Não abra issue pública com detalhes de
exploração antes da correção. Resposta em até 7 dias; correção
prioritária para qualquer falha que possa **suprimir um alerta de calor**
ou vazar credenciais.

## Escopo e limites honestos

- O firmware decide **localmente**; MQTT/webhook são opcionais e o
  webhook só aceita endereço local. Não há nuvem, conta nem telemetria
  para terceiros.
- Credenciais vivem só em `firmware/src/secrets.h` (fora do Git). Se uma
  credencial sua vazar, troque-a no roteador/broker — o repositório
  nunca a contém.
- Este projeto é um auxílio de percepção de risco: **não** é dispositivo
  médico nem instrumento ocupacional certificado. Uma falha de software
  aqui não pode ser a única linha de defesa de ninguém — ver
  `THREAT-MODEL.md`.
- O painel web é estático, sem back-end e sem requisições externas;
  `/.well-known/security.txt` aponta para esta política.

## Práticas do repositório

CI com testes (simulador + firmware Unity + build ESP32), lint,
typecheck, auditoria de dependências, Gitleaks (histórico completo),
TruffleHog com verificação, Trivy, Semgrep, Socket Firewall, OSSF
Scorecard, ZAP baseline, console silencioso e Actions fixadas por SHA
com `actions.lock` verificado. Dependabot ativo; secret scanning com
push protection; branch protection na `main`.
