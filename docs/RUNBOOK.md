# Runbook de operação: Calor Seguro

Superfície: firmware ESP32 em `firmware/` (PlatformIO, sensor SHT31 em I2C com CRC conferido em toda leitura, índice de calor calculado no aparelho e alerta local em LED e buzzer mesmo sem internet), simulador em `simulator/` e painel web em `web/` publicado no GitHub Pages.

Este runbook é o procedimento de incidente deste projeto (ESP-20,
observabilidade e incidente). O objetivo de disponibilidade e o
orçamento de erro estão em `docs/SLO.md`; a resposta a incidente de
segurança, quando existir, está em `docs/INCIDENT-RESPONSE.md`.

## Sintomas e primeiros sinais

- Painel publicado fora do ar ou sem os assets do aplicativo, com uptime vermelho.
- Temperatura ou umidade travadas, saltando sem motivo ou com CRC do SHT31 falhando em sequência no log.
- Índice de calor divergindo do cálculo de referência ou nível de alerta errado para o índice medido.
- Alerta local não dispara no nível devido, dispara sem parar ou LED e buzzer discordam.
- Aparelho reinicia sozinho ou recusa atualização OTA assinada; simulador e firmware discordam do mesmo cenário.

## Onde olhar: logs, métricas e health

- Actions: `uptime.yml` (painel, horário), `ci.yml` (testes nativos do firmware, simulador, web) e `pages.yml`.
- Bancada: log serial do ESP32 com leitura crua do SHT31, CRC e nível de alerta; sem aparelho, o simulador em `simulator/` reproduz o cenário.
- Firmware: `firmware/src/heat.cpp`, `firmware/src/alert.cpp`, `firmware/src/main.cpp` e testes em `firmware/test/` com `pio test -e native`.
- Documentos: `docs/FIRMWARE.md` e `docs/fiacao.md` (SDA no GPIO 21, SCL no GPIO 22, 3V3 e GND).
- Alerta nunca fecha por silêncio: só fecha com a recuperação
  verificada ao vivo, do mesmo jeito que um usuário veria.

## Diagnóstico passo a passo

1. Separe as camadas: painel, leitura do sensor, cálculo do índice ou alerta local. Cada uma tem correção diferente.
2. Compare o índice do aparelho com o simulador alimentado com a mesma temperatura e umidade; divergência isola cálculo de leitura.
3. Se o CRC falha em sequência, suspeite de fiação I2C, alimentação e comprimento do cabo antes de culpar o código.
4. Cruze os níveis de alerta nos dois sentidos em bancada e registre LED, buzzer e log no mesmo horário.
5. Registre versão do firmware, HEAD, horário e leitura crua no início do incidente.

## Mitigação

- Painel quebrado: rollback da publicação web; o alerta local não depende do painel e continua valendo.
- Leitura ou índice errados em campo: volte o firmware para a última versão boa pela partição OTA anterior, conforme o rollback abaixo.
- Alerta local falhando: incidente mais grave deste projeto; avise quem usa o aparelho e só feche com teste cruzando os níveis nos dois sentidos.
- Contenha antes de corrigir a causa: serviço de pé com a última
  versão boa vale mais que diagnóstico rápido com o serviço fora.

## Rollback

O procedimento completo está em `docs/ROLLBACK.md`. Resumo de
incidente: identifique a última versão boa pelo histórico de
publicações e Releases, volte para ela sem apagar dado local de
usuário, confirme ao vivo como espectador e só então investigue a
versão quebrada fora do ar. Rollback não é correção: a causa volta
como item rastreado com teste de regressão antes de republicar.

## Alerta por taxa de queima do orçamento de erro

SLO vigente em `docs/SLO.md`: 99% em janela móvel de 30 dias, ou
seja, orçamento de erro de 1% das verificações. A taxa de queima é
a taxa de erro observada dividida por 1%: queima de 1x consome o
orçamento exatamente no ritmo do mês; acima disso, o orçamento
acaba antes do fim da janela.

SLI medido: verificações horárias do workflow `.github/workflows/uptime.yml` sobre o painel publicado https://manoelvictord.github.io/calor-seguro/.

| Severidade | Queima | Janela longa | Janela curta | Orçamento consumido | Ação |
|---|---|---|---|---|---|
| Página imediata | 14,4x | 1 h | 5 min | 2% em 1 h | acordar o dono e mitigar agora |
| Página | 6x | 6 h | 30 min | 5% em 6 h | mitigar no mesmo turno |
| Ticket | 3x | 24 h | 2 h | 10% em 24 h | corrigir com prazo no dia seguinte |
| Ticket | 1x | 3 dias | 6 h | 10% em 3 dias | planejar a correção na semana |

A janela curta confirma que a queima continua agora e evita alerta
por um pico já resolvido: as duas janelas precisam estar acima do
limiar ao mesmo tempo. Com SLO de 99%, queima de 14,4x significa
taxa de erro de 14,4% sustentada; 6x significa 6%; 3x significa 3%.

Tradução para a medição real deste projeto: com probe horário são cerca de 720 verificações no mês e o orçamento de 1% tolera cerca de 7 falhas do painel. O alerta local de calor não entra nessa conta: falha de alerta local é incidente imediato, sem esperar taxa de queima, porque quem depende dele pode passar mal sem aviso.

Orçamento estourado no mês congela publicação de funcionalidade
nova até a confiabilidade voltar: só entra correção de incidente,
segurança e dado errado, registrada no CHANGELOG.

## Escalação

- Dono do projeto: Manoel Victor Duarte. Incidente de página
  imediata, veredito ou dado errado no ar e suspeita de segurança
  sobem para ele na hora, com sintoma, horário da primeira falha,
  HEAD publicado e o que já foi tentado.
- Quem detectar abre issue no repositório com esses quatro dados e
  mantém a issue como registro único do incidente até o fechamento.
- Suspeita de segurança segue também `SECURITY.md` e, quando
  existir, `docs/INCIDENT-RESPONSE.md`, sem esperar o fim do
  diagnóstico de disponibilidade.

## Pós-incidente

Sem culpa e na mesma passada do fechamento: causa, impacto com
horário de início e fim, orçamento de erro consumido, correção
aplicada, teste de regressão que reprova o defeito antigo e trava
nova no checklist ou no CI quando o defeito puder voltar. O resumo
vai para a issue do incidente e para o CHANGELOG quando o usuário
foi afetado. Se o runbook não cobriu o caso, ele é atualizado no
mesmo commit da correção.
