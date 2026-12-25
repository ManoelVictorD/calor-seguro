# Resposta a incidente — calor-seguro (baseline A26/A64)

## Se algo der errado
1. **Conter**: revogar o que vazou (token/sessão/chave) antes de investigar;
   segredo exposto é tratado como comprometido, sem exceção.
2. **Preservar evidência**: logs do CI, alertas (Dependabot/secret/code
   scanning), horário e HEAD afetado — sem apagar nada.
3. **Corrigir**: commit próprio com a correção + teste de regressão que
   falha se o problema voltar (A69); CI verde no novo HEAD antes de declarar
   resolvido.
4. **Comunicar**: se houver dado de terceiro envolvido, avaliar dever de
   comunicação LGPD/ANPD (B7) e registrar a decisão com data.
5. **Aprender**: lição entra na baseline/checklist/CI na mesma passada
   (baseline viva); tabletop trimestral registrado (A64/A68).

## Contatos e canais
- Reporte privado de vulnerabilidade: aba Security do repositório (A44).
- SECURITY.md na raiz traz o canal e o prazo de resposta.
- Canário A49 no README/THREAT-MODEL avisa sondagem silenciosa (nunca
  acessar a URL do canário para testar).

Último exercício: tabletop da auditoria quíntupla 14/12/2026 (cenários:
segredo vazado, conta GitHub roubada, phishing/deepfake — decisão, dono e
tempo registrados no relatório da auditoria). Próximo: até 2027-03-14.

## Comando de incidente (ESP-10, 2026-12-25)

O Calor Seguro mede temperatura e umidade onde a pessoa está, calcula o
índice de calor pela regressão de Rothfusz e acende LED e buzzer por
níveis, mesmo sem internet. É auxílio de percepção de risco, não
dispositivo médico nem medição ocupacional certificada. Incidente é o
alerta falhar em silêncio num galpão ou numa casa quente, o índice sair
errado ou credencial do aparelho vazar. Papéis nomeados na linha do
Google SRE Workbook, com a segurança de quem está no calor em primeiro
lugar.

O sinal que declara o incidente é verificável na bancada: a 40 °C com
30% de umidade o índice precisa ficar perto de 43,1 °C, e divergência
clara desse caso de referência, nível de alerta que não sobe quando a
faixa muda, sensor SHT31 travado ou leitura que não acompanha um
termômetro de conferência abrem o caso na hora. Também abre relato para
victorduarterabelo@gmail.com com o assunto `[calor-seguro] vulnerabilidade`,
principalmente se descrever supressão de alerta, que tem correção
prioritária conforme o `SECURITY.md`.

Comandante do incidente: Manoel Victor Duarte, que decide retirar o
aparelho de uso, desligar MQTT e webhook ou publicar firmware corrigido.
Operações: o mantenedor com apoio da Pôti, conferindo sensor, cálculo,
faixas de alerta e registros, e preparando a correção com o caso de
referência como teste. Comunicação: o mantenedor, respondendo em até
sete dias a quem relatou e avisando quem usa o aparelho de que, até a
prova de volta, o silêncio do buzzer não significa ambiente seguro;
sintoma de insolação pede atendimento, não espera pelo aparelho.

Contenção começa fora do código: tratar o ambiente como sem alerta,
hidratar, pausar e sair do calor pela orientação prática, e medir com
outro instrumento. Depois desliga-se o que é opcional, troca-se
credencial vazada no roteador ou no broker, pois segredo vive só em
`firmware/src/secrets.h` fora do git, e regrava-se firmware íntegro
conhecido. A reversão exige o caso de referência fechando, LED e buzzer
respondendo em cada faixa e leitura acompanhando o termômetro.

Documento vivo do estado: nota única com leituras do sensor e do
termômetro, índice calculado, faixa esperada e observada, versão do
firmware, horários, decisão do comandante e provas de bancada,
atualizada até o encerramento.
